# **Lesson 004 — Abstract Data Types & Interface Contracts**

Phase 01 — Computer Science & Algorithm Fundamentals

## **01 — Learning objectives and prerequisites**

One of the most important principles in data structure engineering is the separation between **logical behavior and physical implementation**.

When an application uses a stack, queue, dictionary or priority queue, it should not necessarily need to understand how that structure organizes its internal memory.

Abstract Data Types (ADTs) and interface contracts provide the mathematical and engineering foundations for this separation.

### **1.1 Learning objectives**

In this lesson, we will study:

- Abstract Data Types and their mathematical specifications.
- Abstract state and concrete representation.
- Operations and behavioral semantics.
- Abstraction functions.
- Representation invariants.
- Interface contracts.
- Preconditions and postconditions.
- Algebraic specifications.
- Encapsulation and information hiding.
- Representation independence.
- Mutable and immutable data structures.
- Generic interfaces.
- Exception and failure contracts.
- Behavioral substitutability.
- Equivalence of different implementations.
- Stack and queue ADTs.
- Standalone C# and Python implementations.
- Mathematical correctness proofs.
- Performance and memory trade-offs.

### **1.2 Prerequisites**

This lesson builds conceptually on:

- Lesson 001 — Data structures, algorithms and computational thinking.
- Lesson 002 — Problem specifications and computational models.
- Lesson 003 — Pseudocode, control flow and tracing.

No existing implementation or previous project is required.

### **1.3 Why ADTs matter in enterprise engineering**

| Engineering system  | Example abstraction                                      |
| ------------------- | -------------------------------------------------------- |
| SQL Server          | Buffer pool, index and transaction manager interfaces    |
| PostgreSQL          | Access methods and executor interfaces                   |
| Redis               | Lists, sets, sorted sets and streams                     |
| .NET                | `IEnumerable<T>`, `IList<T>`, `IDictionary<TKey,TValue>` |
| Python              | Iterable, sequence and mutable-mapping protocols         |
| Kafka               | Append-only log abstraction                              |
| Distributed systems | Replicated state-machine abstraction                     |
| Banking systems     | Payment queues, journals and account repositories        |

ADTs allow engineers to reason about required behavior independently of how it is implemented.

## **02 — Fundamental concepts and terminology**

### **2.1 What is an Abstract Data Type?**

An Abstract Data Type is a mathematical or behavioral model that defines:

1. A collection of possible abstract states.
2. A collection of permitted operations.
3. The meaning and expected result of each operation.
4. Constraints governing valid states and transitions.

An ADT specifies **what a data structure does**, not necessarily how it does it.

For example, a stack supports:

```plaintext
Stack<T>

Push(value)
Pop()
Peek()
Count()
IsEmpty()
```

Its defining behavior is Last-In, First-Out (LIFO).

The specification does not require the stack to use arrays or linked nodes.

### **2.2 ADT versus data structure versus interface**

| Concept            | Responsibility                         | Example                            |
| ------------------ | -------------------------------------- | ---------------------------------- |
| Abstract Data Type | Defines logical behavior               | Stack follows LIFO                 |
| Interface          | Exposes callable operations and types  | `IStack<T>`                        |
| Data structure     | Organizes concrete data                | Array or linked nodes              |
| Implementation     | Executes the operations                | `ArrayStack<T>`                    |
| Instance           | Represents a particular runtime object | One stack containing three records |

An interface declaration alone is not the full ADT specification.

Two classes can implement the same interface while behaving differently.

For example:

```csharp
public interface IStack<T>
{
    void Push(T value);
    T Pop();
}
```

A class could incorrectly implement `Pop()` by removing the oldest element rather than the newest.

It would satisfy the syntactic interface but violate the behavioral contract.

### **2.3 Levels of abstraction**

**Application requirement**

Retrieve pending items in reverse insertion order.

**Abstract Data Type**

Stack — Last-In, First-Out

**Interface contract**

Push · Pop · Peek · Count

**Array stack**

Indexed storage

**Linked stack**

References between nodes

The application should depend on the abstract behavior and contract wherever implementation-specific details are unnecessary.

### **2.4 Common ADTs**

| ADT            | Fundamental behavior               | Possible implementations           |
| -------------- | ---------------------------------- | ---------------------------------- |
| Sequence       | Ordered collection                 | Array, linked list                 |
| Stack          | Last-In, First-Out                 | Dynamic array, linked list         |
| Queue          | First-In, First-Out                | Circular buffer, linked list       |
| Deque          | Insertion and removal at both ends | Circular array, doubly linked list |
| Set            | Unique elements                    | Hash table, tree, bitset           |
| Map            | Key-to-value association           | Hash table, search tree            |
| Priority queue | Remove according to priority       | Heap, balanced tree                |
| Graph          | Vertices connected by edges        | Adjacency list, adjacency matrix   |

### **2.5 Abstract state**

Consider a stack containing:

```plaintext
[10, 20, 30]
```

Using the convention that the rightmost element is the top:

```plaintext
Bottom = 10
Top    = 30
```

This ordered sequence represents the abstract state.

The abstract state does not specify:

- The memory address of each element.
- Whether the elements are stored contiguously.
- The number of allocated slots.
- Whether the implementation uses pointers.
- How memory is allocated or reclaimed.

### **2.6 Concrete representation**

Two implementations can represent the same abstract stack differently.

The implementations differ in storage organization, while their abstract behavior remains identical.

### **2.7 Encapsulation**

Encapsulation combines internal state and the operations that manipulate that state while controlling external access.

A correctly encapsulated stack does not allow callers to arbitrarily change its internal element count or modify its node links.

For example:

```csharp
private T[] _items;
private int _count;
```

The fields are private because their unrestricted modification could violate the stack's representation invariants.

Encapsulation protects the consistency of internal state.

### **2.8 Information hiding**

Information hiding is the design principle of concealing implementation decisions that clients do not need to know.

For example, the caller of:

```csharp
stack.Push(100);
```

does not need to know whether the implementation:

- Writes to an array slot.
- Allocates a linked node.
- Resizes storage.
- Obtains memory from an object pool.

This makes future implementation changes easier, provided the documented behavioral and nonfunctional contracts remain satisfied.

### **2.9 Interface contracts**

An interface contract defines the guarantees and obligations shared between an implementation and its clients.

A complete contract may specify:

- Accepted input types and value domains.
- Preconditions.
- Postconditions.
- State invariants.
- Failure and exception behavior.
- Mutation behavior.
- Ordering guarantees.
- Concurrency guarantees.
- Ownership and aliasing rules.
- Complexity guarantees, if promised.

A method signature defines how an operation is invoked. A contract defines what invoking it means.

## **03 — Mathematical foundations**

### **3.1 Formal definition of an ADT**

An abstract data type can be modeled as a mathematical structure:

\\[ ADT=(S,O,C) \\]

Where:

- \\(S\\): set of possible abstract states.
- \\(O\\): collection of operations.
- \\(C\\): behavioral constraints governing those operations.

An operation can be modeled as a state transition:

\\[ op:S\times Input\rightarrow S\times Output \\]

For example, pushing an element onto a stack transforms its abstract state:

\\[ Push(S,x)=(S\mathbin{\\|}\langle x\rangle) \\]

Where \\(\\|\\) denotes sequence concatenation.

The operation is defined in terms of an abstract sequence, rather than array indices or memory addresses.

### **3.2 The Sequence ADT**

A sequence is an ordered collection of elements:

\\[ S=\langle s_0,s_1,\ldots,s\_{n-1}\rangle \\]

Unlike a set, a sequence preserves position and multiplicity.

Representative operations:

| Operation     | Mathematical semantics                  |
| ------------- | --------------------------------------- |
| `Length()`    | Return \\(n\\)                          |
| `Get(i)`      | Return \\(s_i\\)                        |
| `Set(i,x)`    | Replace the element at position \\(i\\) |
| `Insert(i,x)` | Insert \\(x\\) at position \\(i\\)      |
| `RemoveAt(i)` | Remove the element at position \\(i\\)  |
| `Append(x)`   | Add \\(x\\) to the end                  |

A sequence may contain duplicate values:

\\[ \langle10,20,10\rangle \\]

Different physical sequence implementations have different access and mutation costs.

### **3.3 The Set ADT**

A set represents a collection of unique elements:

\\[ S=\\{x_1,x_2,\ldots,x_n\\} \\]

Its fundamental operations include:

\\[ Insert(S,x)=S\cup\\{x\\} \\]

\\[ Remove(S,x)=S\setminus\\{x\\} \\]

\\[ Contains(S,x)=[x\in S] \\]

Set insertion is idempotent at the abstract-state level:

\\[ Insert(Insert(S,x),x)=Insert(S,x) \\]

A set containing:

\\[ \\{10,20,30\\} \\]

is unchanged when the already-present value 20 is inserted.

An implementation may nevertheless produce diagnostic counters, resize storage or return an indicator distinguishing new insertion from an existing element.

### **3.4 The Map ADT**

A map represents an association between keys and values.

Mathematically, it is a finite partial function:

\\[ M:K\rightharpoonup V \\]

Representative operations:

```plaintext
Put(key, value)
Get(key)
ContainsKey(key)
Remove(key)
Count()
```

An insertion or update can be defined as:

\\[ M'=M[k\mapsto v] \\]

The required postcondition is:

\\[ M'(k)=v \\]

For every other existing key \\(k'\ne k\\):

\\[ M'(k')=M(k') \\]

This last condition is an example of a **frame condition**: it specifies which parts of the abstract state must remain unchanged.

### **3.5 The Priority Queue ADT**

A priority queue stores elements associated with priorities.

Its operations typically include:

```plaintext
Insert(item, priority)
PeekBest()
RemoveBest()
Count()
```

For a minimum-oriented priority queue:

\\[ PeekBest(Q)\in \arg\min\_{x\in Q}priority(x) \\]

If multiple elements share the same priority, the specification must establish whether:

- Any tied element is acceptable.
- Earlier insertion order is preserved.
- Another deterministic tie-breaking rule applies.

A priority queue differs from an ordinary queue because removal is based on priority rather than arrival order.

### **3.6 The Stack ADT**

Represent a stack as a sequence:

\\[ S=\langle s_0,s_1,\ldots,s\_{n-1}\rangle \\]

The final element is the top.

Push:

\\[ Push(S,x)=S\mathbin{\\|}\langle x\rangle \\]

Peek:

\\[ Peek(S)=s\_{n-1},\quad n>0 \\]

Pop:

\\[ Pop(S)= \left( \langle s_0,\ldots,s\_{n-2}\rangle, s\_{n-1} \right) \\]

Count:

\\[ Count(S)=|S| \\]

IsEmpty:

\\[ IsEmpty(S)=[|S|=0] \\]

### **3.7 Algebraic specification of a stack**

Algebraic specifications describe operations using mathematical laws.

Let \\(\epsilon\\) denote the empty stack.

For any valid element \\(x\\):

\\[ Peek(Push(S,x))=x \\]

If \\(\pi_1\\) extracts the resulting stack and \\(\pi_2\\) extracts the returned element from `Pop`:

\\[ \pi_1(Pop(Push(S,x)))=S \\]

\\[ \pi_2(Pop(Push(S,x)))=x \\]

\\[ Count(Push(S,x))=Count(S)+1 \\]

\\[ IsEmpty(\epsilon)=True \\]

These equations describe observable stack behavior independently of concrete storage.

For a bounded stack, the `Push` laws apply only when free capacity exists.

### **3.8 The Queue ADT**

A queue is also modeled as an ordered sequence:

\\[ Q=\langle q_0,q_1,\ldots,q\_{n-1}\rangle \\]

But removal occurs at the opposite end from insertion.

Enqueue:

\\[ Enqueue(Q,x)=Q\mathbin{\\|}\langle x\rangle \\]

Peek:

\\[ Peek(Q)=q_0,\quad n>0 \\]

Dequeue:

\\[ Dequeue(Q)= \left( \langle q_1,\ldots,q\_{n-1}\rangle, q_0 \right) \\]

This is First-In, First-Out (FIFO) behavior.

**Stack — LIFO**

**Queue — FIFO**

### **3.9 Preconditions and postconditions**

For a bounded stack of capacity \\(C\\):

\\[ 0\leq |S|\leq C \\]

The `Push` operation has the successful-execution precondition:

\\[ |S|\<C \\]

Its postcondition is:

\\[ S'=S\mathbin{\\|}\langle x\rangle \\]

The `Pop` operation has:

\\[ |S|>0 \\]

Successful postcondition:

\\[ |S'|=|S|-1 \\]

And the returned value must be the old top.

For our implementation, violating these successful-execution preconditions produces a documented exception and leaves the abstract state unchanged.

### **3.10 Abstraction functions**

An abstraction function maps a concrete representation to its corresponding abstract state.

\\[ AF:R\_{valid}\rightarrow S \\]

Where:

- \\(R\_{valid}\\): valid concrete representations.
- \\(S\\): abstract ADT states.

For an array-backed stack:

\\[ R=(A,k) \\]

Where \\(A\\) is the backing array and \\(k\\) is the number of stored elements.

The abstraction function is:

\\[ AF(A,k)=\langle A[0],A[1],\ldots,A[k-1]\rangle \\]

Consider:

```plaintext
Backing array: [10, 20, 30, null, null]
Count:         3
Capacity:      5
```

The abstract state is:

\\[ AF(A,3)=\langle10,20,30\rangle \\]

Unused storage slots are not part of the abstract sequence.

### **3.11 Representation invariants**

A representation invariant is a predicate over concrete state.

\\[ RI:R\rightarrow\\{True,False\\} \\]

For our bounded array stack:

\\[ RI(A,k)\equiv A\ne null \land 0\leq k\leq length(A) \land length(A)>0 \\]

Our implementation additionally clears inactive slots, helping prevent references to removed elements from being retained unnecessarily.

That clearing rule is a representation and memory-management policy, not a requirement of the abstract stack itself.

## **04 — Internal architecture and memory layout**

### **4.1 Abstract state versus concrete state**

**Concrete representation**

Array capacity = 5, active count = 3

**Abstraction function**

Select the active prefix.

**Abstract state**

[10, 20, 30]

The abstraction function deliberately hides unused capacity, layout and runtime object metadata.

### **4.2 Array-backed stack representation**

A bounded stack uses:

```plaintext
ArrayStack<T>
├── items: array of capacity C
└── count: number of active elements
```

When the stack is nonempty, the top is stored at:

\\[ topIndex=count-1 \\]

The next free position, when available, is:

\\[ nextIndex=count \\]

For example:

```plaintext
items = [10, 20, 30, null, null]
count = 3
```

Pushing 40 writes to index 3 and increments the count to 4.

### **4.3 Linked-stack representation**

A linked stack uses a head reference and nodes:

```plaintext
LinkedStack<T>
├── head
├── count
└── capacity

Node<T>
├── value
└── next
```

Top

Reachable value order: 30, 20, 10

Since the head-to-tail traversal produces values from top to bottom:

\\[ AF(head)=Reverse(ValuesFromHead(head)) \\]

This reversal is needed because our abstract sequence convention places the top at the rightmost position.

### **4.4 Linked-stack representation invariants**

The representation must satisfy:

- The logical capacity is positive.
- The linked structure contains no cycles.
- Exactly `count` nodes are reachable from `head`.
- `head` is null if and only if `count` is zero.
- The node count does not exceed capacity.
- Internal nodes are not directly exposed to callers.

Formally:

\\[ 0\leq count\leq capacity \\]

\\[ Length(Reachable(head))=count \\]

\\[ head=null\iff count=0 \\]

### **4.5 Circular queue representation**

A naïve array queue could remove the first element and then shift every remaining element left.

That removal would require:

\\[ O(n) \\]

element movements.

A circular array avoids these shifts by maintaining an index identifying the front of the queue.

```plaintext
RingQueue<T>
├── items
├── head
└── count
```

The next insertion position is:

\\[ tail=(head+count)\bmod capacity \\]

The abstract queue state is:

\\[ AF(A,h,k)= \langle A[h], A[(h+1)\bmod C], \ldots, A[(h+k-1)\bmod C] \rangle \\]

Where \\(C\\) is the capacity.

### **4.6 Circular array wraparound**

Physical array order differs from logical queue order.

For this example:

\\[ head=3,\quad count=3,\quad capacity=5 \\]

Therefore:

\\[ tail=(3+3)\bmod5=1 \\]

The queue's next insertion goes to index 1.

### **4.7 Circular queue invariants**

For positive capacity \\(C\\):

\\[ 0\leq head\<C \\]

\\[ 0\leq count\leq C \\]

If the queue is not full, the next insertion location is:

\\[ (head+count)\bmod C \\]

Maintaining an explicit count resolves the ambiguity between the full and empty cases when their circular head and tail positions would otherwise coincide.

### **4.8 Memory representation comparison**

| Feature              | Array stack                        | Linked stack                    | Circular queue                     |
| -------------------- | ---------------------------------- | ------------------------------- | ---------------------------------- |
| Storage              | Preallocated slots                 | Separately allocated nodes      | Preallocated slots                 |
| Logical ordering     | Active array prefix                | Reversed head traversal         | Circular traversal                 |
| Capacity storage     | \\(O(C)\\) slots                   | Logical bound, not preallocated | \\(O(C)\\) slots                   |
| Live element storage | Up to \\(C\\) values or references | \\(O(n)\\) nodes                | Up to \\(C\\) values or references |
| Indirection          | Array slot access                  | Reference to node               | Array slot access                  |
| Main metadata        | Count                              | Head, count, capacity           | Head, count                        |

Actual memory sizes depend on the language runtime, element representation, object headers, alignment and allocation behavior.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Array stack: Push operation**

```plaintext
PUSH(value)

    IF count = capacity:
        RAISE StackFull

    items[count] ← value

    count ← count + 1
```

The new value becomes the final element of the active prefix.

### **5.2 Array stack: Pop operation**

```plaintext
POP()

    IF count = 0:
        RAISE StackEmpty

    value ← items[count - 1]

    count ← count - 1

    Clear items[count]

    RETURN value
```

Clearing the inactive slot prevents the array from retaining a removed object reference unnecessarily.

### **5.3 Array stack interactive visualization**

**Bounded array stack**

3 / 5 occupied

PushPopPeek

The top element is 30.

Reset

Observe that the physical slot position changes, but the public behavior remains governed by LIFO semantics.

### **5.4 Linked stack: Push operation**

```plaintext
PUSH(value)

    IF count = capacity:
        RAISE StackFull

    newNode ← Node(value)

    newNode.next ← head

    head ← newNode

    count ← count + 1
```

Only a new node and the head reference need to be updated.

### **5.5 Linked stack: Pop operation**

```plaintext
POP()

    IF head = null:
        RAISE StackEmpty

    oldHead ← head

    head ← oldHead.next

    count ← count - 1

    RETURN oldHead.value
```

The previous head becomes unreachable through the stack, allowing it to become eligible for reclamation if no other references retain it.

### **5.6 Circular queue: Enqueue operation**

```plaintext
ENQUEUE(value)

    IF count = capacity:
        RAISE QueueFull

    tail ← (head + count) MOD capacity

    items[tail] ← value

    count ← count + 1
```

The modulo operation wraps the physical insertion position back to index zero when necessary.

### **5.7 Circular queue: Dequeue operation**

```plaintext
DEQUEUE()

    IF count = 0:
        RAISE QueueEmpty

    value ← items[head]

    Clear items[head]

    head ← (head + 1) MOD capacity

    count ← count - 1

    RETURN value
```

Rather than moving every remaining element, the algorithm changes the logical front.

### **5.8 Interactive circular-queue simulator**

### **FIFO and circular-buffer wraparound**

Abstract queue, front to rear

A

B

C

EnqueueDequeue

The front is A; the next insertion is index 3.

Reset

The circular queue illustrates the distinction between physical memory positions and logical operation semantics particularly clearly.

## **06 — Step-by-step worked examples**

### **6.1 Stack execution trace**

Capacity: 4.

| Operation  | Abstract state, bottom to top | Return value |
| ---------- | ----------------------------- | ------------ |
| Initialize | `[]`                          | —            |
| Push(10)   | `[10]`                        | —            |
| Push(20)   | `[10,20]`                     | —            |
| Push(30)   | `[10,20,30]`                  | —            |
| Peek()     | `[10,20,30]`                  | 30           |
| Pop()      | `[10,20]`                     | 30           |
| Push(40)   | `[10,20,40]`                  | —            |
| Pop()      | `[10,20]`                     | 40           |

Notice that `Peek()` does not modify abstract state.

### **6.2 Two equivalent stack implementations**

Consider the abstract operation sequence:

```plaintext
Push(10)
Push(20)
Push(30)
Pop()
```

The concrete representations differ.

| Operation  | Array representation | Linked representation, head first |
| ---------- | -------------------- | --------------------------------- |
| Initialize | `[]`                 | `null`                            |
| Push(10)   | `[10]`               | `10 → null`                       |
| Push(20)   | `[10,20]`            | `20 → 10`                         |
| Push(30)   | `[10,20,30]`         | `30 → 20 → 10`                    |
| Pop()      | `[10,20]`            | `20 → 10`                         |

Both return 30.

Applying their respective abstraction functions produces identical abstract states throughout the execution.

### **6.3 Queue execution trace**

Capacity: 3.

| Operation  | Abstract queue, front to rear | Return value |
| ---------- | ----------------------------- | ------------ |
| Initialize | `[]`                          | —            |
| Enqueue(A) | `[A]`                         | —            |
| Enqueue(B) | `[A,B]`                       | —            |
| Enqueue(C) | `[A,B,C]`                     | —            |
| Dequeue()  | `[B,C]`                       | A            |
| Enqueue(D) | `[B,C,D]`                     | —            |
| Dequeue()  | `[C,D]`                       | B            |
| Dequeue()  | `[D]`                         | C            |
| Dequeue()  | `[]`                          | D            |

### **6.4 Physical wraparound trace**

| Operation  | Physical array | Head | Count |
| ---------- | -------------- | ---- | ----- |
| Initialize | `[—,—,—]`      | 0    | 0     |
| Enqueue(A) | `[A,—,—]`      | 0    | 1     |
| Enqueue(B) | `[A,B,—]`      | 0    | 2     |
| Enqueue(C) | `[A,B,C]`      | 0    | 3     |
| Dequeue()  | `[—,B,C]`      | 1    | 2     |
| Enqueue(D) | `[D,B,C]`      | 1    | 3     |
| Dequeue()  | `[D,—,C]`      | 2    | 2     |
| Dequeue()  | `[D,—,—]`      | 0    | 1     |
| Dequeue()  | `[—,—,—]`      | 1    | 0     |

The final `head` does not need to return to zero.

All empty concrete states satisfying the representation invariant map to the same abstract empty queue.

### **6.5 Overflow and underflow contracts**

Consider a bounded stack of capacity 2.

```plaintext
Push(10)
Push(20)
Push(30)
```

The third operation exceeds capacity.

Its required behavior is:

```plaintext
Operation failed: StackFull
Count remains 2
Peek returns 20
```

Now consider:

```plaintext
Pop()
Pop()
Pop()
```

The first two operations return 20 and 10. The final operation fails because the stack is empty.

Both a valid result and a failed operation must be defined by the contract.

### **6.6 Null values and ambiguous results**

Suppose the stack permits null values.

```plaintext
Push(null)
```

A subsequent `Pop()` must return null successfully.

If an implementation also returns null to indicate an empty stack, callers cannot distinguish:

- A successful removal of a stored null.
- An unsuccessful removal from an empty stack.

Possible API designs include:

- Throwing an exception on empty.
- Returning a success flag and an output value.
- Returning an explicit discriminated result type.

Our implementations allow null elements and use exceptions to distinguish empty structures.

## **07 — Correctness proofs and invariants**

### **7.1 The central correctness condition**

For every valid concrete representation \\(r\\), the concrete operation should implement its corresponding abstract operation.

This can be represented as a commuting diagram.

For state-changing operations:

\\[ AF(op\_{concrete}(r,x)) = op\_{abstract}(AF(r),x) \\]

For operations that also return a value, both the resulting state and returned value must satisfy the abstract specification.

### **7.2 Proving array-stack initialization**

The constructor creates an array of capacity \\(C>0\\) and initializes:

\\[ count=0 \\]

Therefore:

\\[ 0\leq count\leq C \\]

The abstraction function returns an empty active prefix:

\\[ AF(A,0)=\epsilon \\]

Both the representation invariant and abstract initialization semantics hold.

### **7.3 Proving Push preserves the invariant**

Assume:

\\[ 0\leq count\<C \\]

The algorithm writes the new element at index `count`.

This is a valid array index because:

\\[ count\<C \\]

It then increments the count:

\\[ count'=count+1 \\]

Consequently:

\\[ 0\<count'\leq C \\]

The new abstraction is:

\\[ AF(A',count') = AF(A,count)\mathbin{\\|}\langle x\rangle \\]

This is exactly the abstract `Push` specification.

### **7.4 Proving Pop preserves the invariant**

Assume:

\\[ 0\<count\leq C \\]

The operation retrieves:

\\[ x=A[count-1] \\]

Then:

\\[ count'=count-1 \\]

Therefore:

\\[ 0\leq count'\<C \\]

The active prefix loses its last element, and the old last element is returned.

Hence both the resulting abstract state and return value satisfy `Pop`.

### **7.5 Proving linked-stack Push**

Assume the linked structure is acyclic and contains exactly \\(k\\) reachable nodes.

A newly allocated node points to the existing head:

```plaintext
newNode.next = oldHead
```

Because the new node was not previously part of the structure, this does not introduce a cycle.

The reachable-node count becomes:

\\[ k'=k+1 \\]

Head-to-tail order is now:

\\[ \langle x\rangle\mathbin{\\|}OldHeadOrder \\]

Applying the reversal-based abstraction function:

\\[ AF(newHead)=AF(oldHead)\mathbin{\\|}\langle x\rangle \\]

This is the required LIFO push behavior.

### **7.6 Proving linked-stack Pop**

When the structure is nonempty, the head contains the abstract top.

The operation returns its value and changes:

\\[ head'=head.next \\]

The number of reachable nodes decreases by one.

Removing the first node cannot introduce a cycle. The new linked structure therefore remains valid and represents the abstract stack without its previous top.

### **7.7 Proving circular-queue Enqueue**

Assume:

\\[ 0\leq count\<C \\]

The occupied physical indices are:

\\[ (h+i)\bmod C,\quad 0\leq i\<count \\]

The insertion index is:

\\[ t=(h+count)\bmod C \\]

Because `count` is smaller than capacity, the new insertion index is not among the currently occupied positions.

Writing the new value at \\(t\\) and incrementing the count appends exactly one element to the abstract queue.

\\[ AF(A',h,count+1)=AF(A,h,count)\mathbin{\\|}\langle x\rangle \\]

### **7.8 Proving circular-queue Dequeue**

Assume:

\\[ count>0 \\]

The first abstract element is:

\\[ A[h] \\]

After returning that element, update:

\\[ h'=(h+1)\bmod C \\]

\\[ count'=count-1 \\]

For each remaining logical position \\(i\\):

\\[ (h'+i)\bmod C = (h+i+1)\bmod C \\]

This maps the new logical position \\(i\\) to the previous logical position \\(i+1\\).

The first element is therefore removed while preserving the order of every remaining element.

### **7.9 Proof of representation independence**

Let \\(r_A\\) and \\(r_L\\) represent the array and linked stack respectively.

Assume:

\\[ AF_A(r_A)=AF_L(r_L) \\]

If both implement the same abstract operation correctly, then after applying the same valid operation:

\\[ AF_A(r_A')=AF_L(r_L') \\]

The same operation must also produce equal abstract return values and equivalent specified failures.

By induction over any finite sequence of operations, their observable ADT behavior remains equivalent.

Differences in execution time, memory allocation, object identity and other implementation-specific characteristics may still exist.

This proof concerns the specified abstract observations.

## **08 — Time and space complexity**

### **8.1 Complexity of bounded array stacks**

For an array stack with preallocated capacity \\(C\\):

| Operation           | Worst-case time |
| ------------------- | --------------- |
| Construction        | \\(\Theta(C)\\) |
| Push                | \\(\Theta(1)\\) |
| Pop                 | \\(\Theta(1)\\) |
| Peek                | \\(\Theta(1)\\) |
| Count               | \\(\Theta(1)\\) |
| Check whether empty | \\(\Theta(1)\\) |

This implementation does not dynamically resize.

Its storage requirement is:

\\[ S(C)=\Theta(C) \\]

Even if only a few elements are stored, the backing array retains its allocated capacity.

### **8.2 Complexity of bounded linked stacks**

| Operation    | Time under the ordinary unit-cost allocation model |
| ------------ | -------------------------------------------------- |
| Construction | \\(\Theta(1)\\)                                    |
| Push         | \\(\Theta(1)\\)                                    |
| Pop          | \\(\Theta(1)\\)                                    |
| Peek         | \\(\Theta(1)\\)                                    |
| Count        | \\(\Theta(1)\\)                                    |

If there are \\(n\\) live elements:

\\[ S(n)=\Theta(n) \\]

Unlike the bounded array stack, the linked stack does not allocate storage for all possible elements during construction.

However, each element requires a node with additional reference and object-management overhead.

Actual managed-runtime allocation latency is not guaranteed to be constant for every allocation because garbage collection and memory-management events can intervene.

### **8.3 Complexity of circular queues**

| Operation    | Worst-case time |
| ------------ | --------------- |
| Construction | \\(\Theta(C)\\) |
| Enqueue      | \\(\Theta(1)\\) |
| Dequeue      | \\(\Theta(1)\\) |
| Peek         | \\(\Theta(1)\\) |
| Count        | \\(\Theta(1)\\) |

Storage requirement:

\\[ S(C)=\Theta(C) \\]

Modulo-based index updates remove the need to shift elements during dequeue.

### **8.4 Circular queue versus shifting array queue**

Consider removing all \\(n\\) elements from an array queue.

If each removal shifts every remaining element, the movement cost is:

\\[ W(n)=(n-1)+(n-2)+\cdots+1+0 \\]

\\[ W(n)=\frac{n(n-1)}{2} \\]

Therefore:

\\[ T(n)=\Theta(n^2) \\]

For a circular queue, every dequeue updates the head and count without shifting the remaining elements.

Removing all \\(n\\) elements requires:

\\[ T(n)=\Theta(n) \\]

### **Queue removal complexity simulator**

Number of queued elements

## **100**

Shifting queue: element movements

# **4,950**

Circular queue: head advances

# **100**

These are counts of different elementary operations, not equivalent instruction counts or measured execution times.

### **8.5 Fixed-capacity versus dynamically resizing arrays**

Our bounded stack and queue implementations deliberately reject insertions when full.

A dynamically resizing array has a different capacity contract.

When full, it may:

1. Allocate a larger backing array.
2. Copy existing elements.
3. Replace the old backing-array reference.
4. Insert the new element.

A single resize can require:

\\[ \Theta(n) \\]

work.

With geometric growth, such as doubling capacity, the total number of copied elements across successive expansions is bounded by a geometric series:

\\[ 1+2+4+\cdots+2^k = 2^{k+1}-1 \\]

For \\(n\\) insertions, this is \\(O(n)\\) total copying work.

Thus:

\\[ T\_{\text{amortized push}}(n)=O(1) \\]

The worst-case cost of an individual resizing push remains \\(O(n)\\).

We will study amortized analysis formally in Phase 02.

### **8.6 Comparing representations**

| Characteristic              | Array stack                | Linked stack               | Circular queue                      |
| --------------------------- | -------------------------- | -------------------------- | ----------------------------------- |
| Logical behavior            | LIFO                       | LIFO                       | FIFO                                |
| Insertion                   | \\(O(1)\\)                 | \\(O(1)\\)                 | \\(O(1)\\)                          |
| Removal                     | \\(O(1)\\)                 | \\(O(1)\\)                 | \\(O(1)\\)                          |
| Preallocated storage        | Yes                        | No                         | Yes                                 |
| Per-element node allocation | No                         | Yes                        | No                                  |
| Typical locality            | Better for adjacent slots  | Depends on allocations     | Better for adjacent logical regions |
| Memory for small occupancy  | May retain unused capacity | Proportional to live nodes | May retain unused capacity          |
| Capacity policy             | Bounded                    | Bounded                    | Bounded                             |

These trade-offs demonstrate that identical asymptotic operation bounds do not imply identical runtime performance or memory characteristics.

## **09 — Implementation from scratch in C#**

### **9.1 Generic interface design**

The interfaces expose only the operations necessary to use each ADT.

```csharp
using System;
using System.Collections.Generic;

public interface IBoundedStack<T>
{
    int Count { get; }

    int Capacity { get; }

    void Push(T value);

    T Pop();

    T Peek();
}

public interface IBoundedQueue<T>
{
    int Count { get; }

    int Capacity { get; }

    void Enqueue(T value);

    T Dequeue();

    T Peek();
}
```

Our interface contract is:

| Contract                     | Requirement                                  |
| ---------------------------- | -------------------------------------------- |
| Capacity                     | Positive integer, fixed after construction   |
| Count                        | Number of active elements                    |
| Full insertion               | Throw `InvalidOperationException`            |
| Empty removal                | Throw `InvalidOperationException`            |
| Empty peek                   | Throw `InvalidOperationException`            |
| Null elements                | Permitted when supported by the element type |
| Failed full/empty operations | Preserve abstract state                      |
| Thread safety                | Not provided                                 |

The types are generic and do not need to know whether the stored values represent integers, payment requests or other objects.

### **9.2 Array-backed stack implementation**

```csharp
public sealed class ArrayStack<T> :
    IBoundedStack<T>
{
    private readonly T[] _items;

    private int _count;

    public ArrayStack(int capacity)
    {
        if (capacity <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(capacity));
        }

        _items = new T[capacity];
        _count = 0;
    }

    public int Count => _count;

    public int Capacity => _items.Length;

    public void Push(T value)
    {
        if (_count == Capacity)
        {
            throw new InvalidOperationException(
                "Stack is full.");
        }

        _items[_count] = value;

        _count++;
    }

    public T Peek()
    {
        if (_count == 0)
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }

        return _items[_count - 1];
    }

    public T Pop()
    {
        T value = Peek();

        _count--;

        // Release a removed reference, if applicable.
        _items[_count] = default!;

        return value;
    }
}
```

Important implementation details:

- `_items` is private and cannot be replaced after construction.
- `_count` determines which slots belong to the abstract stack.
- `Peek()` checks the empty-state condition.
- `Pop()` performs no mutation if the stack is empty.
- Default values and null references may be legitimate stored values; occupancy is determined by `_count`, not by slot contents.

### **9.3 Linked-stack implementation**

```csharp
public sealed class LinkedStack<T> :
    IBoundedStack<T>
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

    private Node? _head;

    private int _count;

    public LinkedStack(int capacity)
    {
        if (capacity <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(capacity));
        }

        Capacity = capacity;
    }

    public int Count => _count;

    public int Capacity { get; }

    public void Push(T value)
    {
        if (_count == Capacity)
        {
            throw new InvalidOperationException(
                "Stack is full.");
        }

        _head = new Node(value, _head);

        _count++;
    }

    public T Peek()
    {
        if (_head is null)
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }

        return _head.Value;
    }

    public T Pop()
    {
        if (_head is null)
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }

        Node node = _head;

        _head = node.Next;

        _count--;

        return node.Value;
    }
}
```

The linked nodes are private. Clients cannot introduce cycles or directly modify the node chain.

### **9.4 Circular queue implementation**

```csharp
public sealed class RingQueue<T> :
    IBoundedQueue<T>
{
    private readonly T[] _items;

    private int _head;

    private int _count;

    public RingQueue(int capacity)
    {
        if (capacity <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(capacity));
        }

        _items = new T[capacity];
        _head = 0;
        _count = 0;
    }

    public int Count => _count;

    public int Capacity => _items.Length;

    public void Enqueue(T value)
    {
        if (_count == Capacity)
        {
            throw new InvalidOperationException(
                "Queue is full.");
        }

        // Wide intermediate arithmetic avoids
        // overflow when adding two large indexes.
        int tail = (int)(
            ((long)_head + _count) % Capacity
        );

        _items[tail] = value;

        _count++;
    }

    public T Peek()
    {
        if (_count == 0)
        {
            throw new InvalidOperationException(
                "Queue is empty.");
        }

        return _items[_head];
    }

    public T Dequeue()
    {
        T value = Peek();

        _items[_head] = default!;

        _head = (_head + 1) % Capacity;

        _count--;

        return value;
    }
}
```

The implementation uses no built-in queue or stack algorithm.

Its core storage operations are implemented explicitly.

### **9.5 Representation-independent client code**

The following client accepts the stack interface, rather than depending on either backing representation.

```csharp
public static class StackClient
{
    public static void Demonstrate(
        IBoundedStack<int> stack)
    {
        stack.Push(10);
        stack.Push(20);
        stack.Push(30);

        Console.WriteLine(stack.Peek());

        Console.WriteLine(stack.Pop());

        Console.WriteLine(stack.Pop());

        Console.WriteLine(stack.Count);
    }
}
```

Usage:

```csharp
StackClient.Demonstrate(
    new ArrayStack<int>(5));

StackClient.Demonstrate(
    new LinkedStack<int>(5));
```

Both implementations should produce:

```plaintext
30
30
20
1
```

The client code does not change when the internal representation changes.

### **9.6 Deterministic contract validation**

Append the following class to the preceding C# definitions to run a standalone console application.

```csharp
public static class Program
{
    private static void Check(bool condition)
    {
        if (!condition)
            throw new Exception("Contract check failed.");
    }

    private static void ExpectFailure(Action action)
    {
        try
        {
            action();
        }
        catch (InvalidOperationException)
        {
            return;
        }

        throw new Exception(
            "Expected InvalidOperationException.");
    }

    private static void TestStack(
        IBoundedStack<int> stack)
    {
        Check(stack.Count == 0);

        ExpectFailure(() => stack.Pop());

        stack.Push(10);
        stack.Push(20);
        stack.Push(30);

        Check(stack.Count == 3);
        Check(stack.Peek() == 30);
        Check(stack.Count == 3);

        // Full insertion must leave state unchanged.
        ExpectFailure(() => stack.Push(40));

        Check(stack.Count == 3);
        Check(stack.Peek() == 30);

        Check(stack.Pop() == 30);
        Check(stack.Pop() == 20);
        Check(stack.Pop() == 10);

        Check(stack.Count == 0);

        ExpectFailure(() => stack.Peek());
    }

    public static void Main()
    {
        TestStack(new ArrayStack<int>(3));

        TestStack(new LinkedStack<int>(3));

        var queue = new RingQueue<string>(3);

        queue.Enqueue("A");
        queue.Enqueue("B");
        queue.Enqueue("C");

        Check(queue.Dequeue() == "A");

        queue.Enqueue("D");

        Check(queue.Dequeue() == "B");
        Check(queue.Dequeue() == "C");
        Check(queue.Dequeue() == "D");

        Check(queue.Count == 0);

        // Legitimate null elements.
        var nullable = new ArrayStack<string?>(1);

        nullable.Push(null);

        Check(nullable.Count == 1);
        Check(nullable.Pop() is null);
        Check(nullable.Count == 0);

        Console.WriteLine(
            "All ADT software checks passed.");
    }
}
```

**Execution status:** The standalone C# source and its software checks are provided for a modern .NET console application. The available execution environment does not contain the .NET SDK, so actual compilation and execution have not been verified.

## **10 — Implementation from scratch in Python**

### **10.1 Generic behavioral interfaces**

Python supports structural interfaces through `Protocol`.

```python
from typing import Protocol, TypeVar

T = TypeVar("T")


class BoundedStack(Protocol[T]):

    @property
    def count(self) -> int:
        ...

    @property
    def capacity(self) -> int:
        ...

    def push(self, value: T) -> None:
        ...

    def pop(self) -> T:
        ...

    def peek(self) -> T:
        ...


class BoundedQueue(Protocol[T]):

    @property
    def count(self) -> int:
        ...

    @property
    def capacity(self) -> int:
        ...

    def enqueue(self, value: T) -> None:
        ...

    def dequeue(self) -> T:
        ...

    def peek(self) -> T:
        ...
```

Python classes do not need to explicitly inherit from a protocol to satisfy its structural type requirements.

However, structural compatibility alone does not guarantee correct ADT semantics.

### **10.2 Common validation**

```python
def check_capacity(capacity: int) -> None:

    if type(capacity) is not int or capacity <= 0:

        raise ValueError(
            "capacity must be positive"
        )
```

Our Python contract uses:

- `ValueError` for invalid capacity.
- `OverflowError` for insertion into a full structure.
- `IndexError` for removal or peeking from an empty structure.

These exception categories differ from the C# API but represent equivalent abstract failure conditions.

### **10.3 Array stack**

```python
from typing import Generic, cast


class ArrayStack(Generic[T]):

    def __init__(self, capacity: int):

        check_capacity(capacity)

        self._items: list[T | None] = (
            [None] * capacity
        )

        self._count = 0

    @property
    def count(self) -> int:
        return self._count

    @property
    def capacity(self) -> int:
        return len(self._items)

    def push(self, value: T) -> None:

        if self.count == self.capacity:
            raise OverflowError("full")

        self._items[self._count] = value

        self._count += 1

    def peek(self) -> T:

        if not self.count:
            raise IndexError("empty")

        return cast(
            T,
            self._items[self._count - 1]
        )

    def pop(self) -> T:

        value = self.peek()

        self._count -= 1

        self._items[self._count] = None

        return value
```

Although the backing store is a Python list, it is used as a fixed-capacity indexed array. The core stack operations do not use the list's built-in `append()` or `pop()` methods.

### **10.4 Linked stack**

```python
from dataclasses import dataclass


@dataclass(slots=True)
class Node(Generic[T]):

    value: T

    next: "Node[T] | None"


class LinkedStack(Generic[T]):

    def __init__(self, capacity: int):

        check_capacity(capacity)

        self._capacity = capacity

        self._count = 0

        self._head: Node[T] | None = None

    @property
    def count(self) -> int:
        return self._count

    @property
    def capacity(self) -> int:
        return self._capacity

    def push(self, value: T) -> None:

        if self.count == self.capacity:
            raise OverflowError("full")

        self._head = Node(
            value,
            self._head
        )

        self._count += 1

    def peek(self) -> T:

        if self._head is None:
            raise IndexError("empty")

        return self._head.value

    def pop(self) -> T:

        if self._head is None:
            raise IndexError("empty")

        node = self._head

        self._head = node.next

        self._count -= 1

        return node.value
```

Python's underscore-prefixed attributes indicate that they are internal implementation details by convention. Unlike C# private fields, this convention does not strictly prevent external mutation.

### **10.5 Circular queue**

```python
class RingQueue(Generic[T]):

    def __init__(self, capacity: int):

        check_capacity(capacity)

        self._items: list[T | None] = (
            [None] * capacity
        )

        self._head = 0

        self._count = 0

    @property
    def count(self) -> int:
        return self._count

    @property
    def capacity(self) -> int:
        return len(self._items)

    def enqueue(self, value: T) -> None:

        if self.count == self.capacity:
            raise OverflowError("full")

        tail = (
            self._head + self._count
        ) % self.capacity

        self._items[tail] = value

        self._count += 1

    def peek(self) -> T:

        if not self.count:
            raise IndexError("empty")

        return cast(
            T,
            self._items[self._head]
        )

    def dequeue(self) -> T:

        value = self.peek()

        self._items[self._head] = None

        self._head = (
            self._head + 1
        ) % self.capacity

        self._count -= 1

        return value
```

Python's arbitrary-precision integers prevent numeric overflow in the index addition.

### **10.6 Representation-independent client**

```python
def demonstrate(
    stack: BoundedStack[int]
) -> None:

    stack.push(10)
    stack.push(20)
    stack.push(30)

    print(stack.peek())
    print(stack.pop())
    print(stack.pop())
    print(stack.count)


demonstrate(ArrayStack(5))

demonstrate(LinkedStack(5))
```

Expected output for each representation:

```plaintext
30
30
20
1
```

### **10.7 Differential testing of equivalent implementations**

Two stack implementations can be validated by applying identical operation sequences to both and comparing them with an independent reference model.

Python's standard list provides a convenient stack oracle.

```python
import random


def outcome(action):

    try:
        return ("ok", action())

    except (IndexError, OverflowError) as error:

        return (type(error).__name__, None)
```

Generate deterministic command sequences:

```python
rng = random.Random(42)

for capacity in [1, 2, 7, 32]:

    array_stack = ArrayStack(capacity)

    linked_stack = LinkedStack(capacity)

    reference = []

    for _ in range(1000):

        operation = rng.choice(
            ["push", "pop", "peek"]
        )

        value = rng.choice(
            [None, 0, 1, 2, 3]
        )

        if operation == "push":

            if len(reference) == capacity:

                expected = (
                    "OverflowError", None
                )

            else:

                reference.append(value)

                expected = ("ok", None)

            actual_a = outcome(
                lambda: array_stack.push(value)
            )

            actual_b = outcome(
                lambda: linked_stack.push(value)
            )

        else:

            if not reference:

                expected = ("IndexError", None)

            elif operation == "pop":

                expected = (
                    "ok", reference.pop()
                )

            else:

                expected = (
                    "ok", reference[-1]
                )

            actual_a = outcome(
                getattr(array_stack, operation)
            )

            actual_b = outcome(
                getattr(linked_stack, operation)
            )

        assert actual_a == expected

        assert actual_b == expected

        assert array_stack.count == len(reference)

        assert linked_stack.count == len(reference)

        expected_top = (
            ("ok", reference[-1])
            if reference
            else ("IndexError", None)
        )

        assert outcome(array_stack.peek) == expected_top

        assert outcome(linked_stack.peek) == expected_top
```

This validates returned values, count consistency, empty and full-state behavior, and the observable top after each operation.

### **10.8 Queue differential testing**

Python's `collections.deque` provides an independent queue reference.

```python
from collections import deque

for capacity in [1, 2, 7, 32]:

    queue = RingQueue(capacity)

    reference = deque()

    for _ in range(1000):

        operation = rng.choice(
            ["enqueue", "dequeue", "peek"]
        )

        value = rng.choice(
            [None, 0, 1, 2, 3]
        )

        if operation == "enqueue":

            if len(reference) == capacity:

                expected = (
                    "OverflowError", None
                )

            else:

                reference.append(value)

                expected = ("ok", None)

            actual = outcome(
                lambda: queue.enqueue(value)
            )

        else:

            if not reference:

                expected = ("IndexError", None)

            elif operation == "dequeue":

                expected = (
                    "ok", reference.popleft()
                )

            else:

                expected = (
                    "ok", reference[0]
                )

            actual = outcome(
                getattr(queue, operation)
            )

        assert actual == expected

        assert queue.count == len(reference)

        expected_front = (
            ("ok", reference[0])
            if reference
            else ("IndexError", None)
        )

        assert outcome(queue.peek) == expected_front
```

The bounded capacity policy is implemented explicitly around the reference deque.

### **10.9 Actual execution results**

I executed the Python implementations and randomized command-sequence validation during this lesson.

| Software validation                         | Actual result                    |
| ------------------------------------------- | -------------------------------- |
| Array stack versus linked stack versus list | 4,000 randomized commands passed |
| Circular queue versus reference deque       | 4,000 randomized commands passed |
| Invalid capacity validation                 | 9 checks passed                  |
| Explicit circular wraparound fixture        | Passed                           |
| Empty and full operation behavior           | Passed within randomized traces  |
| Null and duplicate elements                 | Included in randomized traces    |
| Runtime                                     | CPython 3.12.16                  |

The stack command sequences were applied to both implementations, producing 8,000 implementation-command executions against the same reference.

These tests provide empirical contract-validation evidence. They are not a substitute for the mathematical correctness proof.

## **11 — Standard library and source-code investigation**

### **11.1 Standard-library ADTs and interfaces**

| ADT              | C# / .NET                           | Python                              |
| ---------------- | ----------------------------------- | ----------------------------------- |
| Sequence         | `IList<T>`, `IReadOnlyList<T>`      | `Sequence[T]`, `MutableSequence[T]` |
| Set              | `ISet<T>`, `HashSet<T>`             | `set`, `collections.abc.Set`        |
| Map              | `IDictionary<K,V>`                  | `dict`, `Mapping`                   |
| Stack            | `Stack<T>`                          | `list` or `deque`                   |
| Queue            | `Queue<T>`                          | `collections.deque`                 |
| Concurrent queue | `ConcurrentQueue<T>`                | `queue.Queue`                       |
| Priority queue   | `PriorityQueue<TElement,TPriority>` | `heapq`                             |

### **11.2 Standard-library stack in C#**

```csharp
var stack = new Stack<int>();

stack.Push(10);
stack.Push(20);
stack.Push(30);

Console.WriteLine(stack.Pop());
```

Expected output:

```plaintext
30
```

The .NET stack is a dynamically sized collection. Its capacity behavior differs from our bounded-stack contract.

Do not substitute it directly for a bounded stack without implementing the required capacity policy.

### **11.3 Standard-library queue in Python**

```python
from collections import deque

queue = deque()

queue.append("A")
queue.append("B")
queue.append("C")

print(queue.popleft())
```

Expected output:

```plaintext
A
```

A particularly important contract difference concerns `maxlen`.

```python
queue = deque(maxlen=2)

queue.append("A")
queue.append("B")
queue.append("C")
```

The bounded deque retains:

```plaintext
["B", "C"]
```

The oldest item is discarded on this append.

By contrast, our bounded queue rejects insertion when full.

Both structures have a capacity limit, but they do not have the same overflow semantics.

### **11.4 Source-code investigation targets**

| Implementation  | Official runtime source location                |
| --------------- | ----------------------------------------------- |
| .NET stack      | `System.Collections.Generic/Stack.cs`           |
| .NET queue      | `System.Collections.Generic/Queue.cs`           |
| .NET interfaces | `System.Private.CoreLib` collections interfaces |
| CPython list    | `Objects/listobject.c`                          |
| CPython deque   | `Modules/_collectionsmodule.c`                  |

Official repositories:

- [.NET Runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)
- [CPython](https://github.com/python/cpython?utm_source=chatgpt.com)

The detailed pinned-runtime implementations were not inspected during this lesson. These paths identify the appropriate source-code investigation targets for future stack, queue and deque lessons.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark objective**

We want to compare the actual execution behavior of:

- A bounded array stack.
- A bounded linked stack.
- A circular queue.

The two stack implementations offer equivalent ADT semantics.

The queue experiment uses an analogous insertion-and-removal workload but produces FIFO rather than LIFO ordering. It is not an interchangeable implementation of the stack ADT.

### **12.2 Benchmark implementation**

```python
import time
import statistics


def workload(collection_type, n):

    collection = collection_type(n)

    if collection_type is RingQueue:
        insert = collection.enqueue
        remove = collection.dequeue

    else:
        insert = collection.push
        remove = collection.pop

    for i in range(n):

        insert(i)

    total = 0

    for _ in range(n):

        total += remove()

    assert collection.count == 0

    assert total == n * (n - 1) // 2


def benchmark(collection_type, n):

    for _ in range(3):

        workload(collection_type, n)

    samples = []

    for _ in range(7):

        start = time.perf_counter_ns()

        workload(collection_type, n)

        samples.append(
            time.perf_counter_ns() - start
        )

    return statistics.median(samples), samples


for n in (1000, 10000, 100000):

    for implementation in (
        ArrayStack,
        LinkedStack,
        RingQueue
    ):

        median, samples = benchmark(
            implementation, n
        )

        print(
            n,
            implementation.__name__,
            median,
            samples
        )
```

The benchmark timing includes:

- Collection construction.
- Insertion of \\(n\\) values.
- Removal of \\(n\\) values.
- Accumulation and result verification.

Therefore, it measures a complete bounded collection lifecycle rather than isolated instruction-level push or pop latency.

### **12.3 Actual benchmark environment**

| Parameter                  | Configuration                                        |
| -------------------------- | ---------------------------------------------------- |
| Runtime                    | CPython 3.12.16                                      |
| Operating system           | Linux                                                |
| Architecture               | x86-64                                               |
| Processor reported by host | AMD EPYC 9V74                                        |
| Workload                   | Insert integers 0 through \\(n-1\\), then remove all |
| Warmups                    | 3 per implementation and size                        |
| Measured samples           | 7 per implementation and size                        |

### **12.4 Actual measured results**

| Elements | Array stack | Linked stack | Circular queue |
| -------- | ----------- | ------------ | -------------- |
| 1,000    | 0.353 ms    | 0.341 ms     | 0.427 ms       |
| 10,000   | 3.337 ms    | 3.931 ms     | 4.562 ms       |
| 100,000  | 34.969 ms   | 44.225 ms    | 47.581 ms      |

Array stack

Linked stack

Circular queue

0 ms15 ms30 ms45 ms60 ms1,00010,000100,000

For the 100,000-element workload, the array-backed stack had a lower measured median than the linked stack.

At 1,000 elements, the linked stack had a slightly lower median.

This illustrates that performance relationships can vary with workload size and measurement variability.

### **12.5 Raw measurement samples**

All times are in nanoseconds.

| Elements | Structure    | Seven measured samples                                               |
| -------- | ------------ | -------------------------------------------------------------------- |
| 1,000    | Array stack  | 685281, 325700, 352681, 323367, 390206, 376546, 321935               |
| 1,000    | Linked stack | 756247, 340853, 356877, 338159, 337498, 347874, 336106               |
| 1,000    | Ring queue   | 440149, 427120, 437786, 425728, 437505, 426550, 426029               |
| 10,000   | Array stack  | 3333622, 3337266, 3358408, 3391477, 3318178, 3299190, 3676167        |
| 10,000   | Linked stack | 3930523, 4087975, 3684449, 3634095, 5368065, 3622488, 4108425        |
| 10,000   | Ring queue   | 4492222, 4931870, 4467615, 4662122, 4562135, 4820687, 4477610        |
| 100,000  | Array stack  | 34431749, 35281544, 35305349, 34657403, 34968703, 35613845, 34407584 |
| 100,000  | Linked stack | 45380012, 44277905, 44085530, 43530552, 44362790, 44224716, 43457293 |
| 100,000  | Ring queue   | 47503407, 47150065, 47580740, 47887384, 50067292, 49138761, 47005982 |

### **12.6 Interpretation of results**

Both stack implementations perform:

\\[ n\text{ pushes}+n\text{ pops} \\]

Therefore, the dominant operation count is:

\\[ 2n \\]

Nevertheless, their measured runtimes differ because of factors potentially including:

- Node allocation.
- Reference manipulation.
- Indexed slot access.
- Memory-management behavior.
- Python attribute and method-call overhead.
- Cache locality.

Individual allocation sizes, cache misses and garbage collection effects were not independently measured. Consequently, these factors are possible explanations, not experimentally isolated causes.

### **12.7 Optimization alternatives**

| Optimization              | Potential benefit                 | Trade-off                         |
| ------------------------- | --------------------------------- | --------------------------------- |
| Preallocated arrays       | Avoid resizing during insertion   | Upfront memory requirement        |
| Geometric resizing        | Flexible capacity                 | Occasional expensive resize       |
| Linked nodes              | Incremental storage allocation    | Per-node allocation overhead      |
| Object pooling            | Reduce some allocation costs      | Ownership and lifetime complexity |
| Circular indexing         | Avoid shifting elements           | Additional index arithmetic       |
| Specialized value storage | Improve locality and memory usage | Less generic implementation       |

Optimization should not change observable ADT behavior unless the interface contract explicitly permits the change.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Behavioral substitutability**

Behavioral substitutability means that one implementation can replace another without violating the expectations established by the interface contract.

This is closely related to the Liskov Substitution Principle.

A replacement implementation should not:

- Require stronger input preconditions than the existing contract.
- Provide weaker successful-result guarantees.
- Introduce incompatible failure semantics.
- Violate required state invariants.
- Break promised ordering or mutation behavior.

Consider:

```csharp
IBoundedStack<int> stack =
    new ArrayStack<int>(10);
```

Replacing the implementation with:

```csharp
IBoundedStack<int> stack =
    new LinkedStack<int>(10);
```

should preserve the specified abstract behavior.

### **13.2 Counterexample: syntactically compatible but behaviorally incorrect**

Suppose a class implements `IBoundedStack<T>` but removes the oldest element.

```plaintext
Push(10)
Push(20)
Push(30)
Pop() → 10
```

It has the required method signatures but violates:

\\[ Pop(Push(S,x)).value=x \\]

Therefore, it is not a valid stack implementation.

### **13.3 Exception contracts and substitutability**

Suppose two queue implementations behave differently when full:

| Implementation | Full insertion behavior                   |
| -------------- | ----------------------------------------- |
| A              | Throw an exception; preserve state        |
| B              | Remove oldest element; insert new element |
| C              | Wait until capacity becomes available     |
| D              | Return an unsuccessful status             |

These represent different behavioral contracts.

They may share similar method names, but a client must not treat them as interchangeable without accounting for their different guarantees.

### **13.4 Minimal interface design**

Prefer exposing only the operations necessary for the abstraction.

For example:

```csharp
public interface IPaymentQueue<T>
{
    void Enqueue(T value);
    T Dequeue();
}
```

Exposing implementation-specific methods such as:

```csharp
T[] GetInternalBuffer();
```

can weaken representation independence.

It may allow clients to:

- Depend on physical storage layout.
- Mutate hidden state.
- Retain references beyond their intended lifetime.
- Violate representation invariants.

### **13.5 Generics and variance**

Generic interfaces allow the same ADT to operate over different element types.

For example:

```csharp
IBoundedStack<int>
IBoundedStack<string>
IBoundedStack<PaymentRequest>
```

A mutable stack both consumes and produces values of type `T`.

Therefore, treating a mutable stack as freely covariant is generally unsafe.

If an `IBoundedStack<Dog>` could be treated as an `IBoundedStack<Animal>`, a caller might push a cat into a structure intended to contain only dogs.

8 In C#, a producer-only interface can instead be covariant where appropriate:

```csharp
public interface IReadableValue<out T>
{
    T Read();
}
```

A consumer-only interface can be contravariant:

```csharp
public interface IWritableValue<in T>
{
    void Write(T value);
}
```

The complete mutable stack interface remains invariant because it uses `T` in both input and output positions.

### **13.6 Mutable versus immutable ADTs**

A mutable stack updates its existing state.

```plaintext
S = [10, 20]

Push(S, 30)

S = [10, 20, 30]
```

An immutable stack produces a new state while preserving the previous state.

```plaintext
S1 = [10, 20]

S2 = Push(S1, 30)

S1 = [10, 20]
S2 = [10, 20, 30]
```

A persistent linked-stack representation can create a new top node while sharing the old immutable node chain.

This differs from copying an entire array or tuple when producing a new version.

### **13.7 Standalone immutable-stack illustration**

```python
from dataclasses import dataclass
from typing import Generic, TypeVar

T = TypeVar("T")


@dataclass(frozen=True, slots=True)
class ImmutableNode(Generic[T]):

    value: T

    next: "ImmutableNode[T] | None" = None


def push_immutable(head, value):

    return ImmutableNode(value, head)


def pop_immutable(head):

    if head is None:
        raise IndexError("empty")

    return head.value, head.next
```

Example:

```python
s1 = push_immutable(None, 10)

s2 = push_immutable(s1, 20)

value, s3 = pop_immutable(s2)
```

Expected semantics:

```plaintext
value = 20
s1 represents [10]
s2 represents [10,20]
s3 represents [10]
```

The `s1` and `s3` references can identify the same immutable node.

This illustrative implementation was not part of the executed benchmark.

### **13.8 Ownership and aliasing**

An immutable data structure is not necessarily deeply immutable.

For example:

```python
payment = {"amount": 100}

stack = ArrayStack(2)

stack.push(payment)

payment["amount"] = 999
```

The stack still contains the same stored object reference, but the object's internal state changed.

Contracts must distinguish between:

- Immutable container structure.
- Immutable element references.
- Deeply immutable elements.
- Copy-on-insertion behavior.
- Ownership transfer.

This distinction matters in banking software where queued instructions or audit records may need to remain stable after submission.

### **13.9 ADT selection matrix**

| Requirement                              | Appropriate abstraction           |
| ---------------------------------------- | --------------------------------- |
| Most recent event processed first        | Stack                             |
| Earliest submitted event processed first | Queue                             |
| Both ends require insertion and removal  | Deque                             |
| Highest-priority eligible task first     | Priority queue                    |
| Unique customer identifiers              | Set                               |
| Account identifier to account record     | Map                               |
| Indexed transaction access               | Sequence                          |
| Persistent historical versions           | Immutable or persistent structure |

The abstraction should be chosen from business semantics before selecting its internal representation.

## **14 — Guided LeetCode solutions**

No LeetCode problems are assigned to this lesson.

Lesson 004 remains within the dedicated fundamentals phase.

Before applying stack and queue patterns to interview problems, we first establish:

- The mathematical ADT.
- Its interface contract.
- Its representation invariant.
- Its abstraction function.
- The correctness of basic operations.
- The trade-offs between alternative representations.

We will return to more advanced stack, queue and deque implementations in Phase 05.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Replace one implementation without changing the client**

The objective is to demonstrate representation independence.

Consider a synthetic application that stores recently completed actions in reverse chronological processing order.

```python
def process_recent_actions(stack):

    stack.push("Validate account")

    stack.push("Validate payment amount")

    stack.push("Prepare settlement request")

    return [
        stack.pop(),
        stack.pop(),
        stack.pop()
    ]
```

Use either implementation:

```python
array_result = process_recent_actions(
    ArrayStack(3)
)

linked_result = process_recent_actions(
    LinkedStack(3)
)
```

Expected result for both:

```plaintext
[
    "Prepare settlement request",
    "Validate payment amount",
    "Validate account"
]
```

The application depends on LIFO semantics, not on the specific memory representation.

The randomized software tests executed earlier establish equivalent behavior across many additional operation sequences.

### **Laboratory 2 — Banking payment-processing queue**

A fictional payment-processing service receives instructions:

| Request | Arrival order | Amount       |
| ------- | ------------- | ------------ |
| P1001   | 1             | 15,000 cents |
| P1002   | 2             | 25,000 cents |
| P1003   | 3             | 10,000 cents |
| P1004   | 4             | 30,000 cents |

For a strict FIFO queue:

```plaintext
Enqueue(P1001)
Enqueue(P1002)
Enqueue(P1003)
Enqueue(P1004)
```

The required dequeue order is:

```plaintext
P1001, P1002, P1003, P1004
```

**Validated payment instructions**

**Bounded FIFO queue**

**Payment-processing worker**

**Processing outcome and durable accounting records**

This architecture is illustrative. The implemented queue is a local, in-memory, single-threaded collection, not a durable or distributed payment queue.

### **Laboratory 3 — Capacity and backpressure**

Suppose a queue has capacity 100,000 and currently contains 90,000 requests.

Then:

\\[ FreeCapacity=100,000-90,000=10,000 \\]

Assume a constant arrival rate \\(\lambda\\) and processing rate \\(\mu\\).

When:

\\[ \lambda>\mu \\]

the queue grows at approximately:

\\[ \lambda-\mu \\]

requests per second.

The estimated time to reach capacity is:

\\[ T\_{full}= \frac{Capacity-Occupancy}{\lambda-\mu} \\]

### **Bounded queue capacity simulator**

Queue capacity

Current occupancy

Arrivals per second

Process rate per second

Current queue utilization

**90.0%**

Free slots

# **10,000**

Net growth per second

# **500**

Estimated time to capacity

# **20 seconds**

Constant-rate fluid approximation. Real queues have bursty arrivals, variable service times and additional resource constraints.

When capacity is reached, the queue's overflow contract becomes a business and system-design decision.

Possible policies include rejection, blocking, backpressure, persistent spillover or dropping selected records. Financial transaction workloads generally require explicit handling that avoids silent loss of accepted instructions.

### **Laboratory 4 — Invariant violation through representation exposure**

Consider an incorrectly designed stack:

```python
class UnsafeStack:

    def __init__(self):

        self.items = []

        self.count = 0

    def push(self, value):

        self.items.append(value)

        self.count += 1
```

A client can mutate its internal collection directly:

```python
stack = UnsafeStack()

stack.push(10)

stack.items.append(999)
```

Now:

```plaintext
Logical count = 1
Actual list length = 2
```

The representation invariant:

\\[ count=Length(items) \\]

is violated.

A later operation could behave incorrectly because different fields no longer describe the same abstract state.

This is an important motivation for encapsulation and controlled mutation.

### **Laboratory 5 — Distinguishing functional and nonfunctional contracts**

Suppose the following two queues preserve FIFO order:

| Requirement              | In-memory circular queue | Durable distributed queue              |
| ------------------------ | ------------------------ | -------------------------------------- |
| FIFO behavior            | Yes, locally             | Depends on ordering scope and protocol |
| Survives process crash   | No                       | Possible with configured durability    |
| Cross-process access     | No                       | Yes                                    |
| Local \\(O(1)\\) dequeue | Under stated assumptions | Not an appropriate complete cost model |
| Retry handling           | Not provided             | May be supported                       |
| Idempotency              | Not provided             | Requires explicit guarantees           |
| Acknowledgment semantics | Not provided             | Protocol-dependent                     |

Even if two systems share an abstract queue-like behavior, they may not satisfy the same durability, delivery, concurrency or performance contracts.

This is especially important when designing banking systems and distributed transaction-processing services.

## **16 — Technical summary, official references and next lesson**

### **16.1 Core concepts**

| Concept                     | Engineering meaning                                        |
| --------------------------- | ---------------------------------------------------------- |
| ADT                         | Mathematical model of data and behavior                    |
| Interface                   | Callable operations exposed to clients                     |
| Abstract state              | Logical representation independent of storage              |
| Concrete representation     | Actual internal fields, arrays and nodes                   |
| Abstraction function        | Mapping from valid concrete state to abstract state        |
| Representation invariant    | Required property of a concrete representation             |
| Precondition                | Requirement for valid successful operation                 |
| Postcondition               | Guarantee after successful operation                       |
| Frame condition             | State that must remain unchanged                           |
| Algebraic specification     | Behavioral laws expressed mathematically                   |
| Encapsulation               | Controlled access to internal state                        |
| Representation independence | Client behavior does not depend on hidden storage          |
| Behavioral substitutability | Replacement preserves the required contract                |
| Structural sharing          | Reusing immutable representation components between states |
| Exception contract          | Defined behavior when operations cannot succeed            |

### **16.2 Complexity summary**

| Data structure                   | Insert               | Remove               | Peek       | Additional storage               |
| -------------------------------- | -------------------- | -------------------- | ---------- | -------------------------------- |
| Bounded array stack              | \\(O(1)\\)           | \\(O(1)\\)           | \\(O(1)\\) | \\(O(C)\\) slots                 |
| Bounded linked stack             | \\(O(1)\\)\*         | \\(O(1)\\)\*         | \\(O(1)\\) | \\(O(n)\\) nodes                 |
| Circular queue                   | \\(O(1)\\)           | \\(O(1)\\)           | \\(O(1)\\) | \\(O(C)\\) slots                 |
| Shifting array queue             | \\(O(1)\\)\*\*       | \\(O(n)\\)           | \\(O(1)\\) | Arrival/storage-policy dependent |
| Dynamically resizing array stack | Amortized \\(O(1)\\) | Typically \\(O(1)\\) | \\(O(1)\\) | Capacity-dependent               |
| Persistent linked stack          | \\(O(1)\\)\*         | \\(O(1)\\)           | \\(O(1)\\) | One new node per push            |

\* Under ordinary unit-cost allocation and reference-manipulation assumptions.

\*\* When sufficient insertion capacity is already available.

### **16.3 Essential engineering principles**

1. Define the abstract behavior before selecting a representation.
2. An interface declaration is not a complete behavioral specification.
3. Use abstraction functions to connect concrete storage with logical state.
4. Preserve representation invariants during every mutating operation.
5. Specify exceptional behavior as carefully as successful behavior.
6. Keep internal storage inaccessible to callers.
7. Distinguish container immutability from deep element immutability.
8. Use generic interfaces to separate element types from storage mechanisms.
9. Validate different implementations against an independent reference model.
10. Use profiling and workload measurements to choose between equivalent representations.

The Python implementations passed 8,000 randomized stack and queue command sequences, including comparison against independent reference models. Their standalone performance experiments were executed and recorded. The C# implementations remain uncompiled in the available environment, and detailed pinned-runtime source inspection was not performed.

### **16.4 Official and academic references**

| Reference                                                                                                                                   | Relevant topics                                  |
| ------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------ |
| [Open Data Structures — Pat Morin](https://opendatastructures.org/?utm_source=chatgpt.com)                                                  | ADTs and concrete data structure implementations |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)  | Abstract data structures and algorithm analysis  |
| [Princeton — Algorithms](https://algs4.cs.princeton.edu/home/?utm_source=chatgpt.com)                                                       | Fundamental stack, queue and collection concepts |
| [Microsoft — C# Interfaces](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/interfaces?utm_source=chatgpt.com)           | Interface design                                 |
| [Microsoft — C# Collections](https://learn.microsoft.com/en-us/dotnet/csharp/programming-guide/concepts/collections?utm_source=chatgpt.com) | Standard collection abstractions                 |
| [Microsoft — Stack of T](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.stack-1?utm_source=chatgpt.com)            | Standard-library stack                           |
| [Microsoft — Queue of T](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.queue-1?utm_source=chatgpt.com)            | Standard-library queue                           |
| [Python — Data Structures](https://docs.python.org/3/tutorial/datastructures.html?utm_source=chatgpt.com)                                   | Lists, stacks, queues, sets and dictionaries     |
| [Python — typing](https://docs.python.org/3/library/typing.html?utm_source=chatgpt.com)                                                     | Protocols and generic type abstractions          |
| [Python — collections](https://docs.python.org/3/library/collections.html?utm_source=chatgpt.com)                                           | Deque and specialized collections                |

## **Next lesson prompt**

## **Lesson 005 — Algorithm Correctness & Invariants**

Start Lesson 005 — Algorithm Correctness & Invariants.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including mathematical correctness, predicates, preconditions, postconditions, partial correctness, total correctness, Hoare logic, Hoare triples, weakest preconditions, frame conditions, loop invariants, representation invariants, abstraction functions, mathematical induction, structural induction, well-ordering principle, well-founded relations, ranking functions, termination proofs, initialization, maintenance, safety and liveness properties, counterexample construction and executable assertions.

Include internal diagrams, mathematical derivations, worked execution traces, formal correctness proofs, standalone C# and Python implementations of minimum-finding algorithms, invariant verification, exhaustive small-state validation, deterministic software tests, boundary-error injection, synthetic banking ledger conservation, performance analysis and practical engineering laboratories.

No cumulative projects, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

Start Lesson 005&#x20;
