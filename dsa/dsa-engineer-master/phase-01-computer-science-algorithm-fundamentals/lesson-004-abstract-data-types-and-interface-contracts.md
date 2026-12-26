# **Lesson 004 — Abstract Data Types & Interface Contracts**

DSA Engineering Master Roadmap v1.0 · Phase 01 — Computational & Algorithmic Foundations

Lesson

# **004 / 150**

Technical level

## **Foundational engineering**

Primary language

# **C#**

Previous lesson

Pseudocode, Control Flow & Tracing

Engineering project

MiniDSA — ADT extension

Learning standard

16 sections

Knowledge assessment

None

In Lesson 003, we studied algorithms as sequences of computational state transitions. We introduced control-flow graphs, loop invariants, termination proofs, deterministic execution traces and instrumented operation counters.

Lesson 004 introduces the complementary foundation of data structure engineering:

**How can we specify, manipulate and protect computational state without requiring consumers to understand its internal representation?**

This question leads to abstract data types, interface contracts, representation invariants, behavioral equivalence and encapsulation.

These concepts are fundamental not only to stacks, queues, lists, sets and maps, but also to database storage engines, distributed systems, financial ledgers, transaction coordinators and production software architecture.

# **Section 01 — Learning objectives and conceptual foundations**

## **1.1 Learning objectives**

| Domain                   | Learning objective                                            |
| ------------------------ | ------------------------------------------------------------- |
| Mathematical foundations | Formally specify abstract data types                          |
| Abstraction              | Separate observable behavior from concrete representation     |
| Contracts                | Define preconditions, postconditions and exceptional behavior |
| Correctness              | Establish and preserve representation invariants              |
| Software architecture    | Apply encapsulation and information hiding                    |
| Type systems             | Design generic C# interfaces                                  |
| Data structures          | Understand stack, queue, list, set and map semantics          |
| Ownership                | Understand aliasing, mutation and defensive copying           |
| Complexity               | Specify time and space guarantees                             |
| Verification             | Implement contract, differential and regression tests         |
| Instrumentation          | Generate deterministic ADT operation traces                   |
| Enterprise engineering   | Apply ADTs to banking systems                                 |

## **1.2 Position in our learning roadmap**

001

Computational thinking

What is a computational problem?

002

Problem specification & computational models

What computational resources are required?

003

Pseudocode, control flow & tracing

How does computational state evolve?

004

Abstract data types & interface contracts

How do we specify and protect state?

Current

005

Algorithm correctness & invariants

How do we formally establish correctness?

## **1.3 Lesson structure**

| Section | Subject                                             |
| ------- | --------------------------------------------------- |
| 01      | Learning objectives and foundations                 |
| 02      | Mathematical theory of abstract data types          |
| 03      | Abstraction functions and representation invariants |
| 04      | Design by contract                                  |
| 05      | Encapsulation, mutability and ownership             |
| 06      | Behavioral equivalence and substitutability         |
| 07      | Stack and queue ADTs                                |
| 08      | List ADT                                            |
| 09      | Set and map ADTs                                    |
| 10      | Generic C# interface architecture                   |
| 11      | MiniDSA reference implementations                   |
| 12      | Instrumentation and deterministic traces            |
| 13      | Complexity contracts and mathematical derivations   |
| 14      | Enterprise banking scenarios and laboratories       |
| 15      | Software testing and reproducible experiments       |
| 16      | Engineering summary, references and next lesson     |

# **Section 02 — Mathematical theory of abstract data types**

## **2.1 What is an abstract data type?**

An **abstract data type (ADT)** is a mathematical specification of a collection of values and the operations that can be performed on those values, independently of how those values are represented in memory.

An ADT describes:

- What values are valid.
- What operations are available.
- What each operation means.
- How operations affect abstract state.
- What behavior consumers can rely upon.

It does not inherently prescribe an array, linked list, hash table, tree or other physical representation.

## **2.2 ADT versus data structure versus algorithm**

These three concepts are related but fundamentally different.

| Concept            | Responsibility                  | Example                   |
| ------------------ | ------------------------------- | ------------------------- |
| Abstract data type | Defines behavior                | Stack                     |
| Data structure     | Defines representation          | Dynamic array             |
| Algorithm          | Defines computational procedure | Array resizing            |
| Interface          | Exposes a programming contract  | `IStack<T>`               |
| Implementation     | Realizes the contract           | `ArrayStack<T>`           |
| Instance           | Holds concrete runtime state    | A particular stack object |

**Stack ADT**

Last-in, first-out behavior

**IStack\<T>**

Push · Pop · Peek · Count

**Array implementation**

Contiguous storage

**Linked implementation**

Linked nodes

Different representations can implement the same abstract behavior.

## **2.3 Formal mathematical model**

We can model an ADT as a tuple:

\\[ \mathcal{A}=(D,O,\Sigma) \\]

Where:

- \\(D\\) is the domain of abstract values.
- \\(O\\) is the collection of operations.
- \\(\Sigma\\) is the specification of operation semantics and laws.

For a stateful operation:

\\[ op:D\times I\rightarrow D\times R \\]

Here, \\(I\\) is the input domain and \\(R\\) is the result domain.

The operation receives an abstract state and an argument, and produces a new abstract state and a result.

This connects directly to our Lesson 003 state-transition model:

\\[ S\_{i+1}=F(S_i) \\]

An ADT restricts which state transitions are valid and observable.

## **2.4 Mathematical specification of a stack**

Let \\(T\\) be the element type.

The abstract domain of a stack is the set of all finite sequences over \\(T\\):

\\[ Stack(T)=T^\* \\]

The empty stack is:

\\[ \epsilon=[] \\]

We choose the rightmost element to represent the top.

For:

\\[ s=[10,20,30] \\]

the top is 30.

Define push:

\\[ push(s,x)=s\mathbin{\\|}[x] \\]

where \\(\\|\\) denotes sequence concatenation.

Define peek for a nonempty stack:

\\[ peek(s\mathbin{\\|}[x])=x \\]

Define pop:

\\[ pop(s\mathbin{\\|}[x])=(s,x) \\]

Define size:

\\[ size(s)=|s| \\]

These equations specify the stack without referring to physical memory.

## **2.5 Algebraic laws**

An ADT may be characterized by laws that must hold across all valid implementations.

For a stack:

\\[ peek(push(s,x))=x \\]

\\[ pop(push(s,x))=(s,x) \\]

\\[ size(push(s,x))=size(s)+1 \\]

\\[ size(\epsilon)=0 \\]

These laws are powerful because they can be translated directly into automated software tests.

## **2.6 Partial and total operations**

An operation is total if it is defined for every value in its declared domain.

An operation is partial if some inputs have no ordinary result.

For example:

\\[ push:Stack(T)\times T\rightarrow Stack(T) \\]

is mathematically total in an unbounded model.

But:

\\[ peek:Stack(T)\rightharpoonup T \\]

is partial because an empty stack has no top element.

A practical API can expose this through an exception:

```csharp
T Peek();
```

Or represent absence explicitly:

```csharp
bool TryPeek(out T value);
```

The second form provides a defined ordinary outcome for an empty stack.

Real implementations are additionally constrained by memory capacity, integer limits and runtime failures.

## **2.7 Classification of ADT operations**

| Operation category | Purpose                                     | Examples              |
| ------------------ | ------------------------------------------- | --------------------- |
| Creator            | Constructs an abstract value                | Empty stack           |
| Producer           | Creates a new value from existing values    | Immutable `Push`      |
| Mutator            | Changes an existing object's abstract state | Mutable `Push`        |
| Observer           | Reads state without changing it             | `Count`, `Peek`       |
| Predicate          | Returns a Boolean property                  | `Contains`, `IsEmpty` |
| Iterator           | Exposes elements in a specified order       | Enumeration           |

A well-designed interface makes these distinctions clear.

# **Section 03 — Abstraction functions and representation invariants**

## **3.1 Abstract state versus concrete state**

Suppose we implement a stack using an array.

The concrete state contains:

```plaintext
buffer = [10, 20, 30, 0, 0, 0]
count  = 3
```

The abstract state is:

\\[ [10,20,30] \\]

The unused array capacity is not part of the abstract stack.

**Concrete representation**

Count = 3Capacity = 6

\\(AF(buffer,count)\\)

**Abstract representation**

## **3.2 Abstraction function**

An abstraction function maps a valid concrete representation to its abstract meaning.

\\[ AF:R\_{\text{valid}}\rightarrow A \\]

For an array-backed stack:

\\[ AF(buffer,count) = [buffer_0,\ldots,buffer\_{count-1}] \\]

The abstraction function is generally many-to-one.

Different capacities and unused array contents can represent the same abstract stack.

For example:

\\[ AF([10,20,0,0],2)=[10,20] \\]

\\[ AF([10,20,99,88,77],2)=[10,20] \\]

Both representations have identical abstract meaning.

## **3.3 Representation invariant**

A representation invariant is a predicate that determines whether a concrete representation is valid.

\\[ RI:R\rightarrow\\{true,false\\} \\]

For the array-backed stack:

\\[ RI(buffer,count)= (buffer\neq null) \land (0\leq count\leq |buffer|) \\]

Examples:

| Buffer capacity | Count | Valid? |
| --------------- | ----- | ------ |
| 8               | 0     | Yes    |
| 8               | 5     | Yes    |
| 8               | 8     | Yes    |
| 8               | 9     | No     |
| 8               | -1    | No     |

The invariant constrains representation, not merely abstract behavior.

## **3.4 Abstraction function and invariant relationship**

## **3.5 Correct implementation condition**

Let:

- \\(op_A\\) be the abstract operation.
- \\(op_R\\) be the concrete implementation.

For a correct implementation, applying the concrete operation and then abstracting its result must agree with applying the abstract operation directly.

\\[ \boxed{ AF(op_R(r,x))=op_A(AF(r),x) } \\]

This simplified equation describes the state component; returned values must also agree.

Commutative diagram for data refinement: both paths must produce the same abstract state.

## **3.6 Worked proof: array-backed stack push**

Assume:

\\[ 0\leq count\<capacity \\]

The implementation performs:

```csharp
buffer[count] = value;
count++;
```

Before execution:

\\[ AF(r)=[b_0,\ldots,b\_{count-1}] \\]

After execution:

\\[ count'=count+1 \\]

and:

\\[ buffer'\_{count}=value \\]

Therefore:

\\[ AF(r')=[b_0,\ldots,b\_{count-1},value] \\]

Which is exactly:

\\[ push(AF(r),value) \\]

The representation invariant is preserved because:

\\[ count+1\leq capacity \\]

If the buffer is full, the implementation must first expand its capacity while preserving the existing abstract sequence.

This is the foundation of data refinement proofs.

## **3.7 Representation invariants versus loop invariants**

| Property         | Representation invariant             | Loop invariant                     |
| ---------------- | ------------------------------------ | ---------------------------------- |
| Scope            | Data structure object                | Algorithm loop                     |
| Purpose          | Maintain valid representation        | Maintain computational correctness |
| Established by   | Constructor or creator               | Loop initialization                |
| Preserved by     | Public operations                    | Loop iterations                    |
| Example          | Count ≤ capacity                     | Total equals processed prefix sum  |
| Typical lifetime | Object lifetime at stable boundaries | Loop execution                     |

Both concepts will become central throughout MiniDSA.

# **Section 04 — Design by contract**

## **4.1 Fundamental contract model**

Design by contract describes software components using explicit obligations and guarantees.

For an operation \\(op\\):

\\[ \\{RI(r)\land P(r,x)\\} \quad op \quad \\{RI(r')\land Q(r,x,r',y)\\} \\]

Where:

- \\(P\\) is the precondition.
- \\(Q\\) is the postcondition.
- \\(RI\\) is the representation invariant.
- \\(r\\) and \\(r'\\) are the old and new concrete states.
- \\(y\\) is the returned result.

## **4.2 Caller and implementation responsibilities**

**Caller**

Must satisfy the operation's preconditions.

May rely on the documented postconditions when the operation succeeds.

**Implementation**

Must honor the operation's guarantees.

May rely on valid caller inputs and must preserve its representation invariant.

## **4.3 Stack operation contracts**

| Operation  | Precondition                  | Postcondition                                                    |
| ---------- | ----------------------------- | ---------------------------------------------------------------- |
| `Push(x)`  | Valid element                 | New stack is old stack followed by x                             |
| `Pop()`    | Count > 0                     | Returns old top and removes it                                   |
| `Peek()`   | Count > 0                     | Returns top without modifying stack                              |
| `TryPop()` | None for empty-state handling | Returns success and removes top, or failure with unchanged state |
| `Count`    | Valid object                  | Returns abstract sequence length                                 |
| `Clear()`  | Valid object                  | Abstract stack becomes empty                                     |

## **4.4 Old-state notation**

Postconditions often refer to values before execution.

For stack push:

\\[ Count'=old(Count)+1 \\]

\\[ Peek'=x \\]

However, these two conditions alone are insufficient.

A defective implementation could overwrite every existing element and still satisfy them.

The complete semantic condition is:

\\[ S'=old(S)\mathbin{\\|}[x] \\]

This guarantees preservation of all existing elements.

## **4.5 Frame conditions**

A frame condition specifies which state may change and which must remain unchanged.

For a stack observer:

\\[ S'=S \\]

For a list replacement operation at index \\(i\\):

\\[ L'[i]=x \\]

and:

\\[ \forall j\neq i,\quad L'[j]=L[j] \\]

The list length must remain unchanged:

\\[ |L'|=|L| \\]

Frame conditions prevent implementations from performing unintended mutations.

## **4.6 Exceptional behavior**

Contracts should specify what happens when an operation cannot complete normally.

```csharp
public T Pop()
{
    if (Count == 0)
        throw new InvalidOperationException(
            "Stack is empty.");

    // Remove and return top element.
}
```

A documented empty-stack exception is part of the API behavior.

It should not leave the stack partially modified.

### **Exception-safety guarantees**

| Guarantee          | Meaning                                                |
| ------------------ | ------------------------------------------------------ |
| No-throw guarantee | Operation does not throw under specified conditions    |
| Strong guarantee   | Failure leaves the original observable state unchanged |
| Basic guarantee    | Failure preserves validity but may change state        |
| No guarantee       | Failure may leave the object invalid                   |

For banking systems, strong exception safety is often desirable for local financial-state mutations.

It is not equivalent to database transaction atomicity or durable rollback.

## **4.7 C# contract validation**

C# interfaces express operation signatures, but they do not automatically enforce complete semantic contracts.

We can use runtime validation:

```csharp
public static class Contract
{
    public static void Require(
        bool condition,
        string message)
    {
        if (!condition)
            throw new ArgumentException(message);
    }

    public static void Ensure(
        bool condition,
        string message)
    {
        if (!condition)
            throw new InvalidOperationException(
                message);
    }

    public static void Invariant(
        bool condition,
        string message)
    {
        if (!condition)
            throw new InvalidOperationException(
                $"Invariant violated: {message}");
    }
}
```

Public APIs should still use appropriate exception types, such as `ArgumentOutOfRangeException` for invalid indices.

The generic contract helper is primarily useful for internal validation and educational implementations.

## **4.8 Contract validation has computational cost**

Suppose a set contains \\(n\\) elements.

A complete uniqueness invariant could require checking every pair:

\\[ \forall i\<j,\quad A[i]\neq A[j] \\]

A naive validator performs:

\\[ \frac{n(n-1)}2 \\]

comparisons.

Thus:

\\[ T\_{\text{validation}}(n)=\Theta(n^2) \\]

An otherwise constant-time operation could become quadratic if this validator runs after every mutation.

We must distinguish:

\\[ T\_{\text{core}} \\]

from:

\\[ T\_{\text{instrumented}} = T\_{\text{core}} + T\_{\text{validation}} + T\_{\text{tracing}} \\]

MiniDSA will expose explicit invariant-validation methods so that expensive diagnostic checks do not silently alter ordinary complexity guarantees.

# **Section 05 — Encapsulation, information hiding, mutability and ownership**

## **5.1 Encapsulation versus abstraction**

These concepts are closely related but solve different problems.

| Concept            | Fundamental question                                  |
| ------------------ | ----------------------------------------------------- |
| Abstraction        | What behavior should the consumer see?                |
| Encapsulation      | How do we protect the internal state?                 |
| Information hiding | Which implementation decisions should remain private? |
| Ownership          | Who is permitted to access or modify a resource?      |
| Immutability       | Can the state change after construction?              |

Abstraction defines the boundary. Encapsulation helps enforce it.

## **5.2 Representation exposure**

Consider an incorrectly designed stack:

```csharp
public class UnsafeStack<T>
{
    public List<T> Items { get; } = new();

    public void Push(T value)
    {
        Items.Add(value);
    }
}
```

A consumer can bypass the stack's LIFO contract:

```csharp
var stack = new UnsafeStack<int>();

stack.Push(10);
stack.Push(20);
stack.Push(30);

stack.Items.RemoveAt(0);
```

The consumer removed the bottom element without using a stack operation.

This is called representation exposure.

A safer implementation hides the storage:

```csharp
public sealed class SafeStack<T>
{
    private readonly List<T> _items = new();

    public int Count => _items.Count;

    public void Push(T value)
    {
        _items.Add(value);
    }
}
```

Exposed representation

Consumer

Public mutable storage

Consumer can bypass operation contracts.

Encapsulated representation

Consumer

ADT interface

Private storage

State changes through controlled operations.

## **5.3 Aliasing and shared mutable state**

Two references may point to the same object.

```csharp
var a = new List<int> { 10, 20 };

var b = a;

b.Add(30);

Console.WriteLine(a.Count); // 3
```

The assignment:

```csharp
b = a;
```

copies the reference, not the underlying list.

Aliasing is not inherently incorrect. It becomes dangerous when shared mutation violates assumptions about ownership or state stability.

## **5.4 Defensive copying**

Consider a constructor that accepts an external array.

```csharp
public sealed class TransactionBatch
{
    private readonly long[] _amounts;

    public TransactionBatch(long[] amounts)
    {
        _amounts = amounts;
    }
}
```

The caller still owns a reference to the same array.

```csharp
long[] amounts = [100, 200, 300];

var batch = new TransactionBatch(amounts);

amounts[0] = 999;
```

The batch's internal state has changed externally.

A defensive copy prevents this:

```csharp
public TransactionBatch(long[] amounts)
{
    ArgumentNullException.ThrowIfNull(amounts);

    _amounts = (long[])amounts.Clone();
}
```

For \\(n\\) elements:

\\[ T\_{\text{copy}}(n)=\Theta(n) \\]

\\[ S\_{\text{copy}}(n)=\Theta(n) \\]

For reference-type elements, this is only a shallow copy. The copied array may still contain references to shared mutable objects.

## **5.5 Read-only versus immutable**

```csharp
private readonly List<int> _items = new();
```

The `readonly` modifier prevents reassignment of the field outside permitted initialization contexts.

It does not prevent mutation of the list.

Similarly:

```csharp
IReadOnlyList<int> view = mutableList;
```

does not guarantee that `mutableList` will remain unchanged.

| Mechanism                     | What it protects                             |
| ----------------------------- | -------------------------------------------- |
| `readonly` field              | Field reassignment                           |
| `IReadOnlyList<T>`            | Mutation through that interface              |
| `ReadOnlySpan<T>`             | Element writes through that span             |
| Read-only wrapper             | Mutations through the wrapper                |
| `ImmutableArray<T>`           | Structural mutation through its ordinary API |
| Deeply immutable object graph | Nested mutable-state changes                 |

An immutable container containing mutable objects is not deeply immutable.

## **5.6 Mutable and persistent ADTs**

A mutable stack modifies its existing abstract state.

```csharp
stack.Push(30);
```

A persistent immutable stack produces a new stack while preserving the old one.

```csharp
using System.Collections.Immutable;

var s1 = ImmutableStack<int>.Empty.Push(10);

var s2 = s1.Push(20);

var s3 = s2.Push(30);
```

Persistent linked stacks can share immutable nodes without modifying previous versions.

Structural sharing allows many persistent data structures to avoid copying their entire representation.

For an immutable linked stack:

\\[ T\_{\text{push}}=\Theta(1) \\]

\\[ S\_{\text{new allocation}}=\Theta(1) \\]

We will explore persistent structures more deeply in later phases.

## **5.7 Ownership contracts**

A useful API explicitly distinguishes these ownership models.

| Ownership model           | Meaning                                                               |
| ------------------------- | --------------------------------------------------------------------- |
| Exclusive ownership       | One component controls mutation                                       |
| Borrowed read-only access | Temporary observation without mutation through the borrowed interface |
| Borrowed mutable access   | Temporary permission to modify                                        |
| Shared ownership          | Multiple components retain references                                 |
| Ownership transfer        | Responsibility moves to another component                             |
| Snapshot                  | Independent or immutable observation of state                         |

C# does not generally enforce exclusive ownership at the type-system level.

Therefore, ownership often depends on interface design, documentation, copying and disciplined implementation.

## **5.8 Concurrency and encapsulation**

Private fields do not automatically make an object thread-safe.

```csharp
private int _count;

public void Increment()
{
    _count++;
}
```

The increment is logically a read-modify-write operation.

Concurrent executions can interfere with each other.

Thread safety, synchronization, atomicity and linearizability are additional behavioral contracts. Our Lesson 004 MiniDSA implementations are explicitly single-threaded.

# **Section 06 — Behavioral equivalence and substitutability**

## **6.1 Representation equivalence**

Two concrete states are representation-equivalent when they map to the same abstract value.

\\[ r_1\sim r_2 \iff AF(r_1)=AF(r_2) \\]

For example, an array stack and a linked stack may both represent:

\\[ [10,20,30] \\]

Their physical memory layouts differ, but their abstract states are equivalent.

## **6.2 Observational equivalence**

Two implementations are observationally equivalent relative to a specified interface if consumers cannot distinguish them through permitted observations.

Let:

\\[ \tau=(op_1,op_2,\ldots,op_k) \\]

be a legal operation sequence.

For equivalent implementations \\(I_1\\) and \\(I_2\\):

\\[ Obs(I_1,\tau)=Obs(I_2,\tau) \\]

Observations may include returned values, documented exceptions, enumeration order and abstract state changes.

Execution time and memory consumption need not be identical unless those properties are part of the contract.

## **6.3 Worked example**

| Operation | Array stack | Linked stack |
| --------- | ----------- | ------------ |
| Create    | Empty       | Empty        |
| Push(10)  | Success     | Success      |
| Push(20)  | Success     | Success      |
| Peek()    | 20          | 20           |
| Push(30)  | Success     | Success      |
| Pop()     | 30          | 30           |
| Count     | 2           | 2            |
| Pop()     | 20          | 20           |

Both implementations produce the same observable history.

This single history is evidence of equivalence for that sequence, not a proof of equivalence for every possible sequence.

## **6.4 Liskov substitution principle**

The Liskov substitution principle states, broadly, that implementations of a type must preserve the behavioral expectations established by that type's contract.

If implementation \\(B\\) substitutes for abstraction \\(A\\), then:

\\[ P_A\Rightarrow P_B \\]

The implementation must not strengthen the caller's precondition.

And:

\\[ Q_B\Rightarrow Q_A \\]

Its guarantees must satisfy the abstraction's postcondition.

It must also preserve relevant invariants, exceptional behavior and history constraints.

### **Contract violation example**

Suppose:

```csharp
public interface IStack<T>
{
    void Push(T value);
    T Pop();
}
```

The documented stack accepts duplicate values.

An implementation that rejects duplicates:

```csharp
public void Push(T value)
{
    if (_items.Contains(value))
        throw new InvalidOperationException();

    _items.Add(value);
}
```

is not a valid substitute for that stack contract.

It introduces a stronger precondition:

\\[ value\notin S \\]

The original stack did not impose that restriction.

## **6.5 Semantic versus performance substitutability**

Consider two queues:

| Implementation            | Enqueue        | Dequeue |
| ------------------------- | -------------- | ------- |
| Array with front shifting | Amortized Θ(1) | Θ(n)    |
| Circular buffer           | Amortized Θ(1) | Θ(1)    |

Both may satisfy the same FIFO semantics.

But if the interface contract requires constant-time dequeue, the shifting implementation violates the performance contract.

**Behavioral compatibility does not automatically imply performance compatibility.**

## **6.6 Equality semantics**

Equality is especially important for generic sets and maps.

C# provides:

```csharp
EqualityComparer<T>.Default
```

and custom comparers:

```csharp
IEqualityComparer<T>
```

A comparer intended to define set membership should behave as an equivalence relation:

\\[ x\sim x \\]

\\[ x\sim y\Rightarrow y\sim x \\]

\\[ x\sim y\land y\sim z\Rightarrow x\sim z \\]

These properties are reflexivity, symmetry and transitivity.

For hash-based structures, another requirement is:

\\[ x\sim y\Rightarrow hash(x)=hash(y) \\]

The converse is not required. Different keys can share a hash code.

# **Section 07 — Stack and queue ADTs**

## **7.1 Stack: last-in, first-out**

The stack exposes operations at one end of a sequence.

\\[ S=[s_0,s_1,\ldots,s\_{n-1}] \\]

The top is:

\\[ top(S)=s\_{n-1} \\]

### **Stack contract**

| Operation | Abstract effect                |
| --------- | ------------------------------ |
| Push(x)   | Append x                       |
| Pop()     | Remove and return last element |
| Peek()    | Return last element            |
| Count     | Return sequence length         |
| IsEmpty   | Test whether length is zero    |

## **7.2 Queue: first-in, first-out**

A queue exposes insertion at one end and removal at the other.

\\[ Q=[q_0,q_1,\ldots,q\_{n-1}] \\]

Enqueue:

\\[ enqueue(Q,x)=Q\mathbin{\\|}[x] \\]

Dequeue:

\\[ dequeue([x]\mathbin{\\|}Q)=(Q,x) \\]

Peek:

\\[ peek([x]\mathbin{\\|}Q)=x \\]

## **7.3 Stack versus queue execution simulator**

Stack — LIFOQueue — FIFO

PushPop

Count: 3Clear

Initial state: [10, 20, 30]

Abstract behavior simulator. Display capacity is limited to six elements; the mathematical ADTs have no such limit.

## **7.4 Array-backed stack architecture**

An array-backed stack maintains:

```plaintext
buffer
count
capacity = buffer.Length
```

Push:

```plaintext
IF count = capacity
    expand buffer
END IF

buffer[count] ← value
count ← count + 1
```

Pop:

```plaintext
REQUIRE count > 0

count ← count - 1
value ← buffer[count]
buffer[count] ← default

RETURN value
```

Clearing the vacated slot is important for reference-containing types because otherwise the backing array may retain objects unnecessarily.

## **7.5 Circular queue architecture**

A circular queue maintains:

```plaintext
buffer
head
count
```

The next insertion position is:

\\[ tail=(head+count)\bmod capacity \\]

The abstraction function is:

\\[ AF(buffer,head,count) = [buffer\_{(head+i)\bmod capacity}]\_{i=0}^{count-1} \\]

Its representation invariant is:

\\[ capacity>0 \\]

\\[ 0\leq head\<capacity \\]

\\[ 0\leq count\leq capacity \\]

## **7.6 Circular queue wraparound simulator**

Head index

# **3**

Next tail index

# **1**

Free slots

# **2**

Abstract queue — front to rear

**[10, 20, 30]**

ResetEnqueue 40Dequeue

Fixed-capacity demonstration. A resizable circular queue would expand when full.

The initial concrete buffer is:

\\[ [30,\\\_,\\\_,10,20] \\]

But the abstract queue is:

\\[ [10,20,30] \\]

The abstraction function, rather than physical array order, determines the observable FIFO sequence.

## **7.7 Correctness of circular enqueue**

Assume:

\\[ count\<capacity \\]

The insertion index is:

\\[ j=(head+count)\bmod capacity \\]

The existing logical elements occupy:

\\[ (head+i)\bmod capacity \\]

for:

\\[ 0\leq i\<count \\]

Because \\(count\<capacity\\), the new index does not overlap any occupied logical position.

After insertion and incrementing count:

\\[ AF(r')=AF(r)\mathbin{\\|}[x] \\]

Therefore, FIFO order is preserved.

# **Section 08 — List ADT**

## **8.1 Mathematical specification**

A list is a finite ordered sequence.

\\[ List(T)=T^\* \\]

Unlike a stack or queue, a list exposes positional operations throughout the sequence.

| Operation   | Valid index         |
| ----------- | ------------------- |
| Get(i)      | \\(0\leq i\<n\\)    |
| Set(i,x)    | \\(0\leq i\<n\\)    |
| Insert(i,x) | \\(0\leq i\leq n\\) |
| RemoveAt(i) | \\(0\leq i\<n\\)    |

Notice that insertion at index \\(n\\) is valid, but reading or removing at index \\(n\\) is not.

## **8.2 Formal insertion semantics**

Given:

\\[ L=[a_0,\ldots,a\_{n-1}] \\]

Insert \\(x\\) at index \\(i\\):

\\[ L'=L[0:i]\mathbin{\\|}[x]\mathbin{\\|}L[i:n] \\]

The notation uses half-open slices.

The postcondition includes:

\\[ |L'|=n+1 \\]

## **8.3 Array insertion and element movement**

Insert 99 at index

## **2**

Existing elements moved

# **4**

New element writes

# **1**

Assumes sufficient array capacity. Resizing would introduce additional copying.

## **8.4 Exact insertion cost**

For an array-backed list of length \\(n\\), inserting at index \\(i\\) moves:

\\[ M\_{\text{insert}}(n,i)=n-i \\]

For insertion at the beginning:

\\[ M(n,0)=n \\]

For insertion at the end:

\\[ M(n,n)=0 \\]

Assuming every insertion position is equally likely:

\\[ E[M] = \frac{1}{n+1}\sum\_{i=0}^{n}(n-i) \\]

\\[ \boxed{E[M]=\frac n2} \\]

## **8.5 Removal cost**

Removing index \\(i\\) requires shifting the remaining suffix left.

\\[ M\_{\text{remove}}(n,i)=n-i-1 \\]

If the removal index is uniformly distributed:

\\[ \boxed{E[M]=\frac{n-1}{2}} \\]

These formulas count element movements, not all CPU instructions.

## **8.6 List representation choices**

| Operation               | Dynamic array       | Singly linked list     |
| ----------------------- | ------------------- | ---------------------- |
| Get by index            | Θ(1)                | Θ(n) worst case        |
| Set by index            | Θ(1)                | Θ(n) worst case        |
| Append                  | Amortized Θ(1)      | Θ(1) with tail pointer |
| Prepend                 | Θ(n)                | Θ(1)                   |
| Insert after known node | Θ(n) worst case     | Θ(1)                   |
| Find value              | Θ(n)                | Θ(n)                   |
| Memory locality         | Generally favorable | Allocation-dependent   |

The same List ADT supports different engineering trade-offs.

# **Section 09 — Set and map ADTs**

## **9.1 Set ADT**

A set represents a collection of distinct elements under a defined equality relation.

\\[ Set(T)=\mathcal{P}\_{fin}(T) \\]

Here, \\(\mathcal{P}\_{fin}(T)\\) denotes the collection of finite subsets of \\(T\\), assuming ordinary equality. With a custom equivalence relation, the abstract elements can instead be viewed as equivalence classes.

The principal operations are:

\\[ add(S,x)=S\cup\\{x\\} \\]

\\[ remove(S,x)=S\setminus\\{x\\} \\]

\\[ contains(S,x)=(x\in S) \\]

## **9.2 Set algebraic laws**

Idempotent insertion:

\\[ add(add(S,x),x)=add(S,x) \\]

Idempotent removal:

\\[ remove(remove(S,x),x)=remove(S,x) \\]

Commutative insertion:

\\[ add(add(S,x),y)=add(add(S,y),x) \\]

Cardinality after insertion:

\\[ |S\cup\\{x\\}|= \begin{cases} |S|,&x\in S\\\ |S|+1,&x\notin S \end{cases} \\]

These are semantic laws, independent of whether the implementation uses hashing, trees or linear scanning.

## **9.3 Set operations visualization**

UnionIntersectionA − BSym. diff.

Result

## **{1, 2, 3, 4, 5, 6}**

A = {1, 2, 3, 4}; B = {3, 4, 5, 6}

## **9.4 Map ADT**

A map associates unique keys with values.

Mathematically, it is a finite partial function:

\\[ M:K\rightharpoonup V \\]

Its domain is:

\\[ dom(M)=\\{k\mid M(k)\text{ is defined}\\} \\]

Map operations include:

\\[ put(M,k,v)=M[k\mapsto v] \\]

\\[ remove(M,k)=M\setminus\\{k\mapsto M(k)\\} \\]

\\[ containsKey(M,k)=(k\in dom(M)) \\]

## **9.5 Map update versus insertion**

Suppose:

\\[ M=\\{A\mapsto100,B\mapsto200\\} \\]

Executing:

```plaintext
Put(A, 150)
```

produces:

\\[ M'=\\{A\mapsto150,B\mapsto200\\} \\]

The cardinality remains two.

Executing:

```plaintext
Put(C, 300)
```

produces:

\\[ M''=\\{A\mapsto150,B\mapsto200,C\mapsto300\\} \\]

The cardinality increases to three.

Keys must be unique under the selected equality relation. Values need not be unique.

## **9.6 Map algebraic laws**

For any valid key:

\\[ get(put(M,k,v),k)=v \\]

Repeated updates:

\\[ put(put(M,k,v_1),k,v_2)=put(M,k,v_2) \\]

For distinct keys:

\\[ k_1\neq k_2 \\]

\\[ put(put(M,k_1,v_1),k_2,v_2) = put(put(M,k_2,v_2),k_1,v_1) \\]

The last law concerns abstract mapping equality, not necessarily iteration order.

## **9.7 Equality and mutable keys**

A map key should remain stable with respect to its equality and hash semantics while stored.

For example:

```csharp
public sealed class AccountKey
{
    public string AccountId { get; set; } = "";
}
```

If a comparer uses `AccountId`, changing it after insertion can invalidate a hash table's lookup assumptions or introduce duplicate-equivalent keys.

A safer domain model is:

```csharp
public readonly record struct AccountKey(
    string AccountId);
```

The same consideration applies to set elements.

## **9.8 ADT comparison**

| Property                   | Stack   | Queue   | List     | Set          | Map          |
| -------------------------- | ------- | ------- | -------- | ------------ | ------------ |
| Ordered sequence semantics | Yes     | Yes     | Yes      | Not required | Not required |
| Duplicates                 | Allowed | Allowed | Allowed  | No           | Keys: no     |
| Positional access          | No      | No      | Yes      | No           | No           |
| Primary lookup             | Top     | Front   | Index    | Membership   | Key          |
| Primary removal            | Top     | Front   | Index    | Element      | Key          |
| Core invariant             | LIFO    | FIFO    | Sequence | Uniqueness   | Unique keys  |

# **Section 10 — Generic C# interface architecture**

## **10.1 MiniDSA design objectives**

We will extend the previous instrumentation and tracing architecture with a new ADT layer.

The design must separate:

- Abstract operation contracts.
- Concrete storage representations.
- Representation validation.
- Operation-count instrumentation.
- Deterministic execution traces.
- Software verification.

\#chatgpt-mermaid-\_r_37s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_37s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_37s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_37s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_37s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_37s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_37s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_37s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_37s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_37s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_37s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_37s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_37s\_ p{margin:0;}#chatgpt-mermaid-\_r_37s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_37s\_ .label text,#chatgpt-mermaid-\_r_37s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ .node rect,#chatgpt-mermaid-\_r_37s\_ .node circle,#chatgpt-mermaid-\_r_37s\_ .node ellipse,#chatgpt-mermaid-\_r_37s\_ .node polygon,#chatgpt-mermaid-\_r_37s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ .rough-node .label text,#chatgpt-mermaid-\_r_37s\_ .node .label text,#chatgpt-mermaid-\_r_37s\_ .image-shape .label,#chatgpt-mermaid-\_r_37s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_37s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ .rough-node .label,#chatgpt-mermaid-\_r_37s\_ .node .label,#chatgpt-mermaid-\_r_37s\_ .image-shape .label,#chatgpt-mermaid-\_r_37s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_37s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_37s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_37s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_37s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_37s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_37s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_37s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_37s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_37s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_37s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_37s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_37s\_ .icon-shape,#chatgpt-mermaid-\_r_37s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_37s\_ .icon-shape p,#chatgpt-mermaid-\_r_37s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_37s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_37s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_37s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_37s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_37s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_37s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_37s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_37s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_37s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_37s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_37s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_37s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_37s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_37s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_37s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_37s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ .node rect,#chatgpt-mermaid-\_r_37s\_ .node circle,#chatgpt-mermaid-\_r_37s\_ .node ellipse,#chatgpt-mermaid-\_r_37s\_ .node polygon,#chatgpt-mermaid-\_r_37s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_37s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_37s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_37s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_37s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_37s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Consumer / BankingapplicationGeneric ADT interfacesReference implementationsPrivate storageRepresentation invariantvalidationTracing decoratorsImmutable execution eventsOperation countersDeterministic inputgeneratorsContract and differentialtests

The reference implementations are intentionally simple. Advanced custom memory layouts, hash tables and balanced trees will receive dedicated lessons.

## **10.2 Generic type parameters**

A generic interface defines behavior independently of a particular element type.

```csharp
public interface IStack<T>
{
    int Count { get; }

    void Push(T value);

    T Pop();
}
```

Possible instantiations include:

```csharp
IStack<int>
IStack<long>
IStack<string>
IStack<BankTransaction>
```

The abstract LIFO contract is unchanged.

## **10.3 Generic constraints**

For map keys, we can express a non-null key expectation:

```csharp
public interface IMap<TKey, TValue>
    where TKey : notnull
{
    // Map operations
}
```

The `notnull` constraint participates in C# nullable analysis. It is not sufficient by itself to prevent every runtime null argument.

Implementations should enforce the actual runtime contract where necessary.

## **10.4 Covariance and contravariance**

An output-only interface can support covariance:

```csharp
public interface IReadOnlyStack<out T>
{
    int Count { get; }

    T Peek();
}
```

A consumer-only interface can support contravariance:

```csharp
public interface IPushTarget<in T>
{
    void Push(T value);
}
```

A mutable stack both consumes and produces `T`.

Therefore, the complete stack interface is invariant in its type parameter.

Generic variance conversions apply to compatible reference-type arguments, not arbitrary value-type substitutions.

## **10.5 MiniDSA interface definitions**

`Contracts/AbstractDataTypes.cs`

```csharp
using System.Diagnostics.CodeAnalysis;

namespace MiniDSA.Core.Contracts;

public interface ICounted
{
    int Count { get; }

    bool IsEmpty => Count == 0;
}

public interface IStack<T> : ICounted
{
    void Push(T value);

    T Pop();

    T Peek();

    bool TryPop(
        [MaybeNullWhen(false)] out T value);
}

public interface IQueue<T> : ICounted
{
    void Enqueue(T value);

    T Dequeue();

    T Peek();

    bool TryDequeue(
        [MaybeNullWhen(false)] out T value);
}

public interface ISequence<T> : ICounted
{
    T Get(int index);

    void Set(int index, T value);

    void Insert(int index, T value);

    T RemoveAt(int index);

    void Add(T value);
}

public interface ISetAdt<T> : ICounted
{
    bool Add(T value);

    bool Remove(T value);

    bool Contains(T value);
}

public interface IMap<TKey, TValue> : ICounted
    where TKey : notnull
{
    // True if a new key was inserted.
    // False if an existing value was replaced.
    bool Put(TKey key, TValue value);

    bool Remove(TKey key);

    bool ContainsKey(TKey key);

    TValue Get(TKey key);

    bool TryGetValue(
        TKey key,
        [MaybeNullWhen(false)] out TValue value);
}

public interface IRepresentationCheck
{
    void ValidateRepresentation();
}
```

`ISequence<T>` is used instead of `IList<T>` to avoid confusion with the existing .NET collection interface.

`IRepresentationCheck` is separate from the public ADT contract because representation validation is an implementation-level diagnostic concern.

## **10.6 Interface behavioral contracts**

| Method               | Normal success                 | Failure behavior                             |
| -------------------- | ------------------------------ | -------------------------------------------- |
| `Pop()`              | Removes top                    | Empty: `InvalidOperationException`           |
| `Dequeue()`          | Removes front                  | Empty: `InvalidOperationException`           |
| `TryPop()`           | Returns true and removes top   | Empty: false, default output                 |
| `TryDequeue()`       | Returns true and removes front | Empty: false, default output                 |
| `Get(index)`         | Returns indexed value          | Invalid index: `ArgumentOutOfRangeException` |
| `Set(index,x)`       | Replaces indexed value         | Invalid index: same exception                |
| `Set.Add(x)`         | True if newly inserted         | Duplicate: false                             |
| `Map.Put(k,v)`       | True if newly inserted         | Existing key: replace, return false          |
| `Map.Get(k)`         | Returns associated value       | Missing key: `KeyNotFoundException`          |
| `Map.TryGetValue(k)` | True and associated value      | Missing key: false, default output           |

For these documented invalid-input and empty-state cases, the abstract collection remains unchanged.

The implementations do not promise recovery from arbitrary runtime failures, hostile comparers or concurrent mutation.

## **10.7 Proposed repository extension**

```plaintext
MiniDSA/
├── src/MiniDSA.Core/
│   ├── Contracts/
│   │   ├── AbstractDataTypes.cs
│   │   └── Contract.cs
│   ├── Collections/
│   │   ├── ArrayStack.cs
│   │   ├── LinkedStack.cs
│   │   ├── CircularQueue.cs
│   │   ├── ArraySequence.cs
│   │   ├── LinearSet.cs
│   │   └── LinearMap.cs
│   ├── Instrumentation/        # Lesson 002
│   ├── Generation/             # Lessons 002–003
│   └── Tracing/
│       ├── TraceBuffer.cs      # Lesson 003
│       ├── AdtTraceEvent.cs
│       └── TracedStack.cs
├── tests/MiniDSA.Tests/
│   ├── StackContractTests.cs
│   ├── QueueContractTests.cs
│   ├── SequenceContractTests.cs
│   ├── SetMapContractTests.cs
│   └── AdtTraceTests.cs
└── labs/MiniDSA.Labs/
    ├── AdtComplexityExperiments.cs
    └── BankingAdtExperiments.cs
```

The previous lesson delivered inline source rather than a compiled MiniDSA repository. This is consequently a source-level additive extension, not a verified modification of an existing package.

# **Section 11 — MiniDSA reference implementations**

## **11.1 Shared capacity-growth helper**

Dynamic array implementations need a capacity-growth policy.

For this lesson, we use geometric doubling.

```csharp
namespace MiniDSA.Core.Collections;

internal static class CapacityGrowth
{
    public static int Next(int current)
    {
        if (current < 0 ||
            current >= Array.MaxLength)
        {
            throw new InvalidOperationException(
                "Maximum array capacity reached.");
        }

        long next = Math.Max(
            4L,
            2L * current);

        return (int)Math.Min(
            next,
            Array.MaxLength);
    }
}
```

Using `long` for the intermediate multiplication avoids signed `int` overflow during capacity calculation.

`Array.MaxLength` is an upper runtime limit, not a guarantee that allocation will succeed.

## **11.2 Array-backed stack**

`Collections/ArrayStack.cs`

```csharp
using System.Diagnostics.CodeAnalysis;
using MiniDSA.Core.Contracts;
using MiniDSA.Core.Instrumentation;

namespace MiniDSA.Core.Collections;

public sealed class ArrayStack<T> :
    IStack<T>,
    IRepresentationCheck
{
    private T[] _buffer;
    private int _count;

    private readonly OperationCounter? _counter;

    public ArrayStack(
        int capacity = 4,
        OperationCounter? counter = null)
    {
        ArgumentOutOfRangeException
            .ThrowIfNegative(capacity);

        _buffer = new T[capacity];
        _counter = counter;

        ValidateRepresentation();
    }

    public int Count => _count;

    public void Push(T value)
    {
        if (_count == _buffer.Length)
            Grow();

        _buffer[_count] = value;
        _counter?.Write();

        _count++;
    }

    public T Pop()
    {
        if (!TryPop(out T? value))
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }

        return value!;
    }

    public bool TryPop(
        [MaybeNullWhen(false)] out T value)
    {
        if (_count == 0)
        {
            value = default;
            return false;
        }

        _count--;

        value = _buffer[_count];
        _counter?.Read();

        _buffer[_count] = default!;
        _counter?.Write();

        return true;
    }

    public T Peek()
    {
        if (_count == 0)
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }

        _counter?.Read();

        return _buffer[_count - 1];
    }

    private void Grow()
    {
        int capacity =
            CapacityGrowth.Next(_buffer.Length);

        var next = new T[capacity];

        for (int i = 0; i < _count; i++)
        {
            next[i] = _buffer[i];

            _counter?.Read();
            _counter?.Write();
        }

        _buffer = next;
    }

    public void ValidateRepresentation()
    {
        Contract.Invariant(
            _buffer is not null &&
            _count >= 0 &&
            _count <= _buffer.Length,
            "Invalid array stack state.");
    }
}
```

This implementation reuses the Lesson 002 `OperationCounter`.

For Lesson 004 collection experiments, the counter measures selected element-slot reads and writes. It does not count every branch, index increment, allocation or metadata assignment.

This is a narrower cost convention than the Lesson 003 full primitive-event model.

## **11.3 Linked stack**

`Collections/LinkedStack.cs`

```csharp
using System.Diagnostics.CodeAnalysis;
using MiniDSA.Core.Contracts;

namespace MiniDSA.Core.Collections;

public sealed class LinkedStack<T> :
    IStack<T>,
    IRepresentationCheck
{
    private sealed class Node
    {
        public readonly T Value;
        public readonly Node? Next;

        public Node(T value, Node? next)
        {
            Value = value;
            Next = next;
        }
    }

    private Node? _top;
    private int _count;

    public int Count => _count;

    public void Push(T value)
    {
        int nextCount = checked(_count + 1);

        var node = new Node(value, _top);

        _top = node;
        _count = nextCount;
    }

    public T Pop()
    {
        if (!TryPop(out T? value))
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }

        return value!;
    }

    public bool TryPop(
        [MaybeNullWhen(false)] out T value)
    {
        if (_top is null)
        {
            value = default;
            return false;
        }

        value = _top.Value;
        _top = _top.Next;

        _count--;

        return true;
    }

    public T Peek()
    {
        if (_top is null)
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }

        return _top.Value;
    }

    public void ValidateRepresentation()
    {
        Contract.Invariant(
            _count >= 0,
            "Negative stack count.");

        long visited = 0;

        Node? current = _top;

        while (current is not null)
        {
            visited++;

            Contract.Invariant(
                visited <= _count,
                "Cycle or count mismatch.");

            current = current.Next;
        }

        Contract.Invariant(
            visited == _count,
            "Node count mismatch.");
    }
}
```

### **Representation invariant**

The linked stack must satisfy:

\\[ count\geq0 \\]

\\[ count=0\iff top=null \\]

The reachable node chain must be acyclic and contain exactly `count` nodes.

### **Abstraction function**

If the linked chain is:

\\[ top\rightarrow x_0\rightarrow x_1\rightarrow\cdots\rightarrow x\_{n-1} \\]

Then, using our bottom-to-top abstract convention:

\\[ AF(top)=[x\_{n-1},\ldots,x_1,x_0] \\]

The validator takes linear time on a valid representation. It is intentionally not called automatically after every operation.

## **11.4 Circular queue implementation**

`Collections/CircularQueue.cs`

```csharp
using System.Diagnostics.CodeAnalysis;
using MiniDSA.Core.Contracts;
using MiniDSA.Core.Instrumentation;

namespace MiniDSA.Core.Collections;

public sealed class CircularQueue<T> :
    IQueue<T>,
    IRepresentationCheck
{
    private T[] _buffer;
    private int _head;
    private int _count;

    private readonly OperationCounter? _counter;

    public CircularQueue(
        int capacity = 4,
        OperationCounter? counter = null)
    {
        ArgumentOutOfRangeException
            .ThrowIfNegativeOrZero(capacity);

        _buffer = new T[capacity];
        _counter = counter;
    }

    public int Count => _count;

    private int PhysicalIndex(int logicalIndex)
    {
        return (int)(
            ((long)_head + logicalIndex)
            % _buffer.Length);
    }

    public void Enqueue(T value)
    {
        if (_count == _buffer.Length)
            Grow();

        int tail = PhysicalIndex(_count);

        _buffer[tail] = value;
        _counter?.Write();

        _count++;
    }

    public T Dequeue()
    {
        if (!TryDequeue(out T? value))
        {
            throw new InvalidOperationException(
                "Queue is empty.");
        }

        return value!;
    }

    public bool TryDequeue(
        [MaybeNullWhen(false)] out T value)
    {
        if (_count == 0)
        {
            value = default;
            return false;
        }

        value = _buffer[_head];
        _counter?.Read();

        _buffer[_head] = default!;
        _counter?.Write();

        _head = PhysicalIndex(1);
        _count--;

        return true;
    }

    public T Peek()
    {
        if (_count == 0)
        {
            throw new InvalidOperationException(
                "Queue is empty.");
        }

        _counter?.Read();

        return _buffer[_head];
    }

    private void Grow()
    {
        var next = new T[
            CapacityGrowth.Next(_buffer.Length)];

        for (int i = 0; i < _count; i++)
        {
            next[i] =
                _buffer[PhysicalIndex(i)];

            _counter?.Read();
            _counter?.Write();
        }

        _buffer = next;
        _head = 0;
    }

    public void ValidateRepresentation()
    {
        Contract.Invariant(
            _buffer.Length > 0 &&
            _head >= 0 &&
            _head < _buffer.Length &&
            _count >= 0 &&
            _count <= _buffer.Length,
            "Invalid circular queue state.");
    }
}
```

The use of `long` in `PhysicalIndex` prevents intermediate overflow when adding two large nonnegative `int` values.

## **11.5 Circular queue resizing**

Suppose the concrete state is:

```plaintext
Capacity = 5
Head     = 3
Count    = 5
Buffer   = [30, 40, 50, 10, 20]
```

The logical queue is:

```plaintext
[10, 20, 30, 40, 50]
```

During resizing, the elements must be copied in logical order rather than physical order.

The concrete representation changes while the abstract queue remains identical.

Formally:

\\[ AF(r\_{\text{old}})=AF(r\_{\text{new}}) \\]

The resize operation is an internal representation transformation, not an abstract queue mutation.

## **11.6 Array sequence implementation**

For this introductory lesson, we can use the .NET `List<T>` as a trusted storage component and implement our own ADT contract over it.

`Collections/ArraySequence.cs`

```csharp
using MiniDSA.Core.Contracts;

namespace MiniDSA.Core.Collections;

public sealed class ArraySequence<T> :
    ISequence<T>,
    IRepresentationCheck
{
    private readonly List<T> _items = new();

    public int Count => _items.Count;

    private void CheckIndex(int index)
    {
        if ((uint)index >= (uint)Count)
        {
            throw new ArgumentOutOfRangeException(
                nameof(index));
        }
    }

    public T Get(int index)
    {
        CheckIndex(index);

        return _items[index];
    }

    public void Set(int index, T value)
    {
        CheckIndex(index);

        _items[index] = value;
    }

    public void Insert(int index, T value)
    {
        if ((uint)index > (uint)Count)
        {
            throw new ArgumentOutOfRangeException(
                nameof(index));
        }

        _items.Insert(index, value);
    }

    public T RemoveAt(int index)
    {
        CheckIndex(index);

        T value = _items[index];

        _items.RemoveAt(index);

        return value;
    }

    public void Add(T value)
    {
        _items.Add(value);
    }

    public void ValidateRepresentation()
    {
        Contract.Invariant(
            Count >= 0 &&
            Count <= _items.Capacity,
            "Invalid sequence state.");
    }
}
```

This implementation delegates storage management to `List<T>`. It does not claim to implement dynamic array internals from scratch.

That distinction is important: we are learning the ADT contract first.

## **11.7 Linear set implementation**

`Collections/LinearSet.cs`

```csharp
using MiniDSA.Core.Contracts;

namespace MiniDSA.Core.Collections;

public sealed class LinearSet<T> :
    ISetAdt<T>,
    IRepresentationCheck
{
    private readonly List<T> _items = new();

    private readonly IEqualityComparer<T> _equality;

    public LinearSet(
        IEqualityComparer<T>? equality = null)
    {
        _equality = equality ??
            EqualityComparer<T>.Default;
    }

    public int Count => _items.Count;

    private int Find(T value)
    {
        for (int i = 0; i < _items.Count; i++)
        {
            if (_equality.Equals(
                _items[i], value))
            {
                return i;
            }
        }

        return -1;
    }

    public bool Contains(T value)
    {
        return Find(value) >= 0;
    }

    public bool Add(T value)
    {
        if (Contains(value))
            return false;

        _items.Add(value);

        return true;
    }

    public bool Remove(T value)
    {
        int index = Find(value);

        if (index < 0)
            return false;

        _items.RemoveAt(index);

        return true;
    }

    public void ValidateRepresentation()
    {
        for (int i = 0; i < Count; i++)
        {
            for (int j = i + 1; j < Count; j++)
            {
                Contract.Invariant(
                    !_equality.Equals(
                        _items[i],
                        _items[j]),
                    "Duplicate-equivalent elements.");
            }
        }
    }
}
```

### **Abstraction function**

\\[ AF(items)=\\{items_i\mid0\leq i\<n\\} \\]

### **Representation invariant**

\\[ \forall i\<j,\quad items_i\not\sim items_j \\]

The implementation uses linear membership search rather than hashing.

This makes the equality contract and uniqueness invariant easy to inspect.

## **11.8 Linear map implementation**

`Collections/LinearMap.cs`

```csharp
using System.Diagnostics.CodeAnalysis;
using MiniDSA.Core.Contracts;

namespace MiniDSA.Core.Collections;

public sealed class LinearMap<TKey, TValue> :
    IMap<TKey, TValue>,
    IRepresentationCheck
    where TKey : notnull
{
    private readonly List<
        KeyValuePair<TKey, TValue>> _entries = new();

    private readonly IEqualityComparer<TKey>
        _equality;

    public LinearMap(
        IEqualityComparer<TKey>? equality = null)
    {
        _equality = equality ??
            EqualityComparer<TKey>.Default;
    }

    public int Count => _entries.Count;

    private int Find(TKey key)
    {
        ArgumentNullException.ThrowIfNull(key);

        for (int i = 0; i < Count; i++)
        {
            if (_equality.Equals(
                _entries[i].Key, key))
            {
                return i;
            }
        }

        return -1;
    }

    public bool Put(TKey key, TValue value)
    {
        int index = Find(key);

        if (index >= 0)
        {
            // Preserve the existing key representative.
            _entries[index] =
                new KeyValuePair<TKey, TValue>(
                    _entries[index].Key,
                    value);

            return false;
        }

        _entries.Add(
            new KeyValuePair<TKey, TValue>(
                key, value));

        return true;
    }

    public bool ContainsKey(TKey key)
    {
        return Find(key) >= 0;
    }

    public bool TryGetValue(
        TKey key,
        [MaybeNullWhen(false)] out TValue value)
    {
        int index = Find(key);

        if (index < 0)
        {
            value = default;
            return false;
        }

        value = _entries[index].Value;

        return true;
    }

    public TValue Get(TKey key)
    {
        if (!TryGetValue(key, out TValue? value))
        {
            throw new KeyNotFoundException();
        }

        return value!;
    }

    public bool Remove(TKey key)
    {
        int index = Find(key);

        if (index < 0)
            return false;

        _entries.RemoveAt(index);

        return true;
    }

    public void ValidateRepresentation()
    {
        for (int i = 0; i < Count; i++)
        {
            Contract.Invariant(
                _entries[i].Key is not null,
                "Null map key.");

            for (int j = i + 1; j < Count; j++)
            {
                Contract.Invariant(
                    !_equality.Equals(
                        _entries[i].Key,
                        _entries[j].Key),
                    "Duplicate-equivalent map keys.");
            }
        }
    }
}
```

### **Important implementation decision**

When an equivalent key already exists, `Put` preserves the original stored key representative and replaces only its associated value.

For example, with a case-insensitive comparer, inserting `"ACCOUNT-A"` and subsequently updating `"account-a"` changes the value of the same abstract key.

This is a deliberate contract choice.

## **11.9 Implementation correctness summary**

| Implementation | Representation invariant       | Abstraction function           |
| -------------- | ------------------------------ | ------------------------------ |
| Array stack    | Count within capacity          | Occupied array prefix          |
| Linked stack   | Acyclic chain, correct count   | Reverse of top-to-bottom chain |
| Circular queue | Valid head, count and capacity | Logical circular sequence      |
| Array sequence | Valid underlying list          | Ordered list contents          |
| Linear set     | No equivalent duplicates       | Finite set of elements         |
| Linear map     | Unique non-null keys           | Finite key-value mapping       |

The reference implementations assume stable element/key equality, valid comparers, single-threaded use and successful resource allocation.

# **Section 12 — Instrumentation and deterministic ADT operation traces**

## **12.1 Two different observation layers**

Lesson 003 introduced source-level and domain-level execution tracing.

For ADTs, we must distinguish two observation layers.

**Abstract operation trace**

Push(10), Push(20), Pop() → 20

**Concrete implementation**

Array stack or linked stack

**Representation-level instrumentation**

Element reads, writes, copies, allocations

Abstract traces should be equivalent across behaviorally equivalent implementations.

Representation-level operation counts may differ.

## **12.2 Immutable ADT trace event**

`Tracing/AdtTraceEvent.cs`

```csharp
namespace MiniDSA.Core.Tracing;

public enum AdtOperation
{
    Push,
    Pop,
    Peek,
    TryPop
}

public enum AdtOutcome
{
    Success,
    Empty,
    InvalidOperation
}

public readonly record struct AdtTraceEvent(
    long Sequence,
    AdtOperation Operation,
    string? Argument,
    string? Result,
    int CountBefore,
    int CountAfter,
    AdtOutcome Outcome
);
```

The trace stores scalar values and immutable strings rather than retaining arbitrary mutable element references.

This preserves historical evidence even when the original objects change later.

## **12.3 Deterministic value formatting**

For generic ADTs, calling arbitrary `ToString()` methods is not necessarily deterministic.

Possible problems include:

- Culture-dependent numeric formatting.
- Mutable object state.
- Random or process-specific identifiers.
- Unstable collection ordering.
- Sensitive financial information.

For an integer stack, use:

```csharp
using System.Globalization;

Func<int, string> formatter =
    value => value.ToString(
        CultureInfo.InvariantCulture);
```

For banking records, use a deliberately selected immutable identifier or redacted projection.

## **12.4 Tracing decorator**

`Tracing/TracedStack.cs`

```csharp
using System.Collections.Immutable;
using System.Diagnostics.CodeAnalysis;
using MiniDSA.Core.Contracts;

namespace MiniDSA.Core.Tracing;

public sealed class TracedStack<T> : IStack<T>
{
    private readonly IStack<T> _inner;

    private readonly Func<T, string> _format;

    private readonly TraceBuffer<AdtTraceEvent>
        _trace;

    private long _sequence;

    public TracedStack(
        IStack<T> inner,
        Func<T, string> formatter,
        int maxTraceEvents = 10_000)
    {
        ArgumentNullException.ThrowIfNull(inner);
        ArgumentNullException.ThrowIfNull(formatter);

        _inner = inner;
        _format = formatter;

        _trace =
            new TraceBuffer<AdtTraceEvent>(
                maxTraceEvents);
    }

    public int Count => _inner.Count;

    public ImmutableArray<AdtTraceEvent>
        Trace => _trace.Snapshot();

    public long DroppedEvents =>
        _trace.DroppedEvents;

    private void Record(
        AdtOperation operation,
        string? argument,
        string? result,
        int before,
        AdtOutcome outcome)
    {
        _trace.Add(new AdtTraceEvent(
            Sequence: _sequence++,
            Operation: operation,
            Argument: argument,
            Result: result,
            CountBefore: before,
            CountAfter: Count,
            Outcome: outcome
        ));
    }

    public void Push(T value)
    {
        int before = Count;

        string argument = _format(value);

        _inner.Push(value);

        Record(
            AdtOperation.Push,
            argument,
            null,
            before,
            AdtOutcome.Success);
    }

    public T Pop()
    {
        int before = Count;

        T value;

        try
        {
            value = _inner.Pop();
        }
        catch (InvalidOperationException)
        {
            Record(
                AdtOperation.Pop,
                null,
                null,
                before,
                AdtOutcome.InvalidOperation);

            throw;
        }

        Record(
            AdtOperation.Pop,
            null,
            _format(value),
            before,
            AdtOutcome.Success);

        return value;
    }

    public T Peek()
    {
        int before = Count;

        T value;

        try
        {
            value = _inner.Peek();
        }
        catch (InvalidOperationException)
        {
            Record(
                AdtOperation.Peek,
                null,
                null,
                before,
                AdtOutcome.InvalidOperation);

            throw;
        }

        Record(
            AdtOperation.Peek,
            null,
            _format(value),
            before,
            AdtOutcome.Success);

        return value;
    }

    public bool TryPop(
        [MaybeNullWhen(false)] out T value)
    {
        int before = Count;

        bool success = _inner.TryPop(out value);

        Record(
            AdtOperation.TryPop,
            null,
            success ? _format(value!) : null,
            before,
            success
                ? AdtOutcome.Success
                : AdtOutcome.Empty);

        return success;
    }
}
```

The decorator reuses `TraceBuffer<T>` from Lesson 003.

The formatter must be deterministic, non-mutating and non-throwing for valid elements if the decorator is to preserve ordinary stack behavior. Trace allocation failures can still occur after an underlying mutation succeeds.

Consequently, this educational decorator does not provide transactional or failure-atomic tracing.

The caller must also avoid mutating the underlying stack through another alias while tracing is active.

## **12.5 Manual abstract trace**

Consider the following sequence:

```plaintext
Push(100)
Push(200)
Peek()
Pop()
Pop()
TryPop()
```

| Sequence | Operation | Argument | Result | Before | After | Outcome |
| -------- | --------- | -------- | ------ | ------ | ----- | ------- |
| 0        | Push      | 100      | —      | 0      | 1     | Success |
| 1        | Push      | 200      | —      | 1      | 2     | Success |
| 2        | Peek      | —        | 200    | 2      | 2     | Success |
| 3        | Pop       | —        | 200    | 2      | 1     | Success |
| 4        | Pop       | —        | 100    | 1      | 0     | Success |
| 5        | TryPop    | —        | —      | 0      | 0     | Empty   |

Both `ArrayStack<int>` and `LinkedStack<int>` should produce this same abstract trace.

## **12.6 Programmatic trace laboratory**

```csharp
using System.Globalization;
using MiniDSA.Core.Collections;
using MiniDSA.Core.Contracts;
using MiniDSA.Core.Tracing;

static TracedStack<int> Execute(
    IStack<int> implementation)
{
    var stack = new TracedStack<int>(
        implementation,
        x => x.ToString(
            CultureInfo.InvariantCulture));

    stack.Push(100);
    stack.Push(200);
    stack.Peek();
    stack.Pop();
    stack.Pop();
    stack.TryPop(out _);

    return stack;
}

var arrayTrace = Execute(
    new ArrayStack<int>());

var linkedTrace = Execute(
    new LinkedStack<int>());

bool equivalent = arrayTrace.Trace
    .SequenceEqual(linkedTrace.Trace);

Console.WriteLine(equivalent);
```

Expected output:

```plaintext
True
```

This is proposed C# execution behavior, not an observed .NET execution result.

## **12.7 Trace continuity invariants**

For every pair of consecutive events:

\\[ CountAfter_i=CountBefore\_{i+1} \\]

For a successful push:

\\[ CountAfter=CountBefore+1 \\]

For a successful pop:

\\[ CountAfter=CountBefore-1 \\]

For peek or failed `TryPop`:

\\[ CountAfter=CountBefore \\]

These properties can be checked automatically.

However, count continuity alone cannot establish LIFO correctness. Returned values must also be verified against an independent abstract model.

# **Section 13 — Complexity contracts and mathematical derivations**

## **13.1 Complexity is part of engineering behavior**

An ADT's mathematical semantics usually do not determine its implementation complexity.

A stack can be implemented using an array, linked list, persistent linked structure or even an inefficient sequence representation.

All may satisfy LIFO semantics.

Their resource guarantees differ.

A useful complexity contract specifies:

| Dimension           | Meaning                                   |
| ------------------- | ----------------------------------------- |
| Worst-case time     | Maximum cost of an operation              |
| Best-case time      | Minimum cost                              |
| Expected time       | Expected cost under specified assumptions |
| Amortized time      | Cost averaged over an operation sequence  |
| Auxiliary space     | Additional working memory                 |
| Retained space      | Memory retained by the structure          |
| Allocation behavior | Whether operations allocate memory        |
| Validation cost     | Additional invariant-checking work        |

Amortized complexity is not the same as average-case complexity.

Amortized analysis does not require a probability distribution over inputs.

## **13.2 Dynamic array expansion**

Suppose an array stack begins with capacity four and doubles whenever full.

Its capacity sequence is:

\\[ 4,8,16,32,64,\ldots \\]

Each resize copies all currently occupied elements.

Capacity 4Initial allocation

Capacity 84 elements copied

Capacity 168 elements copied

Capacity 3216 elements copied

Geometric growth introduces occasional expensive copies while providing spare capacity for future insertions.

A push that does not resize costs:

\\[ \Theta(1) \\]

A push that triggers resizing at size \\(n\\) costs:

\\[ \Theta(n) \\]

Yet a sequence of pushes has constant amortized cost per operation.

## **13.3 Aggregate amortized analysis**

Let the initial capacity be \\(c_0>0\\).

After \\(k\\) expansions:

\\[ C=c_0 2^k \\]

The total number of copied elements is:

\\[ M=c_0+2c_0+4c_0+\cdots+c_0 2^{k-1} \\]

Using the geometric-series identity:

\\[ M=c_0(2^k-1) \\]

Therefore:

\\[ \boxed{M=C-c_0} \\]

For \\(n>c_0\\), the final capacity satisfies:

\\[ n\leq C<2n \\]

Hence:

\\[ M<2n-c_0 \\]

Including the \\(n\\) original insertion writes:

\\[ W=n+M<3n \\]

Thus, the total insertion work is linear:

\\[ T(n)=\Theta(n) \\]

And the amortized insertion cost is:

\\[ \boxed{\frac{T(n)}n=\Theta(1)} \\]

This derivation assumes successful geometric growth without reaching the runtime capacity limit.

## **13.4 Exact MiniDSA operation counts**

Our instrumented `ArrayStack<T>` counts:

- One write for every pushed element.
- One read and one write for every copied element.
- No count for initial zeroing, allocation or metadata updates.

For \\(n\\) pushes from an empty stack:

\\[ Reads=M \\]

\\[ Writes=n+M \\]

Therefore:

\\[ \boxed{C\_{\text{push sequence}}=n+2M} \\]

Substituting \\(M=C-c_0\\):

\\[ \boxed{C\_{\text{push sequence}}=n+2(C-c_0)} \\]

For \\(n\\) successful pops afterward:

\\[ Reads\_{\text{pop}}=n \\]

\\[ Writes\_{\text{pop}}=n \\]

The combined push-and-pop workload costs:

\\[ \boxed{C\_{\text{combined}}=3n+2(C-c_0)} \\]

## **13.5 Interactive dynamic array cost analyzer**

Number of pushes

# **100**

Initial capacity

141664

Final capacity

# **128**

Copied elements

# **124**

Selected reads + writes

# **348**

Average events per push

# **3.480**

Capacity utilization

78.1%

100 occupied · 28 unused slots

Theoretical doubling model. Excludes array initialization, allocation overhead, garbage collection and runtime capacity limits.

## **13.6 Potential method of amortized analysis**

The potential method associates a nonnegative potential with the data structure's state.

For an operation:

\\[ \hat c_i=c_i+\Phi_i-\Phi\_{i-1} \\]

Where:

- \\(c_i\\) is the actual modeled cost.
- \\(\hat c_i\\) is the amortized cost.
- \\(\Phi_i\\) is the potential after operation \\(i\\).

Summing over \\(n\\) operations:

\\[ \sum\_{i=1}^{n}\hat c_i = \sum\_{i=1}^{n}c_i +\Phi_n-\Phi_0 \\]

For an insertion-only doubling array, choose:

\\[ \Phi(n,C)=\max(0,2n-C) \\]

Use a simplified cost model of one unit for inserting an element and one unit for copying an element.

### **Insertion without resizing**

\\[ c_i=1 \\]

The potential increases by at most two.

Therefore:

\\[ \hat c_i\leq3 \\]

### **Insertion with resizing**

Before insertion:

\\[ n=C \\]

\\[ \Phi\_{\text{before}}=C \\]

After expansion and insertion:

\\[ n'=C+1,\quad C'=2C \\]

\\[ \Phi\_{\text{after}}=2 \\]

The actual cost is:

\\[ c_i=C+1 \\]

Hence:

\\[ \hat c_i=C+1+2-C=3 \\]

Therefore:

\\[ \boxed{\hat c_i\leq3} \\]

The potential method formally explains how cheap operations accumulate enough analytical credit to account for occasional expensive operations.

The unit-copy cost convention used here differs from the MiniDSA read-plus-write convention.

## **13.7 Queue removal: shifting versus circular storage**

A naive array queue removes its first element and shifts the remaining elements.

```csharp
T value = items[0];

items.RemoveAt(0);
```

If the queue contains \\(n\\) elements, the removal moves:

\\[ n-1 \\]

elements.

Draining the entire queue moves:

\\[ M(n)=(n-1)+(n-2)+\cdots+1+0 \\]

Therefore:

\\[ \boxed{M(n)=\frac{n(n-1)}2} \\]

For a circular queue, each removal advances the head index without shifting any remaining elements.

\\[ M\_{\text{circular}}(n)=0 \\]

Each successful dequeue still performs a read and a slot-clearing write.

## **13.8 Actual movement-count comparison**

The following movement counts were obtained by executing a Python list-draining experiment during this lesson.

| Initial queue size | Shifting queue element movements | Circular queue theoretical shifts |
| ------------------ | -------------------------------- | --------------------------------- |
| 10                 | 45                               | 0                                 |
| 100                | 4,950                            | 0                                 |
| 1,000              | 499,500                          | 0                                 |
| 10,000             | 49,995,000                       | 0                                 |

The shifting counts were accumulated by adding the number of remaining elements before each front removal. They are logical movement counts, not hardware measurements.

Shifting queueCircular queue

015M30M45M60M102,5105,0107,51010000

This is a dramatic example of identical ADT semantics with different representation costs.

## **13.9 Linear set membership complexity**

For a set containing \\(n\\) elements, an unsuccessful linear search performs exactly:

\\[ C\_{\text{miss}}(n)=n \\]

equality comparisons.

For a successful search at zero-based index \\(i\\):

\\[ C\_{\text{hit}}(i)=i+1 \\]

Assuming the target is equally likely to occupy any position:

\\[ E[C\_{\text{hit}}] = \frac{1}{n}\sum\_{i=1}^{n}i \\]

\\[ \boxed{E[C\_{\text{hit}}]=\frac{n+1}{2}} \\]

For a lookup hit probability \\(h\\):

\\[ E[C] = h\frac{n+1}{2}+(1-h)n \\]

This assumes equal-cost equality comparisons. Comparing variable-length strings, for example, may introduce another input-size dimension.

## **13.10 Building a linear set of distinct elements**

Insert \\(n\\) distinct elements into an initially empty linear set.

Before inserting element \\(i\\), the implementation checks all \\(i\\) existing elements.

\\[ C(n)=\sum\_{i=0}^{n-1}i \\]

Therefore:

\\[ \boxed{C(n)=\frac{n(n-1)}2} \\]

Even though the backing list supports amortized constant-time append, the uniqueness check makes building the set quadratic.

This motivates hash tables and balanced search trees.

## **13.11 Complexity decision matrix**

| Structure            | Lookup              | Insert                    | Remove          | Space            |
| -------------------- | ------------------- | ------------------------- | --------------- | ---------------- |
| Array stack          | Top Θ(1)            | Amortized Θ(1)            | Θ(1)            | O(capacity)      |
| Linked stack         | Top Θ(1)            | Θ(1)                      | Θ(1)            | Θ(n)             |
| Circular queue       | Front Θ(1)          | Amortized Θ(1)            | Θ(1)            | O(capacity)      |
| Shifting queue       | Front Θ(1)          | Amortized Θ(1)            | Θ(n)            | O(capacity)      |
| Dynamic array list   | Index Θ(1)          | Θ(n) worst case           | Θ(n) worst case | O(capacity)      |
| Linear set           | Θ(n) worst case     | Θ(n) worst case           | Θ(n) worst case | O(capacity)      |
| Linear map           | Θ(n) worst case     | Θ(n) worst case           | Θ(n) worst case | O(capacity)      |
| Hash set/map         | Expected O(1)\*     | Expected amortized O(1)\* | Expected O(1)\* | Typically O(n)\* |
| Balanced search tree | Θ(log n) worst case | Θ(log n)                  | Θ(log n)        | Θ(n)             |

\*Hash-table guarantees depend on hash quality, collision handling, load factor and key-operation costs.

The MiniDSA array-backed structures do not automatically shrink. Their retained capacity can therefore depend on historical maximum occupancy rather than current element count.

## **13.12 Representation validation costs**

| Validator                      | Time complexity on valid state |
| ------------------------------ | ------------------------------ |
| Array stack bounds             | Θ(1)                           |
| Circular queue bounds          | Θ(1)                           |
| Linked stack traversal         | Θ(n)                           |
| Array sequence bounds          | Θ(1)                           |
| Linear set pairwise uniqueness | Θ(n²)                          |
| Linear map key uniqueness      | Θ(n²)                          |

Calling a quadratic invariant validator after every insertion into a growing set produces:

\\[ \sum\_{i=1}^{n}\frac{i(i-1)}2 \\]

Using summation identities:

\\[ \boxed{\frac{n(n-1)(n+1)}6} \\]

Thus:

\\[ T\_{\text{validation sequence}}(n)=\Theta(n^3) \\]

This is why diagnostic validation must be separated from ordinary production complexity contracts.

# **Section 14 — Enterprise banking scenarios and practical laboratories**

## **14.1 Banking system ADT architecture**

Different financial workflows require different abstract collection semantics.

**Banking transaction processing**

Queue

Pending transaction processing

Set

Processed transaction identifiers

Map

Account-to-balance association

List

Ordered transaction history

Stack

Local reversible command history

These are conceptual in-memory building blocks. Production financial systems additionally require durable storage, concurrency control, atomicity, authorization, reconciliation and recovery.

## **14.2 Laboratory A — Pending transaction queue**

```csharp
public readonly record struct PendingTransfer(
    long TransactionId,
    string AccountId,
    long AmountMinor);
```

Use the queue:

```csharp
IQueue<PendingTransfer> pending =
    new CircularQueue<PendingTransfer>();

pending.Enqueue(new(
    1001, "ACC-A", 500));

pending.Enqueue(new(
    1002, "ACC-B", 700));

pending.Enqueue(new(
    1003, "ACC-A", 300));

while (pending.TryDequeue(out var tx))
{
    Console.WriteLine(tx.TransactionId);
}
```

Expected output:

```plaintext
1001
1002
1003
```

The queue preserves insertion order.

It does not independently guarantee global transaction ordering, durable delivery or exactly-once processing.

## **14.3 Laboratory B — Duplicate transaction detection**

```csharp
ISetAdt<long> processed =
    new LinearSet<long>();

long[] incoming =
[
    1001,
    1002,
    1001,
    1003,
    1002
];

foreach (long id in incoming)
{
    if (processed.Add(id))
    {
        Console.WriteLine(
            $"New transaction: {id}");
    }
    else
    {
        Console.WriteLine(
            $"Duplicate: {id}");
    }
}
```

Expected output:

```plaintext
New transaction: 1001
New transaction: 1002
Duplicate: 1001
New transaction: 1003
Duplicate: 1002
```

The set's idempotent insertion law is directly useful for duplicate detection.

However, a process-local set is not a durable idempotency mechanism. A production payment system generally needs persistent idempotency records coordinated with the financial state transition.

## **14.4 Laboratory C — Account balance map**

```csharp
IMap<string, long> balances =
    new LinearMap<string, long>(
        StringComparer.Ordinal);

balances.Put("ACC-A", 100_000);
balances.Put("ACC-B", 50_000);

long previous = balances.Get("ACC-A");

balances.Put(
    "ACC-A",
    checked(previous + 5_000));
```

The resulting abstract map is:

\\[ M= \\{ A\mapsto105000, B\mapsto50000 \\} \\]

The map guarantees unique account keys.

It does not guarantee that balances are consistent with a financial ledger.

## **14.5 Laboratory D — Integrated transaction processing**

We now combine queue, set, map and list contracts.

The educational transaction processor handles single-currency positive transfers between distinct accounts.

```csharp
public readonly record struct Transfer(
    long Id,
    string From,
    string To,
    long AmountMinor);
```

```csharp
public sealed class MiniBankProcessor
{
    private readonly IQueue<Transfer> _pending =
        new CircularQueue<Transfer>();

    private readonly ISetAdt<long> _processed =
        new LinearSet<long>();

    private readonly IMap<string, long> _balances =
        new LinearMap<string, long>(
            StringComparer.Ordinal);

    private readonly ISequence<Transfer> _history =
        new ArraySequence<Transfer>();

    public void OpenAccount(
        string account,
        long initialBalance)
    {
        ArgumentException.ThrowIfNullOrEmpty(account);

        ArgumentOutOfRangeException
            .ThrowIfNegative(initialBalance);

        if (_balances.ContainsKey(account))
            throw new InvalidOperationException(
                "Account already exists.");

        _balances.Put(account, initialBalance);
    }

    public void Submit(Transfer transfer)
    {
        _pending.Enqueue(transfer);
    }

    public string ProcessNext()
    {
        if (!_pending.TryDequeue(out var tx))
            return "Empty";

        if (_processed.Contains(tx.Id))
            return "Duplicate";

        if (tx.AmountMinor <= 0 ||
            tx.From == tx.To ||
            string.IsNullOrEmpty(tx.From) ||
            string.IsNullOrEmpty(tx.To))
        {
            return "Invalid";
        }

        if (!_balances.TryGetValue(
                tx.From, out long source) ||
            !_balances.TryGetValue(
                tx.To, out long destination))
        {
            return "UnknownAccount";
        }

        if (source < tx.AmountMinor)
            return "InsufficientFunds";

        long nextSource = checked(
            source - tx.AmountMinor);

        long nextDestination = checked(
            destination + tx.AmountMinor);

        _balances.Put(tx.From, nextSource);
        _balances.Put(tx.To, nextDestination);

        _processed.Add(tx.Id);
        _history.Add(tx);

        return "Accepted";
    }

    public long GetBalance(string account)
    {
        return _balances.Get(account);
    }

    public int ProcessedCount =>
        _processed.Count;
}
```

### **Critical limitations**

This is an educational composition of ADTs, not a production banking transaction engine.

The updates to balances, processed identifiers and history are not atomic as a group. An allocation failure or exception between mutations can leave inconsistent state. A dequeued transaction may also be lost if processing fails unexpectedly.

Furthermore, the duplicate policy checks identifiers only; it does not detect conflicting payloads associated with an existing identifier.

These limitations must be addressed through durable transaction processing and explicit idempotency contracts in a real system.

## **14.6 Banking conservation invariant**

For a successful transfer of amount \\(x\\):

\\[ A'=A-x \\]

\\[ B'=B+x \\]

Therefore:

\\[ A'+B'=(A-x)+(B+x) \\]

\\[ \boxed{A'+B'=A+B} \\]

For a closed system without fees, deposits or withdrawals:

\\[ \sum\_{i=1}^{m}Balance_i = \text{constant} \\]

This is a domain-level invariant spanning multiple ADTs.

It differs from a representation invariant, which governs the validity of one concrete data structure.

## **14.7 Interactive banking ADT simulator**

### **MiniBank — integrated ADT execution**

All amounts are illustrative integer minor units.

Account A

# **1,000**

Account B

# **500**

Account C

# **200**

Total balance

## **1,700**

**Pending queue and execution history**

| 1001 | A → B | 200 | Next    |
| ---- | ----- | --- | ------- |
| 1002 | B → C | 100 | Pending |
| 1001 | A → B | 200 | Pending |
| 1003 | C → A | 500 | Pending |
| 1004 | A → C | 300 | Pending |

Processed identifier set

**{}**

Accepted history length: 0

ResetBackProcess next

Run entire batchInteractive abstract-state simulation, not an executed C# banking service.

### **Manual execution result**

| Step | Transfer       | Outcome            | A     | B   | C   |
| ---- | -------------- | ------------------ | ----- | --- | --- |
| 0    | Initial state  | —                  | 1,000 | 500 | 200 |
| 1    | A → B: 200     | Accepted           | 800   | 700 | 200 |
| 2    | B → C: 100     | Accepted           | 800   | 600 | 300 |
| 3    | Duplicate 1001 | Rejected           | 800   | 600 | 300 |
| 4    | C → A: 500     | Insufficient funds | 800   | 600 | 300 |
| 5    | A → C: 300     | Accepted           | 500   | 600 | 600 |

Final total:

\\[ 500+600+600=1700 \\]

The original total was also 1,700.

The accepted identifier set is:

\\[ \\{1001,1002,1004\\} \\]

## **14.8 Laboratory E — Local reversible commands**

A stack is appropriate for local undo history because the most recent operation is reversed first.

```csharp
public readonly record struct BalanceChange(
    string Account,
    long PreviousBalance,
    long NewBalance);
```

```csharp
IStack<BalanceChange> undo =
    new ArrayStack<BalanceChange>();

undo.Push(new(
    "ACC-A", 1000, 1200));

undo.Push(new(
    "ACC-A", 1200, 1500));

BalanceChange last = undo.Pop();
```

The last change restores the local model from 1,500 to 1,200.

In real financial systems, committed ledger history should generally not be erased using an undo stack. Corrections are commonly represented through authorized compensating or reversal entries.

## **14.9 Laboratory F — Database and distributed-system connections**

| ADT            | Database or distributed-system application                |
| -------------- | --------------------------------------------------------- |
| Stack          | Expression evaluation, traversal, local undo history      |
| Queue          | Work scheduling, message buffering                        |
| List           | Ordered result collections, log-like sequences            |
| Set            | Distinct keys, membership filters                         |
| Map            | Buffer descriptors, transaction tables, key-value indexes |
| Priority queue | Query scheduling, timer management                        |
| Ordered map    | Range indexing, storage-engine key lookup                 |

An SQL table is not automatically a List ADT because SQL result order is not guaranteed without an appropriate `ORDER BY`.

A distributed queue is also not simply an in-memory FIFO queue. It must specify delivery, ordering scope, acknowledgement, redelivery, durability and failure semantics.

# **Section 15 — Software testing, differential verification and reproducible experiments**

## **15.1 Verification architecture**

An ADT implementation should be verified at multiple levels.

01

Contract tests

Verify documented behavior and exceptional cases.

02

Representation tests

Verify concrete state remains valid.

03

Algebraic property tests

Verify laws such as push-pop identity and set idempotence.

04

Differential tests

Compare against an independent reference implementation.

05

Trace verification

Verify deterministic histories and state continuity.

06

Complexity experiments

Compare instrumented counts against mathematical derivations.

07

Regression tests

Protect existing MiniDSA behavior from unintended changes.

These are software verification activities, not learner knowledge assessments.

## **15.2 Stack contract tests**

The same contract tests should run against every implementation of `IStack<T>`.

`tests/MiniDSA.Tests/StackContractTests.cs`

```csharp
using MiniDSA.Core.Collections;
using MiniDSA.Core.Contracts;
using Xunit;

namespace MiniDSA.Tests;

public class StackContractTests
{
    private static IStack<int> Create(
        string implementation)
    {
        return implementation switch
        {
            "array" => new ArrayStack<int>(),
            "linked" => new LinkedStack<int>(),
            _ => throw new ArgumentException()
        };
    }

    [Theory]
    [InlineData("array")]
    [InlineData("linked")]
    public void NewStack_IsEmpty(string kind)
    {
        var stack = Create(kind);

        Assert.Equal(0, stack.Count);
        Assert.True(stack.IsEmpty);
    }

    [Theory]
    [InlineData("array")]
    [InlineData("linked")]
    public void PushPop_PreservesLifo(string kind)
    {
        var stack = Create(kind);

        stack.Push(10);
        stack.Push(20);
        stack.Push(30);

        Assert.Equal(30, stack.Pop());
        Assert.Equal(20, stack.Pop());
        Assert.Equal(10, stack.Pop());

        Assert.Equal(0, stack.Count);
    }

    [Theory]
    [InlineData("array")]
    [InlineData("linked")]
    public void Peek_DoesNotMutate(string kind)
    {
        var stack = Create(kind);

        stack.Push(100);

        Assert.Equal(100, stack.Peek());
        Assert.Equal(100, stack.Peek());
        Assert.Equal(1, stack.Count);
    }

    [Theory]
    [InlineData("array")]
    [InlineData("linked")]
    public void EmptyPop_Throws(string kind)
    {
        var stack = Create(kind);

        Assert.Throws<InvalidOperationException>(
            () => stack.Pop());

        Assert.Equal(0, stack.Count);
    }

    [Theory]
    [InlineData("array")]
    [InlineData("linked")]
    public void TryPop_EmptyReturnsFalse(
        string kind)
    {
        var stack = Create(kind);

        Assert.False(stack.TryPop(out int value));

        Assert.Equal(default(int), value);
        Assert.Equal(0, stack.Count);
    }

    [Theory]
    [InlineData("array")]
    [InlineData("linked")]
    public void Duplicates_AreAllowed(string kind)
    {
        var stack = Create(kind);

        stack.Push(10);
        stack.Push(10);

        Assert.Equal(2, stack.Count);
        Assert.Equal(10, stack.Pop());
        Assert.Equal(10, stack.Pop());
    }
}
```

The shared test suite establishes that the two implementations are being evaluated against the same behavioral contract.

## **15.3 Algebraic property testing**

Recall the stack law:

\\[ pop(push(s,x))=(s,x) \\]

We can test this property across many generated values.

```csharp
[Theory]
[InlineData("array")]
[InlineData("linked")]
public void PushThenPop_IsIdentity(string kind)
{
    var stack = Create(kind);

    stack.Push(10);
    stack.Push(20);

    for (int value = -100; value <= 100; value++)
    {
        int before = stack.Count;

        stack.Push(value);

        Assert.Equal(value, stack.Pop());
        Assert.Equal(before, stack.Count);
        Assert.Equal(20, stack.Peek());
    }

    Assert.Equal(20, stack.Pop());
    Assert.Equal(10, stack.Pop());
    Assert.True(stack.IsEmpty);
}
```

Unlike a single example test, this checks a general behavioral law over a range of concrete inputs.

It still does not constitute a formal proof over every possible state.

## **15.4 Queue contract and wraparound tests**

`QueueContractTests.cs`

```csharp
using MiniDSA.Core.Collections;
using Xunit;

namespace MiniDSA.Tests;

public class QueueContractTests
{
    [Fact]
    public void Queue_PreservesFifo()
    {
        var queue = new CircularQueue<int>();

        queue.Enqueue(10);
        queue.Enqueue(20);
        queue.Enqueue(30);

        Assert.Equal(10, queue.Dequeue());
        Assert.Equal(20, queue.Dequeue());
        Assert.Equal(30, queue.Dequeue());

        Assert.Equal(0, queue.Count);
    }

    [Fact]
    public void Wraparound_PreservesOrder()
    {
        var queue = new CircularQueue<int>(4);

        queue.Enqueue(1);
        queue.Enqueue(2);
        queue.Enqueue(3);
        queue.Enqueue(4);

        Assert.Equal(1, queue.Dequeue());
        Assert.Equal(2, queue.Dequeue());

        queue.Enqueue(5);
        queue.Enqueue(6);

        queue.ValidateRepresentation();

        Assert.Equal(3, queue.Dequeue());
        Assert.Equal(4, queue.Dequeue());
        Assert.Equal(5, queue.Dequeue());
        Assert.Equal(6, queue.Dequeue());
    }

    [Fact]
    public void ResizeAfterWraparound_PreservesOrder()
    {
        var queue = new CircularQueue<int>(4);

        for (int i = 1; i <= 4; i++)
            queue.Enqueue(i);

        queue.Dequeue();
        queue.Dequeue();

        queue.Enqueue(5);
        queue.Enqueue(6);

        // Full, wrapped queue.
        // The next insertion triggers growth.
        queue.Enqueue(7);

        queue.ValidateRepresentation();

        for (int expected = 3;
             expected <= 7;
             expected++)
        {
            Assert.Equal(
                expected,
                queue.Dequeue());
        }

        Assert.Equal(0, queue.Count);
    }

    [Fact]
    public void EmptyQueue_DoesNotMutate()
    {
        var queue = new CircularQueue<int>();

        Assert.False(queue.TryDequeue(out _));

        Assert.Throws<InvalidOperationException>(
            () => queue.Dequeue());

        Assert.Equal(0, queue.Count);
    }
}
```

The resize-after-wraparound test is particularly important.

An incorrect implementation that copies the physical array directly rather than its logical circular sequence would fail this test.

## **15.5 List boundary tests**

```csharp
using MiniDSA.Core.Collections;
using Xunit;

public class SequenceContractTests
{
    [Fact]
    public void InsertAndRemove_PreserveOrder()
    {
        var list = new ArraySequence<int>();

        list.Add(10);
        list.Add(30);

        list.Insert(1, 20);

        Assert.Equal(3, list.Count);
        Assert.Equal(10, list.Get(0));
        Assert.Equal(20, list.Get(1));
        Assert.Equal(30, list.Get(2));

        Assert.Equal(20, list.RemoveAt(1));

        Assert.Equal(30, list.Get(1));
        Assert.Equal(2, list.Count);
    }

    [Fact]
    public void InsertAtCount_IsValid()
    {
        var list = new ArraySequence<int>();

        list.Insert(0, 10);
        list.Insert(list.Count, 20);

        Assert.Equal(20, list.Get(1));
    }

    [Fact]
    public void GetAtCount_IsInvalid()
    {
        var list = new ArraySequence<int>();

        list.Add(10);

        Assert.Throws<ArgumentOutOfRangeException>(
            () => list.Get(list.Count));

        Assert.Equal(1, list.Count);
    }

    [Fact]
    public void NegativeIndex_IsRejected()
    {
        var list = new ArraySequence<int>();

        Assert.Throws<ArgumentOutOfRangeException>(
            () => list.Insert(-1, 100));

        Assert.Equal(0, list.Count);
    }
}
```

## **15.6 Set and map algebraic tests**

```csharp
using MiniDSA.Core.Collections;
using Xunit;

public class SetMapContractTests
{
    [Fact]
    public void SetInsertion_IsIdempotent()
    {
        var set = new LinearSet<int>();

        Assert.True(set.Add(100));
        Assert.False(set.Add(100));

        Assert.Equal(1, set.Count);

        set.ValidateRepresentation();
    }

    [Fact]
    public void SetRemoval_IsIdempotent()
    {
        var set = new LinearSet<int>();

        set.Add(100);

        Assert.True(set.Remove(100));
        Assert.False(set.Remove(100));

        Assert.Equal(0, set.Count);
    }

    [Fact]
    public void MapPut_ReplacesExistingValue()
    {
        var map = new LinearMap<string, int>();

        Assert.True(map.Put("A", 100));
        Assert.False(map.Put("A", 200));

        Assert.Equal(200, map.Get("A"));
        Assert.Equal(1, map.Count);

        map.ValidateRepresentation();
    }

    [Fact]
    public void Map_CustomEquality_IsRespected()
    {
        var map = new LinearMap<string, int>(
            StringComparer.OrdinalIgnoreCase);

        map.Put("ACCOUNT-A", 100);
        map.Put("account-a", 200);

        Assert.Equal(1, map.Count);
        Assert.Equal(200, map.Get("Account-A"));
    }

    [Fact]
    public void Map_MissingKey_IsDistinctFromZero()
    {
        var map = new LinearMap<string, int>();

        map.Put("A", 0);

        Assert.True(
            map.TryGetValue("A", out int a));

        Assert.False(
            map.TryGetValue("B", out int b));

        Assert.Equal(0, a);
        Assert.Equal(0, b);
    }
}
```

The last test demonstrates why returning `default(TValue)` alone is insufficient to represent a missing key.

The value zero may be a legitimate stored value.

## **15.7 Differential testing architecture**

Differential testing compares the system under test against an independent reference model.

\#chatgpt-mermaid-\_r_3h8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3h8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3h8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3h8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3h8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3h8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3h8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3h8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3h8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3h8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3h8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3h8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3h8\_ p{margin:0;}#chatgpt-mermaid-\_r_3h8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3h8\_ .label text,#chatgpt-mermaid-\_r_3h8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ .node rect,#chatgpt-mermaid-\_r_3h8\_ .node circle,#chatgpt-mermaid-\_r_3h8\_ .node ellipse,#chatgpt-mermaid-\_r_3h8\_ .node polygon,#chatgpt-mermaid-\_r_3h8\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ .rough-node .label text,#chatgpt-mermaid-\_r_3h8\_ .node .label text,#chatgpt-mermaid-\_r_3h8\_ .image-shape .label,#chatgpt-mermaid-\_r_3h8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3h8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ .rough-node .label,#chatgpt-mermaid-\_r_3h8\_ .node .label,#chatgpt-mermaid-\_r_3h8\_ .image-shape .label,#chatgpt-mermaid-\_r_3h8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3h8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3h8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3h8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3h8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3h8\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3h8\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3h8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3h8\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3h8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3h8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3h8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3h8\_ .icon-shape,#chatgpt-mermaid-\_r_3h8\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3h8\_ .icon-shape p,#chatgpt-mermaid-\_r_3h8\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3h8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3h8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3h8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3h8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3h8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3h8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3h8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3h8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3h8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3h8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3h8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3h8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ .node rect,#chatgpt-mermaid-\_r_3h8\_ .node circle,#chatgpt-mermaid-\_r_3h8\_ .node ellipse,#chatgpt-mermaid-\_r_3h8\_ .node polygon,#chatgpt-mermaid-\_r_3h8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3h8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3h8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3h8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3h8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3h8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Deterministic operationgeneratorOperation sequenceMiniDSA implementationReference implementationObserved result and stateExpected result and stateEquivalent?ContinueRecord failing seed andoperationYesNo

For our current ADTs:

| MiniDSA implementation   | Reference                      |
| ------------------------ | ------------------------------ |
| `ArrayStack<T>`          | .NET `Stack<T>`                |
| `LinkedStack<T>`         | .NET `Stack<T>`                |
| `CircularQueue<T>`       | .NET `Queue<T>`                |
| `ArraySequence<T>`       | .NET `List<T>`                 |
| `LinearSet<T>`           | .NET `HashSet<T>`              |
| `LinearMap<TKey,TValue>` | .NET `Dictionary<TKey,TValue>` |

For `ArraySequence<T>`, the reference is not fully independent at the storage level because both implementations use `List<T>`. Such tests primarily verify the adapter contract.

## **15.8 Deterministic stack differential test**

Reuse the Lesson 002 deterministic pseudorandom generator.

```csharp
using MiniDSA.Core.Collections;
using MiniDSA.Core.Contracts;
using MiniDSA.Core.Generation;
using Xunit;

public class StackDifferentialTests
{
    [Theory]
    [InlineData(42)]
    [InlineData(123)]
    [InlineData(999)]
    public void RandomOperations_MatchReference(
        int seed)
    {
        var rng =
            new DeterministicRandom((uint)seed);

        IStack<int> array =
            new ArrayStack<int>();

        IStack<int> linked =
            new LinkedStack<int>();

        var reference = new Stack<int>();

        for (int step = 0;
             step < 10_000;
             step++)
        {
            int operation = rng.NextInt(3);

            if (operation == 0)
            {
                int value = rng.NextInt(1_000);

                reference.Push(value);
                array.Push(value);
                linked.Push(value);
            }
            else if (operation == 1)
            {
                bool expected =
                    reference.TryPop(out int e);

                bool a = array.TryPop(out int x);
                bool b = linked.TryPop(out int y);

                Assert.Equal(expected, a);
                Assert.Equal(expected, b);

                if (expected)
                {
                    Assert.Equal(e, x);
                    Assert.Equal(e, y);
                }
            }
            else if (reference.Count > 0)
            {
                Assert.Equal(
                    reference.Peek(),
                    array.Peek());

                Assert.Equal(
                    reference.Peek(),
                    linked.Peek());
            }

            Assert.Equal(
                reference.Count,
                array.Count);

            Assert.Equal(
                reference.Count,
                linked.Count);

            ((IRepresentationCheck)array)
                .ValidateRepresentation();

            ((IRepresentationCheck)linked)
                .ValidateRepresentation();
        }

        while (reference.TryPop(out int expected))
        {
            Assert.Equal(expected, array.Pop());
            Assert.Equal(expected, linked.Pop());
        }

        Assert.Equal(0, array.Count);
        Assert.Equal(0, linked.Count);
    }
}
```

The seed makes the workload reproducible.

If a failure occurs, the seed and failing operation index should be recorded to reproduce the exact history.

## **15.9 Queue differential test**

```csharp
[Fact]
public void RandomQueueOperations_MatchReference()
{
    var rng = new DeterministicRandom(42);

    var actual = new CircularQueue<int>(4);
    var reference = new Queue<int>();

    for (int step = 0; step < 10_000; step++)
    {
        if (rng.NextInt(2) == 0)
        {
            int value = rng.NextInt(1_000);

            actual.Enqueue(value);
            reference.Enqueue(value);
        }
        else
        {
            bool expectedSuccess =
                reference.TryDequeue(out int expected);

            bool actualSuccess =
                actual.TryDequeue(out int observed);

            Assert.Equal(
                expectedSuccess,
                actualSuccess);

            if (expectedSuccess)
                Assert.Equal(expected, observed);
        }

        Assert.Equal(
            reference.Count,
            actual.Count);

        actual.ValidateRepresentation();
    }

    while (reference.TryDequeue(out int expected))
    {
        Assert.Equal(expected, actual.Dequeue());
    }

    Assert.Equal(0, actual.Count);
}
```

## **15.10 Deterministic trace equivalence test**

```csharp
using System.Globalization;
using MiniDSA.Core.Collections;
using MiniDSA.Core.Contracts;
using MiniDSA.Core.Tracing;
using Xunit;

public class AdtTraceTests
{
    private static TracedStack<int> Run(
        IStack<int> inner)
    {
        var stack = new TracedStack<int>(
            inner,
            x => x.ToString(
                CultureInfo.InvariantCulture));

        stack.Push(100);
        stack.Push(200);
        stack.Peek();
        stack.Pop();
        stack.Pop();
        stack.TryPop(out _);

        return stack;
    }

    [Fact]
    public void EquivalentStacks_ProduceSameTrace()
    {
        var array = Run(
            new ArrayStack<int>());

        var linked = Run(
            new LinkedStack<int>());

        Assert.Equal(
            array.Trace.ToArray(),
            linked.Trace.ToArray());
    }

    [Fact]
    public void TraceSnapshots_RemainUnchanged()
    {
        var stack = Run(
            new ArrayStack<int>());

        var snapshot = stack.Trace;

        stack.Push(999);

        Assert.Equal(6, snapshot.Length);
        Assert.Equal(7, stack.Trace.Length);
    }

    [Fact]
    public void Trace_CountsAreContinuous()
    {
        var trace = Run(
            new ArrayStack<int>()).Trace;

        for (int i = 1; i < trace.Length; i++)
        {
            Assert.Equal(
                trace[i - 1].CountAfter,
                trace[i].CountBefore);
        }
    }
}
```

## **15.11 Instrumented complexity test**

We now test the exact formula derived in Section 13.

\\[ C(n)=n+2(Capacity-c_0) \\]

```csharp
using MiniDSA.Core.Collections;
using MiniDSA.Core.Instrumentation;
using Xunit;

public class AdtComplexityTests
{
    [Theory]
    [InlineData(10, 12)]
    [InlineData(100, 124)]
    [InlineData(1000, 1020)]
    [InlineData(10000, 16380)]
    public void StackGrowth_MatchesCopyModel(
        int n,
        int expectedCopies)
    {
        var counter = new OperationCounter();

        var stack = new ArrayStack<int>(
            capacity: 4,
            counter: counter);

        for (int i = 0; i < n; i++)
        {
            stack.Push(i);
        }

        var counts = counter.Snapshot();

        Assert.Equal(
            (long)expectedCopies,
            counts.Reads);

        Assert.Equal(
            (long)n + expectedCopies,
            counts.Writes);

        Assert.Equal(
            n + 2L * expectedCopies,
            counts.PrimitiveTotal);

        Assert.Equal(n, stack.Count);

        stack.ValidateRepresentation();
    }
}
```

This protects the mathematical cost model from unintended implementation changes.

For example, switching the growth policy from doubling to 1.5-times growth would require updating the corresponding complexity contract and expected copy counts.

## **15.12 Actual executed reference experiments**

I executed independent Python implementations of an array-backed stack and a resizable circular queue during this lesson.

The reference experiment used a fixed random seed of 42 and compared the custom implementations against Python's list and `collections.deque`.

The array stack and circular queue were subjected to 10,000 generated operation steps each, with their abstract contents compared against the reference collections after every step.

Array stack differential steps

# **10,000**

&#x20;All comparisons passed

Circular queue differential steps

# **10,000**

&#x20;All comparisons passed

Actual reference-execution results:

| Metric                           | Array stack | Circular queue |
| -------------------------------- | ----------- | -------------- |
| Generated operation steps        | 10,000      | 10,000         |
| Final element count              | 38          | 16             |
| Observed differential mismatches | 0           | 0              |
| Reference execution              | Passed      | Passed         |

The Python random generator is not the same as MiniDSA's Xorshift32 generator. Therefore, the seed does not imply that the proposed C# tests will generate an identical operation sequence.

## **15.13 Actual dynamic array growth experiment**

The executed Python array-stack reference implementation began with capacity four and doubled its capacity when full.

| Pushes | Observed copied elements | Final capacity | Theoretical copies |
| ------ | ------------------------ | -------------- | ------------------ |
| 10     | 12                       | 16             | 12                 |
| 100    | 124                      | 128            | 124                |
| 1,000  | 1,020                    | 1,024          | 1,020              |
| 10,000 | 16,380                   | 16,384         | 16,380             |

All four observed copy counts match:

\\[ M=C-4 \\]

Using these observed copy counts, the proposed C# instrumentation totals can be derived.

| Pushes | Modeled reads | Modeled writes | Total selected events |
| ------ | ------------- | -------------- | --------------------- |
| 10     | 12            | 22             | 34                    |
| 100    | 124           | 224            | 348                   |
| 1,000  | 1,020         | 2,020          | 3,040                 |
| 10,000 | 16,380        | 26,380         | 42,760                |

The copy counts were observed in the executed Python reference experiment. The read/write totals were calculated using the proposed C# counting convention.

Modeled reads

Modeled writes

07K14K21K28K101001,00010,000

## **15.14 Reproducible C# experiment runner**

`labs/MiniDSA.Labs/AdtComplexityExperiments.cs`

```csharp
using MiniDSA.Core.Collections;
using MiniDSA.Core.Instrumentation;

public static class AdtComplexityExperiments
{
    public static void Run()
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
            "N,Capacity,Copies,Reads,Writes,Total");

        foreach (int n in sizes)
        {
            var counter = new OperationCounter();

            var stack = new ArrayStack<int>(
                4, counter);

            for (int i = 0; i < n; i++)
                stack.Push(i);

            long capacity = 4;

            while (capacity < n)
                capacity *= 2;

            long expectedCopies = capacity - 4;

            var counts = counter.Snapshot();

            if (counts.Reads != expectedCopies ||
                counts.Writes != n + expectedCopies)
            {
                throw new InvalidOperationException(
                    "Complexity contract mismatch.");
            }

            Console.WriteLine(
                $"{n}," +
                $"{capacity}," +
                $"{expectedCopies}," +
                $"{counts.Reads}," +
                $"{counts.Writes}," +
                $"{counts.PrimitiveTotal}");
        }
    }
}
```

This runner should be integrated into the existing MiniDSA laboratory project.

The capacity field is independently derived from the doubling policy rather than read directly from the private backing array.

## **15.15 BenchmarkDotNet laboratory**

Operation counts establish algorithmic work under a defined model.

They do not establish actual execution latency.

We can compare a shifting queue against the circular queue using BenchmarkDotNet.

```csharp
using BenchmarkDotNet.Attributes;
using MiniDSA.Core.Collections;

[MemoryDiagnoser]
public class QueueBenchmarks
{
    [Params(100, 1_000, 10_000)]
    public int N { get; set; }

    [Benchmark(Baseline = true)]
    public long ShiftingQueue()
    {
        var items = new List<int>(N);

        for (int i = 0; i < N; i++)
            items.Add(i);

        long total = 0;

        while (items.Count > 0)
        {
            total += items[0];
            items.RemoveAt(0);
        }

        return total;
    }

    [Benchmark]
    public long CircularQueue()
    {
        var queue =
            new CircularQueue<int>(N);

        for (int i = 0; i < N; i++)
            queue.Enqueue(i);

        long total = 0;

        while (queue.TryDequeue(out int value))
            total += value;

        return total;
    }
}
```

Both benchmarks include collection construction, filling and draining.

Preallocating capacity avoids geometric resizing during the measured workload.

The common expected result is:

\\[ \sum\_{i=0}^{n-1}i=\frac{n(n-1)}2 \\]

Expected benchmark fields:

| Metric             | Purpose                                          |
| ------------------ | ------------------------------------------------ |
| Mean               | Average measured workload duration               |
| Error              | Uncertainty estimate reported by BenchmarkDotNet |
| Standard deviation | Measurement variation                            |
| Ratio              | Relative performance                             |
| Allocated          | Managed memory allocation                        |
| GC statistics      | Garbage-collection behavior                      |

No benchmark timing values are reported because these C# benchmarks have not been executed.

## **15.16 Verification status and limitations**

### **Lesson 004 engineering evidence**

Mathematical ADT specifications

Completed

Representation invariant reasoning

Completed

Six C# reference implementations

Provided inline

Generic interfaces and contracts

Provided inline

Immutable stack tracing decorator

Provided inline

Python stack differential experiment

Executed

Python circular queue differential experiment

Executed

Dynamic array copy experiment

Executed

Shifting queue movement experiment

Executed

C# compilation

Not executed

xUnit contract and differential tests

Not executed

Complete MiniDSA regression suite

Not executed

BenchmarkDotNet measurements

Not measured

I checked the execution environment, and the .NET CLI remains unavailable.

Consequently:

- The C# implementations and xUnit tests are proposed source-level extensions.
- The Python reference experiments were actually executed.
- The previous complete MiniDSA repository was not modified.
- C# API compatibility, compilation and full regression testing remain unverified.
- No empirical C# performance measurements have been invented.

This preserves our distinction between mathematical evidence, executed reference results and proposed implementation behavior.

# **Section 16 — Engineering summary, references and next lesson**

## **16.1 Master concept summary**

| Concept                  | Essential understanding                             |
| ------------------------ | --------------------------------------------------- |
| Abstract data type       | Mathematical specification of values and operations |
| Concrete representation  | Actual memory and storage organization              |
| Abstraction function     | Maps concrete state to abstract meaning             |
| Representation invariant | Defines valid concrete states                       |
| Precondition             | Caller obligation                                   |
| Postcondition            | Implementation guarantee                            |
| Frame condition          | Specifies what remains unchanged                    |
| Exception safety         | State guarantees when operations fail               |
| Encapsulation            | Restricts direct access to internal state           |
| Information hiding       | Conceals implementation decisions                   |
| Aliasing                 | Multiple references to shared state                 |
| Ownership                | Responsibility for access and mutation              |
| Immutability             | State cannot change after construction              |
| Persistence              | Previous abstract versions remain available         |
| Behavioral equivalence   | Same permitted observable behavior                  |
| Substitutability         | Implementations preserve abstraction contracts      |
| Stack                    | Last-in, first-out sequence                         |
| Queue                    | First-in, first-out sequence                        |
| List                     | Positionally accessible sequence                    |
| Set                      | Unique elements under an equality relation          |
| Map                      | Unique keys associated with values                  |
| Amortized analysis       | Cost guarantee over an operation sequence           |
| Differential testing     | Comparison against a reference model                |
| Contract testing         | Verification of specified behavior                  |
| Trace equivalence        | Comparison of observable execution histories        |

## **16.2 Essential mathematical formulas**

ADT mathematical model

\\[ \mathcal{A}=(D,O,\Sigma) \\]

Abstraction function

\\[ AF:R\_{\text{valid}}\rightarrow A \\]

Representation invariant

\\[ RI:R\rightarrow\\{true,false\\} \\]

Data refinement correctness — state component

\\[ AF(op_R(r,x))=op_A(AF(r),x) \\]

Design by contract

\\[ \\{RI\land P\\}\ op\ \\{RI'\land Q\\} \\]

Stack push-pop law

\\[ pop(push(s,x))=(s,x) \\]

Circular queue insertion position

\\[ tail=(head+count)\bmod C \\]

Array insertion movement count

\\[ M(n,i)=n-i \\]

Set insertion idempotence

\\[ add(add(S,x),x)=add(S,x) \\]

Map replacement law

\\[ get(put(M,k,v),k)=v \\]

Geometric resizing copy count

\\[ M=C-c_0 \\]

MiniDSA selected push-sequence events

\\[ C\_{\text{events}}=n+2(C-c_0) \\]

Potential method

\\[ \hat c_i=c_i+\Phi_i-\Phi\_{i-1} \\]

Shifting queue total movements

\\[ M(n)=\frac{n(n-1)}2 \\]

Banking conservation invariant

\\[ \sum\_{i=1}^{m}Balance_i=\text{constant} \\]

## **16.3 Common engineering misconceptions**

| Misconception                                                  | Correct understanding                                     |
| -------------------------------------------------------------- | --------------------------------------------------------- |
| An ADT is a data structure                                     | An ADT specifies behavior; a data structure represents it |
| A C# interface fully defines behavior                          | Signatures alone cannot express every semantic guarantee  |
| Private fields guarantee correctness                           | Operations must still preserve invariants                 |
| Private fields guarantee thread safety                         | Synchronization is a separate requirement                 |
| `readonly` means immutable                                     | It may only prevent reassignment                          |
| Read-only interfaces guarantee stable state                    | Other aliases may still mutate the object                 |
| All stack implementations have identical costs                 | Representations have different resource guarantees        |
| Amortized O(1) means every operation is O(1)                   | Individual operations may be expensive                    |
| Amortized analysis requires random inputs                      | It can establish deterministic sequence-wide bounds       |
| Queue removal requires shifting                                | Circular storage avoids shifting                          |
| Sets must use hash tables                                      | Linear and tree-based sets are also valid                 |
| Map values must be unique                                      | Only keys must be unique                                  |
| Returning zero means a map key is missing                      | Zero may be a legitimate value                            |
| Equivalent outputs prove complete equivalence                  | Exceptions, histories and other observations may differ   |
| Passing differential tests proves correctness                  | Testing supplies evidence, not a universal proof          |
| In-memory duplicate detection provides exactly-once processing | Durable coordination is additionally required             |
| A representation invariant is a financial invariant            | They govern different abstraction levels                  |

## **16.4 Engineering decisions made in Lesson 004**

| Decision                                         | Rationale                               |
| ------------------------------------------------ | --------------------------------------- |
| Generic interfaces separate from implementations | Preserve abstraction boundaries         |
| Two independent stack representations            | Demonstrate substitutability            |
| Circular queue                                   | Avoid quadratic front-removal workloads |
| Geometric capacity growth                        | Demonstrate amortized analysis          |
| `List<T>`-backed reference sequence              | Prioritize contract semantics           |
| Linear set and map                               | Make equality and uniqueness explicit   |
| Explicit invariant validators                    | Avoid hidden validation overhead        |
| Checked financial arithmetic                     | Prevent silent numeric overflow         |
| Immutable scalar trace records                   | Preserve historical observations        |
| Tracing decorator                                | Separate instrumentation from storage   |
| Stable key equality assumption                   | Preserve set/map semantics              |
| Single-threaded implementations                  | Keep introductory contracts precise     |

The full custom dynamic array, hash table, linked collection and balanced-tree implementations will be developed in their dedicated roadmap lessons.

## **16.5 Official and academic references**

### **Mathematical foundations and ADT theory**

| Reference                                                                                                                                                          | Recommended coverage                          |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------- |
| [MIT 6.031 — Abstract Data Types](https://web.mit.edu/6.031/www/sp21/classes/10-abstract-data-types/?utm_source=chatgpt.com)                                       | ADT operation categories and abstraction      |
| [MIT 6.031 — Abstraction Functions and Rep Invariants](https://web.mit.edu/6.031/www/sp21/classes/11-abstraction-functions-rep-invariants/?utm_source=chatgpt.com) | Representation correctness                    |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                         | Data structures and complexity                |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com)         | Amortized analysis                            |
| [Open Data Structures](https://opendatastructures.org/?utm_source=chatgpt.com)                                                                                     | Array and linked representations              |
| [Princeton Algorithms](https://algs4.cs.princeton.edu/?utm_source=chatgpt.com)                                                                                     | Stack, queue and symbol-table implementations |

### **C# and .NET engineering**

| Reference                                                                                                                                                          | Recommended coverage                 |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------ |
| [C# interfaces](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/interfaces?utm_source=chatgpt.com)                                              | Interface contracts                  |
| [C# generics](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/generics?utm_source=chatgpt.com)                                                  | Generic type design                  |
| [Covariance and contravariance](https://learn.microsoft.com/en-us/dotnet/standard/generics/covariance-and-contravariance?utm_source=chatgpt.com)                   | Generic variance                     |
| [Constraints on type parameters](https://learn.microsoft.com/en-us/dotnet/csharp/programming-guide/generics/constraints-on-type-parameters?utm_source=chatgpt.com) | Generic constraints                  |
| [Collections and data structures](https://learn.microsoft.com/en-us/dotnet/standard/collections/?utm_source=chatgpt.com)                                           | .NET collection architecture         |
| [EqualityComparer\<T>](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.equalitycomparer-1?utm_source=chatgpt.com)                          | Generic equality                     |
| [Immutable collections](https://learn.microsoft.com/en-us/dotnet/api/system.collections.immutable?utm_source=chatgpt.com)                                          | Persistent and immutable collections |
| [xUnit](https://xunit.net/?utm_source=chatgpt.com)                                                                                                                 | Software verification                |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                             | Performance measurement              |

### **Runtime source-code investigation**

| Source                                                                                                                                                                | Investigation target                    |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------- |
| [Stack.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Collections/src/System/Collections/Generic/Stack.cs?utm_source=chatgpt.com)               | Array storage, growth and slot clearing |
| [Queue.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/Queue.cs?utm_source=chatgpt.com)           | Circular buffer architecture            |
| [List.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs?utm_source=chatgpt.com)             | Capacity growth and element shifting    |
| [HashSet.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/HashSet.cs?utm_source=chatgpt.com)       | Equality and uniqueness                 |
| [Dictionary.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/Dictionary.cs?utm_source=chatgpt.com) | Key lookup and internal storage         |

These links are study references. The current runtime source revisions were not fetched or independently inspected during this lesson.

### **Recommended textbooks**

**Introduction to Algorithms**

Elementary data structures, mathematical correctness and amortized analysis.

**Program Development in Java: Abstraction, Specification, and Object-Oriented Design**

Abstract data types, specifications, abstraction functions and representation invariants. The concepts transfer directly to C#.

**Object-Oriented Software Construction**

Design by contract, encapsulation, preconditions, postconditions and invariants.

**Purely Functional Data Structures**

Persistent data structures, structural sharing and amortized analysis.

**Algorithms**

Practical data structure implementations and algorithm engineering.

## **16.6 MiniDSA cumulative implementation progress**

### **MiniDSA engineering tracker**

17/20

Operation counter infrastructure

Lesson 002

Deterministic input generators

Lesson 002

Immutable execution trace events

Lesson 003

Bounded trace buffer

Lesson 003

Instrumented traversal and transaction filter

Lesson 003

Generic ADT interfaces

Lesson 004

Contract validation helper

Lesson 004

Array-backed stack

Lesson 004

Linked stack

Lesson 004

Circular queue

Lesson 004

Array sequence

Lesson 004

Linear set

Lesson 004

Linear map

Lesson 004

Representation invariant validators

Lesson 004

Deterministic stack tracing decorator

Lesson 004

Banking ADT composition laboratory

Lesson 004

Executed independent reference experiments

Lesson 004

C# compilation and unit tests

Pending

Complete regression testing

Pending

Empirical .NET benchmarks

Pending

Completed source deliverables mean code or design has been supplied. They do not imply successful compilation or production readiness.

## **16.7 Learning progress checklist**

### **Lesson 004 study tracker**

0/20

Mathematical specification of abstract data types

ADT versus data structure versus algorithm

Abstraction functions and concrete representations

Representation invariants and data refinement

Preconditions, postconditions and frame conditions

Exception-safety contracts

Encapsulation and representation exposure

Aliasing, ownership and defensive copying

Mutability, immutability and structural sharing

Behavioral equivalence and substitutability

Generic C# interfaces and equality comparers

Stack and queue mathematical contracts

Circular queue wraparound and resizing

List insertion and removal complexity

Set and map algebraic laws

Aggregate and potential-method amortized analysis

MiniDSA reference implementations

Deterministic ADT execution traces

Contract and differential software testing

Enterprise banking ADT composition

Study progress tracking only. No knowledge assessment.

## **16.8 Master roadmap progress**

Lessons delivered

# **4 / 150**

Curriculum coverage

# **2.67%**

Current phase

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

Next

Progress represents delivered curriculum content rather than assessed mastery.

# **Next lesson — Lesson 005**

## **Algorithm Correctness & Invariants**

Lesson 003 introduced computational state transitions.

Lesson 004 established abstract state, representation invariants and operation contracts.

Lesson 005 will unify these concepts into a systematic framework for proving algorithm correctness.

| Topic                  | Planned coverage                                       |
| ---------------------- | ------------------------------------------------------ |
| Formal specification   | Preconditions, postconditions and logical predicates   |
| Propositional logic    | Implication, equivalence and quantifiers               |
| Mathematical induction | Weak and strong induction                              |
| Hoare logic            | Assignment, composition, selection and iteration rules |
| Weakest preconditions  | Deriving requirements from desired results             |
| Loop invariants        | Initialization, maintenance and termination            |
| Loop variants          | Well-founded termination arguments                     |
| Recursive correctness  | Inductive reasoning over recursive calls               |
| Data refinement        | Concrete versus abstract correctness                   |
| Safety and liveness    | Correct state and eventual progress                    |
| Counterexamples        | Identifying defective specifications                   |
| Financial invariants   | Conservation, uniqueness and consistency               |
| Property-based testing | Generating reproducible correctness evidence           |
| MiniDSA                | Invariant-aware algorithm verification infrastructure  |

## **Reusable Lesson 005 prompt**

Start Lesson 005 — Algorithm Correctness & Invariants.\
\
Follow our DSA Engineering Master Roadmap v1.0 and established 16-section learning standard.\
\
Teach me in full technical detail, including formal specifications, propositional and predicate logic, mathematical induction, strong induction, Hoare logic, weakest preconditions, preconditions, postconditions, frame conditions, partial correctness, total correctness, loop invariants, loop variants, well-founded termination, recursive correctness, data refinement, safety and liveness, counterexamples, mathematical proofs, internal architecture, execution diagrams, worked examples, complexity analysis, C# implementations, enterprise banking scenarios and practical laboratories.\
\
Extend MiniDSA from Lesson 004 with reusable contract and invariant verification infrastructure, invariant-aware algorithms, deterministic counterexample generation, property-based software tests, differential testing and reproducible correctness experiments.\
\
Reuse the generic ADT interfaces, reference implementations, operation counters, deterministic input generators and immutable execution traces from previous lessons where applicable.\
\
Include formal correctness proofs and programmatic verification of traversal, conditional accumulation, stack and queue operations, binary search and financial conservation invariants.\
\
Distinguish formal proofs, actual executed results and proposed implementation behavior. Preserve existing MiniDSA contracts and clearly report compilation and regression-testing limitations.\
\
Prioritize deep DSA fundamentals before LeetCode problem solving. No knowledge assessment.

&#x20;Copy Lesson 005 prompt

## **The central principle of Lesson 004**

**A data structure is not defined by its memory layout. It is defined by the abstract behavior that its implementation must correctly preserve.**

**Mathematical specification**

Defines the intended abstract behavior

**Interface contract**

Defines permitted operations and guarantees

**Concrete representation**

Stores and organizes computational state

**Representation invariant**

Constrains valid concrete states

**Correct implementation**

Preserves abstract semantics and invariants

**Software verification**

Supplies reproducible implementation evidence

Once we understand this separation, learning advanced data structures becomes considerably more systematic. Instead of memorizing implementations, we can derive them from mathematical specifications, prove that their representations preserve the required behavior, analyze their resource costs and verify their correctness through reproducible software experiments.
