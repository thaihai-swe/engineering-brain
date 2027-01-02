# **Lesson 017 — Memory, Values, References & Stack/Heap**

# **Phase 03 — Memory, Data Representation & Language Internals**

# **01 — Learning Objectives and Prerequisites**

Every data structure is ultimately represented by data stored in memory, together with operations that interpret and manipulate that representation.

Before implementing arrays, linked lists, hash tables, trees, graphs and other advanced data structures, we must understand how programming languages represent values, references, objects, memory locations and object lifetimes.

This lesson begins our transition from mathematical algorithm analysis to low-level data structure engineering.

The canonical title, phase and scope have been confirmed against our updated DSA Engineering Master Roadmap, `dsa-engineering-master-roadmap(1).md`, dated December 28, 2026. The lesson covers value/reference semantics, object lifetime, stack frames, managed heap, address offsets, lifetime graphs, identity/equality, ownership and transaction-copying behavior.&#x20;

dsa-engineering-master-roadmap(1).md

dsa-engineering-master-roadmap(1).md



We will retain the established 16-section lesson standard, replacing the former Python implementation section with advanced standalone C# implementations, as requested.&#x20;

dsa-lesson-standard(1).md



## **1.1 Why memory fundamentals matter**

Consider the following two representations of a banking transaction.

```csharp
public struct TransactionValue
{
    public long Id;
    public long AmountCents;
}

public class TransactionObject
{
    public long Id;
    public long AmountCents;
}
```

Both contain the same logical information.

However, their assignment semantics are fundamentally different.

```csharp
var a = new TransactionValue
{
    Id = 101,
    AmountCents = 10000
};

var b = a;

b.AmountCents = 20000;

Console.WriteLine(a.AmountCents); // 10000
Console.WriteLine(b.AmountCents); // 20000
```

Compare this with:

```csharp
var a = new TransactionObject
{
    Id = 101,
    AmountCents = 10000
};

var b = a;

b.AmountCents = 20000;

Console.WriteLine(a.AmountCents); // 20000
Console.WriteLine(b.AmountCents); // 20000
```

The first example copies a value. The second copies a reference to an object.

**Value semantics**

Two independent values.

**Reference semantics**

Two references to one object.

This distinction affects correctness, memory consumption, cache locality, concurrency, algorithm complexity and software architecture.

## **1.2 Learning objectives**

| Domain                  | Technical objectives                                       |
| ----------------------- | ---------------------------------------------------------- |
| Memory fundamentals     | Bits, bytes, addresses, alignment and memory regions       |
| C# type system          | Value types, reference types, structs, classes and records |
| Runtime architecture    | Stack frames, registers, managed heap and GC roots         |
| Parameter passing       | By value, `ref`, `in`, `out`, `ref readonly`               |
| Object semantics        | Identity, equality, aliasing and mutability                |
| Copy semantics          | Shallow copies, deep copies and immutable snapshots        |
| Memory mathematics      | Address calculation, padding and representation costs      |
| Lifetime engineering    | Reachability, ownership, borrowing and escape safety       |
| Performance engineering | Boxing, allocation, copying and cache locality             |
| Modern C#               | `Span<T>`, `Memory<T>`, `ref struct`, `stackalloc`         |
| Enterprise engineering  | Transaction snapshots and mutable-state isolation          |

## **1.3 Direct prerequisites**

| Lesson | Required foundation                                 |
| ------ | --------------------------------------------------- |
| 004    | Abstract data types and interface contracts         |
| 012    | Space complexity and resource accounting            |
| 016    | Benchmarking foundations and complexity experiments |

The following principle is particularly important:

**Value/reference semantics describe how data behaves. Stack/heap placement describes how a runtime stores data. These are different concepts.**

# **02 — Fundamental Concepts and Terminology**

## **2.1 What is memory?**

Memory is an addressable storage system used to hold program instructions and data.

In a simplified byte-addressable machine, memory can be modeled as:

\\[ M:A\rightarrow\\{0,1,\ldots,255\\} \\]

where \\(A\\) is the set of valid byte addresses.

Each address identifies a byte containing eight bits.

### **Illustrative byte-addressable memory**

Illustrative little-endian representation of two 32-bit integers. Addresses are hypothetical.

The type system determines how a sequence of bytes is interpreted.

For example, four bytes could represent a signed integer, an unsigned integer, a floating-point number or part of a larger structure.

## **2.2 Variable, value, location and object**

These terms should not be used interchangeably.

| Concept   | Definition                                                            |
| --------- | --------------------------------------------------------------------- |
| Variable  | A typed storage location in the language's abstract model             |
| Value     | Information represented by a type                                     |
| Address   | Identifier of a memory location                                       |
| Object    | Runtime entity with a type and associated state                       |
| Reference | Managed value identifying an object, or null                          |
| Pointer   | Address-oriented value used in low-level memory access                |
| Alias     | Another access path to the same storage or object                     |
| Lifetime  | Period during which a value, storage location or object remains valid |
| Scope     | Lexical region where a name can be accessed                           |
| Ownership | Responsibility for controlling mutation, resources or lifetime        |

A C# variable does not necessarily occupy a permanent physical memory location. The JIT compiler may store it in a register, optimize it away or move its representation between locations.

## **2.3 C# type classification**

**C# types**

**Value types**

Integral types

Floating-point types

`bool`, `char`, `decimal`

`struct`, `enum`

`Nullable<T>`

`record struct`

**Reference types**

Classes

Arrays

Strings

Interfaces

Delegates

`record class`

C# also supports pointer types and function-pointer types in unsafe contexts. They are outside the primary safe-managed-code scope of this lesson.

## **2.4 Value types**

A value-type variable contains its value directly in the language's storage model.

```csharp
int x = 10;
int y = x;

y = 20;
```

The assignment copies the value of `x` into `y`.

Afterward:

```plaintext
x = 10
y = 20
```

User-defined structs have the same fundamental assignment semantics.

```csharp
public struct Point
{
    public int X;
    public int Y;
}
```

Copying a `Point` copies its fields.

However, if a struct contains reference-type fields, those fields are copied as references. Struct assignment does not recursively clone referenced objects.

## **2.5 Reference types**

A reference-type variable contains a managed reference rather than the complete object state.

```csharp
var x = new List<int> { 10, 20 };
var y = x;

y.Add(30);
```

Both references identify the same list.

```plaintext
x → List [10, 20, 30]
y ────────┘
```

Copying a reference does not copy the underlying object.

## **2.6 The most common misconception**

The following statement is incorrect:

> Structs are always stored on the stack, and classes are always stored on the heap.

The actual distinction is more nuanced.

| Declaration                 | Possible representation                           |
| --------------------------- | ------------------------------------------------- |
| Local `int`                 | Register or stack storage                         |
| Struct field inside a class | Inline within the managed object                  |
| `int[]` elements            | Inline within a managed array                     |
| Local class reference       | Register or stack storage                         |
| Boxed struct                | Value payload inside a managed object             |
| Captured local variable     | May become a field of a compiler-generated object |
| Local optimized away        | No independently materialized storage             |

For example:

```csharp
public class Account
{
    public long Balance;
    public Point Location;
}
```

`Balance` and `Location` are value types, but their fields are stored inline in the `Account` object's representation.

## **2.7 Mutability and immutability**

Mutability determines whether state can change after initialization.

It is independent of value/reference classification.

| Type              | Classification | Typical mutability                  |
| ----------------- | -------------- | ----------------------------------- |
| `int`             | Value          | Variable can be reassigned          |
| Mutable `struct`  | Value          | Fields may be modified              |
| `readonly struct` | Value          | Direct instance fields are readonly |
| `List<T>`         | Reference      | Mutable                             |
| `string`          | Reference      | Immutable                           |
| `record class`    | Reference      | Depends on declaration              |

An immutable reference type can safely share state between consumers when its entire observable state is immutable.

A readonly reference does not automatically make its target immutable.

```csharp
public class Account
{
    public readonly List<long> Transactions = new();
}
```

The field cannot normally be reassigned after construction, but callers can still modify the list.

## **2.8 Identity versus equality**

Identity asks whether two references identify the same object.

Equality asks whether two values or objects are considered equivalent under a defined relation.

```csharp
var a = new string('A', 3);
var b = new string('A', 3);

Console.WriteLine(a == b);                    // True
Console.WriteLine(object.ReferenceEquals(a,b)); // False
```

The strings have equal contents but distinct object identities.

We will formalize this distinction in the next section.

# **03 — Mathematical Foundations**

## **3.1 Memory address calculation**

Consider a contiguous array of \\(n\\) elements, each occupying \\(s\\) bytes.

Let:

- \\(B\\): address of the first element.
- \\(s\\): element stride in bytes.
- \\(i\\): zero-based element index.
- \\(n\\): array length.

The address of element \\(i\\) is:

\\[ \boxed{\operatorname{Address}(A[i])=B+i\times s} \\]

Subject to:

\\[ 0\leq i\<n \\]

This formula is one of the most important mathematical foundations of array-based data structures.

For an array of 32-bit integers:

\\[ s=4 \\]

Suppose:

\\[ B=1000 \\]

Then:

| Element | Address calculation | Address |
| ------- | ------------------- | ------- |
| A[0]    | 1000 + 0 × 4        | 1000    |
| A[1]    | 1000 + 1 × 4        | 1004    |
| A[2]    | 1000 + 2 × 4        | 1008    |
| A[3]    | 1000 + 3 × 4        | 1012    |
| A[4]    | 1000 + 4 × 4        | 1016    |

Unlike a linked list, an array does not need to traverse preceding elements to locate element \\(i\\).

Under the word-RAM model, address calculation requires constant-time arithmetic.

\\[ T\_{\text{array access}}(n)=\Theta(1) \\]

## **3.2 Interactive memory address simulator**

### **Contiguous memory address calculator**

Element representation

byteshortintlong16B struct

Hypothetical base address

Element index

3

\\[ 1000+3\times4=1012 \\]

Byte offset

# **12 bytes**

Element address

# **1012**

Abstract memory model. Managed object addresses are not guaranteed to remain fixed.

## **3.3 Multidimensional array addressing**

For a rectangular row-major matrix with \\(R\\) rows and \\(C\\) columns:

\\[ 0\leq r\<R,\qquad 0\leq c\<C \\]

The linear index is:

\\[ i=rC+c \\]

Therefore:

\\[ \operatorname{Address}(A[r,c]) =B+(rC+c)s \\]

Consider:

```csharp
int[,] matrix =
{
    { 10, 20, 30 },
    { 40, 50, 60 },
    { 70, 80, 90 }
};
```

The logical element layout is:

Rows are represented consecutively in the rectangular array's element storage.

For element `matrix[2,1]`:

\\[ i=2(3)+1=7 \\]

If \\(B=1000\\) and \\(s=4\\):

\\[ \operatorname{Address}=1000+7(4)=1028 \\]

A jagged array, `int[][]`, has a different representation: the outer array contains references to separate inner arrays. A single rectangular address formula does not describe all its elements.

## **3.4 Memory alignment**

Processors and runtimes commonly align data according to representation-specific boundaries.

An address \\(a\\) is aligned to \\(k\\) bytes when:

\\[ a\bmod k=0 \\]

The next aligned address at or above \\(a\\) is:

\\[ \operatorname{AlignUp}(a,k) =k\left\lceil\frac ak\right\rceil \\]

For power-of-two alignment, an equivalent integer expression is:

\\[ \operatorname{AlignUp}(a,k) =(a+k-1)\mathbin{\\&}\sim(k-1) \\]

This bitwise formula requires appropriate integer-width and overflow assumptions.

For example:

\\[ \operatorname{AlignUp}(13,8)=16 \\]

The required padding is:

\\[ 16-13=3\text{ bytes} \\]

## **3.5 Struct padding**

Consider two sequential-layout structures.

```csharp
[StructLayout(LayoutKind.Sequential)]
public struct LayoutA
{
    public byte Status;
    public long Amount;
    public byte Currency;
}

[StructLayout(LayoutKind.Sequential)]
public struct LayoutB
{
    public long Amount;
    public byte Status;
    public byte Currency;
}
```

Under an illustrative layout model with eight-byte alignment for `long`:

**Layout A — 24 bytes**

**Layout B — 16 bytes**

Amount

Status

Currency

Padding

Illustrative layout, not a universal C# guarantee.

The logical field payload is identical:

\\[ 1+8+1=10\text{ bytes} \\]

But the illustrative physical sizes differ.

For one million elements:

\\[ M_A=24,000,000\text{ bytes} \\]

\\[ M_B=16,000,000\text{ bytes} \\]

The difference is:

\\[ 8,000,000\text{ bytes} \\]

or approximately 7.63 MiB.

Field ordering can therefore materially affect memory consumption in large arrays of structures.

Always measure the actual target runtime before relying on a particular layout.

## **3.6 General structure-layout model**

For fields \\(f_1,\ldots,f_m\\), let:

- \\(s_i\\): size of field \\(i\\).
- \\(a_i\\): alignment requirement of field \\(i\\).
- \\(o_i\\): offset of field \\(i\\).

A simplified sequential-layout recurrence is:

\\[ o_1=0 \\]

\\[ o_i=\operatorname{AlignUp} (o\_{i-1}+s\_{i-1},a_i) \\]

The final structure size is approximately:

\\[ S=\operatorname{AlignUp}(o_m+s_m,A) \\]

where \\(A\\) is the effective structure alignment.

This model is useful for understanding padding, but explicit packing, automatic layout and runtime-specific rules may change the result.

## **3.7 Object identity as an equivalence relation**

Let \\(O\\) denote a set of object instances.

Define identity:

\\[ a\equiv\_{\mathrm{id}}b \iff a\text{ and }b\text{ identify the same object} \\]

Identity is reflexive, symmetric and transitive.

For value-based equality, define an abstraction function:

\\[ \phi:O\rightarrow V \\]

where \\(V\\) represents the logical values of objects.

Then:

\\[ a\equiv\_{\mathrm{value}}b \iff \phi(a)=\phi(b) \\]

For example:

\\[ \phi(t)=(t.Id,t.AmountCents) \\]

Two separate transaction objects can satisfy:

\\[ a\equiv\_{\mathrm{value}}b \\]

while:

\\[ a\not\equiv\_{\mathrm{id}}b \\]

A well-designed equality implementation should behave as an equivalence relation over its intended domain.

## **3.8 Aliasing as a reference mapping**

Let:

- \\(L\\): set of reference-containing locations.
- \\(O\\): set of object identities.
- \\(\bot\\): null reference.

Define:

\\[ \rho:L\rightarrow O\cup\\{\bot\\} \\]

Two locations alias the same non-null object when:

\\[ \rho(l_1)=\rho(l_2)\neq\bot \\]

Reference assignment:

```csharp
b = a;
```

changes the mapping:

\\[ \rho(b)\leftarrow\rho(a) \\]

It does not duplicate the object.

Mutation through either reference affects the same underlying state.

## **3.9 Lifetime graphs and reachability**

Model the managed object graph as:

\\[ G=(V,E) \\]

where:

- \\(V\\): allocated managed objects.
- \\(E\\): strong references between objects.
- \\(R\\): root references into the graph.

An object is strongly reachable when a path exists from a root to that object.

\\[ \operatorname{Live}(G,R)= \\{v\in V:\exists r\in R,\ r\leadsto v\\} \\]

Objects outside the reachable set may become eligible for garbage collection, subject to runtime mechanisms such as finalization and special reference handling.

Objects D and E reference each other, but neither is reachable from a root.

A tracing garbage collector can reclaim unreachable cycles. Reference counting alone would require additional mechanisms to handle such cycles.

We will investigate actual garbage-collection algorithms in Lesson 019.

# **04 — Internal Architecture and Memory Layout**

## **4.1 Virtual address space**

A running application operates within a virtual address space managed by the operating system and hardware memory-management mechanisms.

A conceptual .NET process contains:

**Executable code and runtime libraries**

Native instructions, compiled methods and metadata

**Mapped memory regions**

Shared libraries, files and runtime mappings

**Managed heap**

Managed objects, arrays and boxed values

**Native allocations**

Unmanaged buffers and runtime structures

**Thread stacks**

Call frames, spilled registers and local storage

Logical regions only. Actual ordering, addresses and sizes vary by operating system and runtime.

Virtual addresses are translated into physical-memory mappings using hardware and operating-system mechanisms.

An address in a process is not necessarily a direct physical RAM address.

## **4.2 Stack frames**

Each thread has an associated execution stack.

When a method is called, its execution may require a stack frame containing:

- Return-address information.
- Saved registers.
- Local variables not retained in registers.
- Spilled temporary values.
- Arguments or argument-related storage.
- Runtime bookkeeping and alignment padding.

The exact layout depends on the architecture, calling convention, JIT compiler and optimizations.

Consider:

```csharp
static long Calculate(long amount)
{
    long fee = CalculateFee(amount);
    return amount - fee;
}

static long CalculateFee(long amount)
{
    return amount / 100;
}
```

During the execution of `CalculateFee`, the conceptual call stack is:

Most recent active call

**CalculateFee frame**

amount = 10000

Return information

**Calculate frame**

amount = 10000

fee = pending

**Main frame**

Transaction processing

Oldest illustrated call

The JIT may inline `CalculateFee`, eliminating its independent physical stack frame.

The diagram represents the logical execution model, not guaranteed machine-level storage.

## **4.3 Stack pointer and frame pointer**

On common processor architectures, a stack pointer register identifies the current stack position.

A frame pointer, when used, provides a stable reference for accessing frame-related storage.

For x86-64, familiar registers include:

| Register | Conventional purpose                 |
| -------- | ------------------------------------ |
| `RSP`    | Stack pointer                        |
| `RBP`    | Optional frame pointer               |
| `RIP`    | Instruction pointer                  |
| `RAX`    | Common integer return-value register |

The exact argument-passing registers differ between Windows x64 and System V AMD64 calling conventions.

Optimized code can omit a dedicated frame pointer and keep local values entirely in registers.

## **4.4 Stack allocation and deallocation**

A simplified stack allocator can reserve storage by adjusting a stack pointer.

For a downward-growing stack:

\\[ SP\_{\mathrm{new}}=SP\_{\mathrm{old}}-F \\]

where \\(F\\) is the reserved frame size.

When the frame is released:

\\[ SP\_{\mathrm{restored}}=SP\_{\mathrm{new}}+F \\]

This is why stack allocation can be inexpensive.

However, real method execution may involve stack probing, register saves, initialization, exception-unwinding metadata and other costs.

## **4.5 Recursive stack growth**

Consider:

```csharp
static long Sum(int[] data, int index)
{
    if (index == data.Length)
        return 0;

    return data[index] + Sum(data, index + 1);
}
```

The recursive depth is:

\\[ D(n)=n+1 \\]

If each frame requires approximately \\(F\\) bytes:

\\[ M\_{\mathrm{stack}}(n)\approx(n+1)F \\]

Assuming an illustrative frame size of 64 bytes:

| Recursive depth | Modeled frame storage |
| --------------- | --------------------- |
| 100             | 6.25 KiB              |
| 1,000           | 62.5 KiB              |
| 10,000          | 625 KiB               |
| 100,000         | 6.10 MiB              |

These values are analytical examples, not measured .NET frame sizes.

C# does not guarantee tail-call elimination. Deep recursion can cause stack overflow even when the managed heap has substantial free memory.

## **4.6 Managed heap object representation**

A typical CoreCLR managed object includes runtime metadata and instance fields.

An illustrative 64-bit object layout is:

Conceptual CoreCLR layout for an object containing two long fields. Exact offsets and header details are implementation-specific.

Runtime metadata supports operations such as:

- Runtime type identification.
- Method dispatch.
- Garbage-collector object scanning.
- Synchronization.
- Identity-related operations.

The method table is generally shared type metadata, not a separate full copy embedded in every instance.

## **4.7 Struct arrays versus class arrays**

Consider:

```csharp
TransactionValue[] values =
    new TransactionValue[4];

TransactionObject[] objects =
    new TransactionObject[4];
```

The struct array contains four inline values.

The class array initially contains four null references. It does not automatically construct four transaction objects.

**Array of structs**

Element payloads are stored inline.

**Array of class references after object initialization**

References are contiguous; target objects need not be.

This difference becomes especially important for data structures containing millions of small records.

## **4.8 Memory-cost model**

Assume an illustrative 64-bit CoreCLR layout:

| Quantity                            | Assumed size |
| ----------------------------------- | ------------ |
| Managed reference                   | 8 bytes      |
| Transaction struct                  | 16 bytes     |
| Transaction object including header | 32 bytes     |
| Single-dimensional array overhead   | 24 bytes     |

For \\(n\\) independent transactions:

\\[ M\_{\mathrm{struct}}(n)\approx24+16n \\]

\\[ M\_{\mathrm{class}}(n)\approx24+8n+32n \\]

\\[ M\_{\mathrm{class}}(n)\approx24+40n \\]

### **Struct versus class memory model**

Transaction count

1,000,000

Struct array

15.26 MiB

Class array + independent objects

38.15 MiB

Modeled memory saved

# **22.89 MiB**

Reduction

# **60.0%**

Analytical estimate excluding GC bookkeeping, fragmentation, allocator slack and additional referenced objects.

Both representations require:

\\[ \Theta(n) \\]

space, but their constant factors differ substantially.

## **4.9 Managed references and object relocation**

A managed reference should not be treated as a permanently stable numerical address.

A compacting garbage collector can relocate an object and update references to it.

```plaintext
Before compaction:

Reference A ──────► Object at location X

After compaction:

Reference A ──────► Object at location Y
```

The object's logical identity remains unchanged.

This is an important separation:

\\[ \text{Object identity}\neq \text{Permanent physical address} \\]

Pinning can prevent relocation during a specified interval, but unnecessary pinning can interfere with heap compaction.

# **05 — Execution Mechanics and Parameter Passing**

## **5.1 Pass-by-value semantics**

C# passes ordinary arguments by value unless a by-reference parameter modifier is used.

For a value type, the copied argument is the value.

For a reference type, the copied argument is the reference.

```csharp
static void Change(int number)
{
    number = 200;
}

int value = 100;

Change(value);

Console.WriteLine(value); // 100
```

The method modifies its own parameter, not the caller's variable.

## **5.2 Passing a reference type by value**

```csharp
public class Account
{
    public long Balance;
}

static void Debit(Account account)
{
    account.Balance -= 100;
}
```

Invocation:

```csharp
var account = new Account
{
    Balance = 1000
};

Debit(account);

Console.WriteLine(account.Balance); // 900
```

The method receives a copied reference, but that reference identifies the caller's object.

## **5.3 Reassigning a reference parameter**

```csharp
static void Replace(Account account)
{
    account = new Account
    {
        Balance = 5000
    };
}
```

Invocation:

```csharp
var account = new Account
{
    Balance = 1000
};

Replace(account);

Console.WriteLine(account.Balance); // 1000
```

The method reassigns its local reference parameter.

The caller's reference variable remains unchanged.

### **Reference parameter reassignment**

## **5.4 The&#x20;**`ref`**&#x20;modifier**

A `ref` parameter aliases the caller's variable.

```csharp
static void Change(ref int number)
{
    number = 200;
}

int value = 100;

Change(ref value);

Console.WriteLine(value); // 200
```

For a reference-type variable:

```csharp
static void Replace(ref Account account)
{
    account = new Account
    {
        Balance = 5000
    };
}
```

Now the method can replace the reference stored in the caller's variable.

This introduces two distinct levels of indirection:

```plaintext
ref parameter
      │
      ▼
Caller reference variable
      │
      ▼
Managed object
```

## **5.5 Parameter-passing comparison**

| Parameter form         | Semantics                                                   | Can assign caller's variable? |
| ---------------------- | ----------------------------------------------------------- | ----------------------------- |
| `T value`              | Copies value or reference                                   | No                            |
| `ref T value`          | Read/write alias to variable                                | Yes                           |
| `in T value`           | Readonly by-reference parameter, potentially to a temporary | No                            |
| `out T value`          | Output alias requiring assignment                           | Yes                           |
| `ref readonly T value` | Readonly reference parameter                                | No                            |

A readonly reference to a mutable class object does not make the object itself immutable.

## **5.6 Interactive aliasing simulator**

### **Assignment and mutation simulator**

Representation

Struct — copy the value

Class — copy the reference

Ref local — alias the variable

Operation through b

Mutate fieldAssign new value/object

var a = new Account(100);\
var b = a;\
b.Amount = 200;

a.Amount

# **200**

b.Amount

# **200**

Both references identify the same mutable object.

## **5.7 Ref locals and ref returns**

C# permits safe aliases to eligible storage locations.

```csharp
int[] balances = { 100, 200, 300 };

ref int balance = ref balances[1];

balance += 50;

Console.WriteLine(balances[1]); // 250
```

A method can return a reference to an array element:

```csharp
static ref int GetElement(int[] data, int index)
{
    return ref data[index];
}
```

Invocation:

```csharp
int[] data = { 10, 20, 30 };

ref int element = ref GetElement(data, 1);

element = 99;
```

The array becomes:

```plaintext
[10, 99, 30]
```

This avoids copying the element and enables direct mutation.

The compiler enforces reference-escape restrictions to prevent many forms of dangling references.

## **5.8 The&#x20;**`in`**&#x20;modifier and defensive copies**

Passing a large struct using `in` can avoid copying its entire payload at the method boundary.

```csharp
static long ReadAmount(in TransactionValue value)
{
    return value.AmountCents;
}
```

However, calling a non-readonly instance method on a readonly struct receiver can require a defensive copy.

```csharp
public struct Counter
{
    public int Value;

    public int Increment()
    {
        return ++Value;
    }
}

static int Inspect(in Counter counter)
{
    return counter.Increment();
}
```

The compiler must preserve the readonly contract of the receiver. Mutation performed by `Increment` affects a defensive copy rather than the original struct.

For immutable data structures, prefer appropriately designed `readonly struct` types and readonly instance members.

Do not assume `in` is always faster. Measure copying, indirection and defensive-copy behavior on the target runtime.

# **06 — Step-by-Step Worked Examples**

## **6.1 Struct containing a reference**

Consider:

```csharp
public struct Transaction
{
    public long Id;
    public List<string> Tags;
}
```

Initialization:

```csharp
var a = new Transaction
{
    Id = 101,
    Tags = new List<string> { "NEW" }
};

var b = a;
```

At this point:

- `a.Id` and `b.Id` are independent fields.
- `a.Tags` and `b.Tags` identify the same list.

Execute:

```csharp
b.Id = 202;
b.Tags.Add("REVIEW");
```

Expected state:

| Expression                        | Result |
| --------------------------------- | ------ |
| `a.Id`                            | 101    |
| `b.Id`                            | 202    |
| `a.Tags.Count`                    | 2      |
| `b.Tags.Count`                    | 2      |
| `ReferenceEquals(a.Tags, b.Tags)` | True   |

This is a counterexample to the incorrect claim that struct assignment always produces a completely independent object graph.

## **6.2 Shallow copying an array**

```csharp
Account[] original =
{
    new Account { Balance = 100 },
    new Account { Balance = 200 }
};

Account[] copy = (Account[])original.Clone();

copy[0].Balance = 999;
```

The arrays are distinct objects.

Their elements still reference the same account objects.

```plaintext
original ──► Array A ──┬──► Account X
                       └──► Account Y

copy ──────► Array B ──┬──► Account X
                       └──► Account Y
```

Therefore:

```csharp
Console.WriteLine(original[0].Balance); // 999
```

Array cloning is shallow with respect to referenced objects.

For an array of primitive values, copying the array is sufficient to isolate those element values.

## **6.3 Deep copying**

A deep copy duplicates the relevant mutable object graph according to a specified copying policy.

```csharp
Account[] copy = new Account[original.Length];

for (int i = 0; i < original.Length; i++)
{
    copy[i] = new Account
    {
        Balance = original[i].Balance
    };
}
```

Now mutation of a copied account does not modify the corresponding original account.

However, this simple implementation does not preserve aliasing relationships if multiple original elements reference the same account.

For arbitrary object graphs, a correct deep-copy algorithm must explicitly decide whether to preserve shared references and cycles.

## **6.4 Deep copy with shared references**

Suppose:

```plaintext
Original A ──► B
           └─► B
```

A topology-preserving clone should produce:

```plaintext
Copied A' ──► B'
           └─► B'
```

A naive recursive copy may incorrectly produce:

```plaintext
Copied A' ──► B1'
           └─► B2'
```

Although the immediate field values may be equal, the sharing relationship has changed.

This matters when object identity is part of the domain contract.

## **6.5 Deep copy with cycles**

Consider:

```plaintext
A ──► B ──► C
▲           │
└───────────┘
```

A naive recursive algorithm:

```plaintext
Clone A
  Clone B
    Clone C
      Clone A
        Clone B
          ...
```

does not terminate.

The correct graph-copying strategy uses a memoization map:

\\[ f:V\_{\mathrm{original}}\rightarrow V\_{\mathrm{copy}} \\]

An object is registered in the map before its outgoing references are traversed.

This simultaneously prevents infinite recursion and preserves aliasing.

## **6.6 Default values and invalid states**

Every ordinary struct has a default value obtained by default-initializing its fields.

```csharp
public readonly record struct Money(
    long AmountCents,
    string Currency);
```

Despite the non-nullable annotation:

```csharp
Money money = default;
```

The default value can contain a null currency.

Nullable reference annotations provide compile-time analysis, not an absolute runtime guarantee.

This creates an important design requirement for value-type ADTs:

**Either the default value must be valid, or every operation that depends on validity must explicitly account for the default state.**

# **07 — Correctness Proofs and Representation Invariants**

## **7.1 Formal copy contract**

Let \\(G=(V,E)\\) be a finite directed object graph reachable from a root \\(r\\).

A topology-preserving deep copy constructs:

\\[ G'=(V',E') \\]

and a bijection:

\\[ f:V\rightarrow V' \\]

The required properties are:

**Identity isolation**

\\[ V\cap V'=\varnothing \\]

**Payload preservation**

\\[ \operatorname{Payload}(v) = \operatorname{Payload}(f(v)) \\]

**Edge preservation**

\\[ (u,v)\in E \iff (f(u),f(v))\in E' \\]

**Root preservation**

\\[ r'=f(r) \\]

For ordered reference fields or collections, the corresponding edge positions must also be preserved.

## **7.2 Iterative graph-copy algorithm**

```plaintext
DEEP-COPY(root):

    if root is null:
        return null

    create empty map
    create empty work queue

    map[root] = new node with copied payload
    enqueue root

    while queue is not empty:

        original = dequeue
        clone = map[original]

        for each outgoing reference target:

            if target is not in map:
                map[target] = new node
                enqueue target

            append map[target] to clone's references

    return map[root]
```

## **7.3 Loop invariant**

At the beginning of each outer-loop iteration:

1. Every discovered original object has exactly one corresponding clone.
2. Every clone has the same logical payload as its original.
3. Every fully processed object's outgoing references have been reproduced in the correct order.
4. Every discovered but unprocessed object is present in the work queue.
5. No cloned outgoing reference points to an original object.

### **Initialization**

Only the root is discovered.

A fresh clone is created and the original root is placed in the queue.

All invariant conditions hold.

### **Maintenance**

When an original node is dequeued, each outgoing reference is examined.

If the target is already discovered, its existing clone is reused.

Otherwise, exactly one fresh clone is created and the target is enqueued.

The copied edge therefore points to the unique corresponding cloned target.

The invariant is preserved.

### **Termination**

Each original object is enqueued at most once.

Since the reachable graph is finite:

\\[ \text{Number of enqueue operations}\leq |V| \\]

Each iteration removes one queued object.

Therefore, the algorithm terminates.

When the queue becomes empty, every reachable discovered node has been fully processed. Any reachable undiscovered node would imply an unprocessed edge from a discovered predecessor, contradicting the invariant.

Consequently, all reachable objects and edges have been copied.

## **7.4 Mutation-isolation proof**

Suppose an original graph and its clone satisfy:

\\[ V\cap V'=\varnothing \\]

and no mutable references are shared across the two graphs.

A mutation operation restricted to nodes in \\(V'\\) cannot modify a node in \\(V\\).

Therefore:

\\[ \operatorname{Mutate}(G') \implies G\text{ remains unchanged} \\]

This result requires the entire relevant mutable state to be isolated.

It does not apply if both graphs still reference an external mutable service, shared buffer or static state.

Immutable values such as strings can be shared safely under the copying contract.

## **7.5 Equality and hashing invariant**

Hash-based data structures require:

\\[ a.Equals(b) \implies a.GetHashCode()=b.GetHashCode() \\]

The converse is not required.

Hash collisions are allowed.

A second requirement is that equality-relevant state must remain stable while an object is stored as a key.

Consider:

```csharp
public record AccountKey
{
    public long Id { get; set; }
}
```

If the key is inserted into a dictionary and its `Id` is subsequently modified, the key's hash code may change.

The dictionary may then search a different bucket from the one used during insertion.

The representation invariant is broken from the caller's perspective.

Immutable keys are therefore generally preferable.

# **08 — Time and Space Complexity**

## **8.1 Value copying versus reference copying**

Let \\(s\\) be the size of a value representation and \\(w\\) the size of a machine word.

Under a simplified word-copy model:

\\[ T\_{\mathrm{value-copy}}(s) = \Theta\left(\left\lceil\frac{s}{w}\right\rceil\right) \\]

Reference copying requires copying a fixed-width managed reference:

\\[ T\_{\mathrm{reference-copy}}=\Theta(1) \\]

For a fixed struct type, \\(s\\) is constant with respect to the number of elements \\(n\\).

Consequently, both operations can be described as constant-time with respect to \\(n\\).

The parameterization matters.

| Operation                                     | Complexity                                  |
| --------------------------------------------- | ------------------------------------------- |
| Copy an `int`                                 | \\(\Theta(1)\\)                             |
| Copy a fixed-size struct                      | \\(\Theta(1)\\) relative to collection size |
| Copy a value of variable modeled size \\(s\\) | \\(\Theta(s)\\) byte-copy model             |
| Copy a managed reference                      | \\(\Theta(1)\\)                             |
| Copy an array reference                       | \\(\Theta(1)\\)                             |
| Clone an array of \\(n\\) elements            | \\(\Theta(n)\\) for fixed-size elements     |

## **8.2 Shallow copy versus deep copy**

Let:

- \\(V\\): number of reachable objects.
- \\(E\\): number of outgoing reference occurrences.
- \\(P\\): total payload size copied.

A topology-preserving deep copy using expected constant-time hash-map operations has:

\\[ E[T]=\Theta(V+E+P) \\]

under a compatible unit-cost payload model.

If every node has fixed-size payload:

\\[ E[T]=\Theta(V+E) \\]

Auxiliary space:

\\[ S\_{\mathrm{aux}}=O(V) \\]

for the memoization map and queue.

Output space:

\\[ S\_{\mathrm{output}}=\Theta(V+E+P) \\]

A recursive implementation additionally requires:

\\[ O(D) \\]

call-stack space, where \\(D\\) is the maximum recursive traversal depth.

The iterative version avoids input-dependent recursive stack growth.

## **8.3 Ownership and copying trade-offs**

| Strategy                    | Creation cost                       | Mutation isolation          |
| --------------------------- | ----------------------------------- | --------------------------- |
| Reference assignment        | \\(\Theta(1)\\)                     | None                        |
| Fixed-size immutable value  | \\(\Theta(1)\\)                     | Direct fields               |
| Shallow array copy          | \\(\Theta(n)\\)                     | Array slots only            |
| Full graph copy             | Expected \\(\Theta(V+E+P)\\)        | Relevant mutable graph      |
| Immutable shared graph      | Potentially \\(\Theta(1)\\) sharing | Safe if truly immutable     |
| Persistent structure update | Structure-dependent                 | Preserves previous versions |

Persistent data structures will be investigated later in our roadmap.

## **8.4 Memory traffic**

Copying \\(n\\) elements of size \\(s\\) requires copying approximately:

\\[ B=ns \\]

bytes of payload.

An idealized read-plus-write traffic model is:

\\[ B\_{\mathrm{traffic}}\approx2ns \\]

If effective memory bandwidth is \\(W\\):

\\[ T\_{\mathrm{copy}}\gtrsim\frac{2ns}{W} \\]

This is only a simplified bandwidth model.

Cache residency, write allocation, non-temporal stores, vectorization and memory-controller behavior can change the actual traffic.

# **09 — Standalone C# Implementation from Scratch**

We will implement a complete memory-semantics laboratory demonstrating:

- Value copying.
- Reference copying.
- Structs containing references.
- Pass-by-value and pass-by-reference.
- Record equality.
- Boxing.
- Ref locals and returns.
- Array copying.
- Topology-preserving graph cloning.
- Deterministic software validation.

Target .NET 8 or later.

## **9.1 Complete&#x20;**`Program.cs`

```csharp
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public struct TransactionValue
{
    public long Id;
    public long AmountCents;
}

public sealed class TransactionObject
{
    public long Id;
    public long AmountCents;
}

public struct TaggedTransaction
{
    public long Id;
    public List<string> Tags;
}

public readonly record struct Money(
    long AmountCents,
    int CurrencyCode);

public sealed record TransactionRecord(
    long Id,
    long AmountCents);

public sealed class GraphNode
{
    public int Id { get; }

    public long AmountCents { get; set; }

    public List<GraphNode> Links { get; } = new();

    public GraphNode(int id, long amountCents)
    {
        Id = id;
        AmountCents = amountCents;
    }
}

public static class GraphCopy
{
    public static GraphNode? Clone(GraphNode? root)
    {
        if (root is null)
            return null;

        var copies =
            new Dictionary<GraphNode, GraphNode>(
                ReferenceEqualityComparer.Instance);

        var pending = new Queue<GraphNode>();

        copies.Add(root, CreateNode(root));
        pending.Enqueue(root);

        while (pending.Count > 0)
        {
            GraphNode original = pending.Dequeue();
            GraphNode clone = copies[original];

            foreach (GraphNode target in original.Links)
            {
                ArgumentNullException.ThrowIfNull(target);

                if (!copies.TryGetValue(
                    target, out GraphNode? targetClone))
                {
                    targetClone = CreateNode(target);

                    copies.Add(target, targetClone);
                    pending.Enqueue(target);
                }

                clone.Links.Add(targetClone);
            }
        }

        return copies[root];
    }

    private static GraphNode CreateNode(GraphNode source)
    {
        return new GraphNode(
            source.Id,
            source.AmountCents);
    }
}

public static class Program
{
    private static int _checks;

    public static void Main()
    {
        Console.WriteLine(
            RuntimeInformation.FrameworkDescription);

        Console.WriteLine(
            RuntimeInformation.ProcessArchitecture);

        TestValueCopy();
        TestReferenceCopy();
        TestStructWithReference();
        TestParameterPassing();
        TestEquality();
        TestBoxing();
        TestRefReturn();
        TestArrayClone();
        TestGraphClone();
        TestRandomGraphs();

        Console.WriteLine(
            $"Completed {_checks} software checks.");
    }

    private static void Require(
        bool condition, string message)
    {
        _checks++;

        if (!condition)
            throw new InvalidOperationException(message);
    }

    private static void TestValueCopy()
    {
        var a = new TransactionValue
        {
            Id = 101,
            AmountCents = 10000
        };

        var b = a;

        b.AmountCents = 20000;

        Require(
            a.AmountCents == 10000,
            "Original struct changed.");

        Require(
            b.AmountCents == 20000,
            "Copied struct not updated.");
    }

    private static void TestReferenceCopy()
    {
        var a = new TransactionObject
        {
            Id = 101,
            AmountCents = 10000
        };

        var b = a;

        b.AmountCents = 20000;

        Require(
            ReferenceEquals(a, b),
            "References should identify one object.");

        Require(
            a.AmountCents == 20000,
            "Shared mutation was not visible.");

        b = new TransactionObject
        {
            Id = 202,
            AmountCents = 30000
        };

        Require(
            !ReferenceEquals(a, b),
            "Reference replacement failed.");

        Require(
            a.Id == 101,
            "Original reference changed.");
    }

    private static void TestStructWithReference()
    {
        var a = new TaggedTransaction
        {
            Id = 101,
            Tags = new List<string> { "NEW" }
        };

        var b = a;

        b.Id = 202;
        b.Tags.Add("REVIEW");

        Require(a.Id == 101, "Id was not isolated.");

        Require(
            ReferenceEquals(a.Tags, b.Tags),
            "Nested reference was not shared.");

        Require(
            a.Tags.Count == 2,
            "Shared list mutation missing.");

        b.Tags = new List<string>(a.Tags);
        b.Tags.Add("APPROVED");

        Require(
            a.Tags.Count == 2,
            "Copied list was not isolated.");

        Require(
            b.Tags.Count == 3,
            "Copied list has incorrect size.");
    }

    private static void ChangeValue(
        TransactionValue value)
    {
        value.AmountCents = 999;
    }

    private static void ChangeValueByRef(
        ref TransactionValue value)
    {
        value.AmountCents = 999;
    }

    private static void ReplaceObject(
        TransactionObject value)
    {
        value = new TransactionObject
        {
            AmountCents = 888
        };
    }

    private static void ReplaceObjectByRef(
        ref TransactionObject value)
    {
        value = new TransactionObject
        {
            AmountCents = 888
        };
    }

    private static void TestParameterPassing()
    {
        var value = new TransactionValue
        {
            AmountCents = 100
        };

        ChangeValue(value);

        Require(
            value.AmountCents == 100,
            "By-value parameter modified caller.");

        ChangeValueByRef(ref value);

        Require(
            value.AmountCents == 999,
            "Ref parameter failed.");

        var obj = new TransactionObject
        {
            AmountCents = 100
        };

        ReplaceObject(obj);

        Require(
            obj.AmountCents == 100,
            "By-value reference replaced caller.");

        ReplaceObjectByRef(ref obj);

        Require(
            obj.AmountCents == 888,
            "Ref replacement failed.");
    }

    private static void TestEquality()
    {
        var a = new Money(10000, 702);
        var b = new Money(10000, 702);

        Require(a == b, "Value equality failed.");

        Require(
            a.GetHashCode() == b.GetHashCode(),
            "Equal values have different hashes.");

        var x = new TransactionRecord(1, 100);
        var y = new TransactionRecord(1, 100);

        Require(x == y, "Record equality failed.");

        Require(
            !ReferenceEquals(x, y),
            "Distinct record identities expected.");
    }

    private static void TestBoxing()
    {
        int value = 42;

        object boxed = value;

        value = 100;

        Require(
            (int)boxed == 42,
            "Boxed value should be a copy.");

        Require(value == 100, "Incorrect local value.");
    }

    private static ref long GetAmount(
        long[] amounts, int index)
    {
        return ref amounts[index];
    }

    private static void TestRefReturn()
    {
        long[] amounts = { 100, 200, 300 };

        ref long selected = ref GetAmount(amounts, 1);

        selected = 999;

        Require(
            amounts[1] == 999,
            "Ref return did not alias array storage.");
    }

    private static void TestArrayClone()
    {
        int[] values = { 1, 2, 3 };

        int[] copiedValues = (int[])values.Clone();

        copiedValues[0] = 99;

        Require(
            values[0] == 1,
            "Value array clone was not isolated.");

        TransactionObject[] objects =
        {
            new TransactionObject
            {
                AmountCents = 100
            }
        };

        var copiedObjects =
            (TransactionObject[])objects.Clone();

        Require(
            !ReferenceEquals(objects, copiedObjects),
            "Arrays should be distinct.");

        Require(
            ReferenceEquals(
                objects[0], copiedObjects[0]),
            "Shallow copy should share objects.");

        copiedObjects[0].AmountCents = 999;

        Require(
            objects[0].AmountCents == 999,
            "Expected shared object mutation.");
    }

    private static void TestGraphClone()
    {
        Require(
            GraphCopy.Clone(null) is null,
            "Null root contract failed.");

        var a = new GraphNode(1, 100);
        var b = new GraphNode(2, 200);
        var c = new GraphNode(3, 300);

        // Shared references.
        a.Links.Add(b);
        a.Links.Add(b);

        // Cycle.
        b.Links.Add(c);
        c.Links.Add(a);

        // Self-loop.
        c.Links.Add(c);

        GraphNode clone = GraphCopy.Clone(a)!;

        ValidateGraph(a, clone);

        Require(
            ReferenceEquals(
                clone.Links[0], clone.Links[1]),
            "Shared reference was not preserved.");

        GraphNode copiedC =
            clone.Links[0].Links[0];

        Require(
            ReferenceEquals(
                copiedC.Links[0], clone),
            "Cycle was not preserved.");

        Require(
            ReferenceEquals(
                copiedC.Links[1], copiedC),
            "Self-loop was not preserved.");

        clone.Links[0].AmountCents = 999;

        Require(
            b.AmountCents == 200,
            "Clone mutation leaked to original.");
    }

    private static void TestRandomGraphs()
    {
        var random = new Random(17017);

        for (int trial = 0; trial < 1000; trial++)
        {
            int n = random.Next(1, 33);

            var nodes = new GraphNode[n];

            for (int i = 0; i < n; i++)
            {
                // Repeated IDs deliberately permitted.
                nodes[i] = new GraphNode(
                    random.Next(0, 5),
                    random.Next(-1000, 1001));
            }

            // Ensure all nodes are reachable.
            for (int i = 0; i + 1 < n; i++)
                nodes[i].Links.Add(nodes[i + 1]);

            // Add cycles, duplicates and self-loops.
            for (int i = 0; i < n; i++)
            {
                int edges = random.Next(0, 5);

                for (int j = 0; j < edges; j++)
                    nodes[i].Links.Add(
                        nodes[random.Next(n)]);
            }

            GraphNode copy =
                GraphCopy.Clone(nodes[0])!;

            ValidateGraph(nodes[0], copy);
        }
    }

    private static HashSet<GraphNode> Reachable(
        GraphNode root)
    {
        var visited = new HashSet<GraphNode>(
            ReferenceEqualityComparer.Instance);

        var pending = new Queue<GraphNode>();

        visited.Add(root);
        pending.Enqueue(root);

        while (pending.Count > 0)
        {
            GraphNode node = pending.Dequeue();

            foreach (GraphNode target in node.Links)
            {
                if (visited.Add(target))
                    pending.Enqueue(target);
            }
        }

        return visited;
    }

    private static void ValidateGraph(
        GraphNode original,
        GraphNode copy)
    {
        var originals = Reachable(original);
        var clones = Reachable(copy);

        Require(
            originals.Count == clones.Count,
            "Reachable node counts differ.");

        Require(
            !originals.Overlaps(clones),
            "Original and clone share nodes.");

        var forward =
            new Dictionary<GraphNode, GraphNode>(
                ReferenceEqualityComparer.Instance);

        var reverse =
            new Dictionary<GraphNode, GraphNode>(
                ReferenceEqualityComparer.Instance);

        var pending =
            new Queue<(GraphNode A, GraphNode B)>();

        pending.Enqueue((original, copy));

        while (pending.Count > 0)
        {
            var (a, b) = pending.Dequeue();

            if (forward.TryGetValue(
                a, out GraphNode? existing))
            {
                Require(
                    ReferenceEquals(existing, b),
                    "Original maps to multiple clones.");

                continue;
            }

            Require(
                !reverse.ContainsKey(b),
                "Multiple originals share one clone.");

            forward.Add(a, b);
            reverse.Add(b, a);

            Require(
                a.Id == b.Id &&
                a.AmountCents == b.AmountCents,
                "Payload mismatch.");

            Require(
                a.Links.Count == b.Links.Count,
                "Outgoing edge count mismatch.");

            for (int i = 0; i < a.Links.Count; i++)
            {
                pending.Enqueue(
                    (a.Links[i], b.Links[i]));
            }
        }

        Require(
            forward.Count == originals.Count,
            "Incomplete graph mapping.");
    }
}
```

## **9.2 Running the implementation**

```bash
dotnet new console -n MemorySemanticsLab --framework net8.0
cd MemorySemanticsLab
```

Replace `Program.cs` with the preceding source.

```bash
dotnet build -c Release
dotnet run -c Release --no-build
```

## **9.3 Software validation design**

| Test category     | Required behavior                             |
| ----------------- | --------------------------------------------- |
| Struct assignment | Independent direct field values               |
| Class assignment  | Shared object identity                        |
| Nested references | Shallow copying                               |
| Ref parameters    | Caller storage mutation                       |
| Record equality   | Equal values, potentially distinct identities |
| Boxing            | Independent boxed value                       |
| Array cloning     | Distinct arrays, potentially shared elements  |
| Graph cloning     | Distinct object graphs                        |
| Duplicate edges   | Preserve sharing                              |
| Cycles            | Terminate and preserve topology               |
| Self-loops        | Preserve self-reference                       |
| Null root         | Return null                                   |
| Randomized graphs | Validate graph isomorphism and isolation      |

The graph validator uses identity-based dictionaries in both directions.

This detects both accidental duplication of shared nodes and accidental merging of distinct nodes.

The 1,000 randomized graph trials are implemented in the source but have not been executed in this environment.

# **10 — Advanced C# Memory Engineering**

This section replaces the former second-language implementation section.

## **10.1 Boxing and unboxing**

Boxing converts a value type into an object representation.

```csharp
int number = 42;

object boxed = number;
```

Conceptually:

The boxed value is logically a copy.

```csharp
number = 100;

Console.WriteLine((int)boxed); // 42
```

Unboxing to a value-type variable extracts the value from the boxed representation.

## **10.2 Invalid unboxing**

```csharp
object boxed = 42;

long number = (long)boxed;
```

This throws `InvalidCastException`.

The object contains a boxed `Int32`, not a boxed `Int64`.

Correct conversion:

```csharp
long number = (long)(int)boxed;
```

First unbox to the correct type, then perform the numeric conversion.

## **10.3 Boxing through interfaces**

```csharp
public interface IAmount
{
    long GetAmount();
}

public readonly struct Amount : IAmount
{
    private readonly long _value;

    public Amount(long value)
    {
        _value = value;
    }

    public long GetAmount() => _value;
}
```

Assignment to an interface variable:

```csharp
IAmount amount = new Amount(100);
```

normally requires boxing the struct.

A generic constrained method can avoid this boxing:

```csharp
static long ReadAmount<T>(T value)
    where T : struct, IAmount
{
    return value.GetAmount();
}
```

The JIT may specialize or optimize constrained calls without creating an interface box.

This is one reason generic data structures are preferable to object-based collections for value-type elements.

## **10.4 Generic collections**

Compare:

```csharp
var objects = new List<object>();

objects.Add(10);
objects.Add(20);
objects.Add(30);
```

with:

```csharp
var integers = new List<int>();

integers.Add(10);
integers.Add(20);
integers.Add(30);
```

**List\<object>**

References and boxed values.

**List\<int>**

Inline integer elements in the backing array.

Generic storage eliminates the need to box ordinary value-type elements merely to store them in the collection.

## **10.5&#x20;**`Span<T>`**&#x20;fundamentals**

`Span<T>` represents a contiguous region of memory.

Conceptually:

\\[ \operatorname{Span}=(\text{start reference},\text{length}) \\]

It is a view, not an independently owned collection.

```csharp
int[] data = { 10, 20, 30, 40, 50 };

Span<int> span = data.AsSpan(1, 3);

span[0] = 999;
```

The array becomes:

```plaintext
[10, 999, 30, 40, 50]
```

Creating or slicing a span generally does not copy the underlying elements.

## **10.6 Interactive span simulator**

### **Span slicing and aliasing**

Start index

2

Length

3

`data.AsSpan({start}, {length})`

Span contents: [30,40,50]

Set span[0] = 999Reset

Mutating the span changes the original array because both access the same element storage.

## **10.7&#x20;**`ReadOnlySpan<T>`

A readonly span prevents mutation through that span.

```csharp
int[] data = { 10, 20, 30 };

ReadOnlySpan<int> view = data;

data[0] = 999;

Console.WriteLine(view[0]); // 999
```

The underlying storage remains mutable through other aliases.

Therefore:

\\[ \text{Readonly view}\neq\text{Immutable snapshot} \\]

This distinction is particularly important for concurrent systems.

## **10.8&#x20;**`stackalloc`

C# supports explicitly allocating a temporary contiguous buffer in stack storage.

```csharp
Span<int> buffer = stackalloc int[8];

buffer.Clear();

buffer[0] = 100;
```

The requested element payload is:

\\[ 8\times4=32\text{ bytes} \\]

Unlike ordinary managed arrays, stack-allocated memory is not automatically guaranteed to contain initialized zero values. Explicit initialization is appropriate before reading it.

Avoid large or unbounded `stackalloc` requests.

Also avoid repeated stack allocation inside long-running loops: the allocated storage may remain reserved until the method returns.

## **10.9&#x20;**`Span<T>`**&#x20;versus&#x20;**`Memory<T>`

| Characteristic                                 | `Span<T>`                | `Memory<T>`                        |
| ---------------------------------------------- | ------------------------ | ---------------------------------- |
| Representation                                 | Ref-like contiguous view | Storable memory view               |
| Ordinary class field                           | Not allowed              | Allowed                            |
| Can be boxed                                   | No                       | Yes, as a value type               |
| Can represent stackalloc storage               | Yes                      | No                                 |
| Can be retained across asynchronous suspension | No                       | Yes, subject to ownership contract |
| Slicing                                        | No element copy          | No element copy                    |
| Ownership                                      | Not implied              | Not implied                        |

`Span<T>` is a `ref struct`, which has compiler-enforced lifetime restrictions.

`Memory<T>` is useful when a buffer view must be stored or passed across asynchronous operations.

Neither type automatically establishes who owns the backing storage.

## **10.10 Complete standalone span laboratory**

```csharp
using System;
using System.Buffers;

public static class AmountAlgorithms
{
    public static long Sum(
        ReadOnlySpan<int> amounts)
    {
        long total = 0;

        foreach (int amount in amounts)
            total += amount;

        return total;
    }

    public static void Reverse(Span<int> amounts)
    {
        int left = 0;
        int right = amounts.Length - 1;

        while (left < right)
        {
            int temp = amounts[left];

            amounts[left] = amounts[right];
            amounts[right] = temp;

            left++;
            right--;
        }
    }

    public static long SumAbsolute(
        ReadOnlySpan<int> source)
    {
        long total = 0;

        foreach (int value in source)
        {
            // Widen before negation to handle int.MinValue.
            long wide = value;

            total += wide < 0 ? -wide : wide;
        }

        return total;
    }

    public static long TemporaryBufferSum(
        ReadOnlySpan<int> source)
    {
        const int stackThreshold = 128;

        int[]? rented = null;

        Span<int> buffer =
            source.Length <= stackThreshold
                ? stackalloc int[source.Length]
                : (rented = ArrayPool<int>.Shared
                    .Rent(source.Length))
                    .AsSpan(0, source.Length);

        try
        {
            // Initializes the entire logical buffer.
            source.CopyTo(buffer);

            Reverse(buffer);

            return Sum(buffer);
        }
        finally
        {
            if (rented is not null)
            {
                ArrayPool<int>.Shared.Return(
                    rented,
                    clearArray: true);
            }
        }
    }
}

public static class Program
{
    public static void Main()
    {
        int[] data = { 10, 20, 30, 40, 50 };

        Span<int> middle = data.AsSpan(1, 3);

        AmountAlgorithms.Reverse(middle);

        Require(
            data.AsSpan().SequenceEqual(
                new int[] { 10, 40, 30, 20, 50 }),
            "Slice reversal failed.");

        Require(
            AmountAlgorithms.Sum(data) == 150,
            "Sum mismatch.");

        Require(
            AmountAlgorithms.SumAbsolute(
                new int[] { int.MinValue, 1 })
                    == 2147483649L,
            "Absolute sum overflow.");

        Require(
            AmountAlgorithms.Sum(
                ReadOnlySpan<int>.Empty) == 0,
            "Empty input mismatch.");

        var random = new Random(42);

        foreach (int n in new[]
                 { 0, 1, 127, 128, 129, 1024, 10000 })
        {
            var values = new int[n];

            for (int i = 0; i < n; i++)
                values[i] = random.Next(-1000, 1001);

            var original = (int[])values.Clone();

            long expected = AmountAlgorithms.Sum(values);

            long actual =
                AmountAlgorithms.TemporaryBufferSum(
                    values);

            Require(
                expected == actual,
                "Temporary buffer sum mismatch.");

            Require(
                values.AsSpan().SequenceEqual(original),
                "Source buffer was modified.");
        }

        Console.WriteLine(
            "Memory-view validation completed.");
    }

    private static void Require(
        bool condition, string message)
    {
        if (!condition)
            throw new InvalidOperationException(message);
    }
}
```

### **Complexity**

For reversing a span of length \\(n\\):

\\[ C\_{\mathrm{swaps}}=\left\lfloor\frac n2\right\rfloor \\]

\\[ T(n)=\Theta(n) \\]

\\[ S\_{\mathrm{aux}}(n)=\Theta(1) \\]

For `TemporaryBufferSum`:

\\[ T(n)=\Theta(n) \\]

for copying, reversing and summation, excluding possible extra pool-clearing costs beyond the requested length.

\\[ S\_{\mathrm{aux}}(n)=\Theta(n) \\]

The stack threshold bounds explicit stack-buffer payload to 512 bytes in this implementation.

The threshold is an illustrative engineering choice, not a universal optimal value.

# **11 — .NET Standard Library and Source-Code Investigation**

## **11.1&#x20;**`System.Object`

All ordinary managed object types participate in the fundamental object model.

Important operations include:

| Method              | Purpose                     |
| ------------------- | --------------------------- |
| `GetType()`         | Runtime type information    |
| `Equals()`          | Equality contract           |
| `ReferenceEquals()` | Object identity comparison  |
| `GetHashCode()`     | Hash-based indexing support |
| `MemberwiseClone()` | Shallow object copying      |

Source investigation target:

[System.Object — .NET 8 source](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Object.cs?utm_source=chatgpt.com)

`MemberwiseClone()` creates a shallow copy. Value-type fields are copied as values, while reference-type fields continue to identify their original targets.

## **11.2&#x20;**`System.ValueType`

Ordinary structs derive from `System.ValueType` in the runtime type system.

Default value-type equality compares values according to runtime-provided behavior, but performance-sensitive structs should generally provide an appropriate explicit equality contract.

```csharp
public readonly struct AccountId :
    IEquatable<AccountId>
{
    public long Value { get; }

    public AccountId(long value)
    {
        Value = value;
    }

    public bool Equals(AccountId other)
    {
        return Value == other.Value;
    }

    public override bool Equals(object? obj)
    {
        return obj is AccountId other &&
               Equals(other);
    }

    public override int GetHashCode()
    {
        return Value.GetHashCode();
    }
}
```

Implementing `IEquatable<T>` enables strongly typed equality and can help generic collections avoid boxing.

Source:

[System.ValueType — CoreCLR source](https://github.com/dotnet/runtime/blob/v8.0.0/src/coreclr/System.Private.CoreLib/src/System/ValueType.cs?utm_source=chatgpt.com)

## **11.3&#x20;**`List<T>`**&#x20;representation**

A simplified `List<T>` representation is:

```plaintext
List<T>
├── _items   : T[]
├── _size    : int
└── _version : int
```

The backing array stores elements according to the representation of `T`.

For `List<int>`, the backing array contains inline integers.

For `List<Account>`, it contains managed references.

Source:

[List.cs — .NET 8](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs?utm_source=chatgpt.com)

We will investigate resizing, capacity and dynamic-array invariants in greater detail during the array and list lessons.

## **11.4&#x20;**`Span<T>`**&#x20;representation**

Conceptually, the implementation contains:

```plaintext
Span<T>
├── Managed by-reference to element storage
└── Length
```

The runtime and compiler cooperate to provide safe indexing and reference-lifetime restrictions.

Source:

[Span.cs — .NET 8](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Span.cs?utm_source=chatgpt.com)

## **11.5&#x20;**`Unsafe.SizeOf<T>()`

Despite its containing type's name, `Unsafe.SizeOf<T>()` can be invoked without an unsafe code block.

```csharp
using System.Runtime.CompilerServices;

Console.WriteLine(Unsafe.SizeOf<int>());
Console.WriteLine(Unsafe.SizeOf<long>());
Console.WriteLine(Unsafe.SizeOf<TransactionValue>());
Console.WriteLine(Unsafe.SizeOf<TransactionObject>());
```

Important distinction:

For a reference type, `Unsafe.SizeOf<T>()` reports the size of its reference representation, not the complete managed object graph.

For a struct, it reports the managed size of the value representation.

`Marshal.SizeOf<T>()`, by contrast, concerns unmanaged marshaling layout and may produce different results for some types.

## **11.6 Runtime layout inspection**

```csharp
using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

[StructLayout(LayoutKind.Sequential)]
public struct LayoutA
{
    public byte Status;
    public long Amount;
    public byte Currency;
}

[StructLayout(LayoutKind.Sequential)]
public struct LayoutB
{
    public long Amount;
    public byte Status;
    public byte Currency;
}

public sealed class TransactionObject
{
    public long Id;
    public long Amount;
}

public static class Program
{
    public static void Main()
    {
        Console.WriteLine(
            RuntimeInformation.FrameworkDescription);

        Console.WriteLine(
            RuntimeInformation.ProcessArchitecture);

        Console.WriteLine(
            $"Pointer size: {IntPtr.Size}");

        Console.WriteLine(
            $"LayoutA managed size: " +
            $"{Unsafe.SizeOf<LayoutA>()}");

        Console.WriteLine(
            $"LayoutB managed size: " +
            $"{Unsafe.SizeOf<LayoutB>()}");

        Console.WriteLine(
            $"LayoutA marshaled size: " +
            $"{Marshal.SizeOf<LayoutA>()}");

        Console.WriteLine(
            $"LayoutB marshaled size: " +
            $"{Marshal.SizeOf<LayoutB>()}");

        PrintOffset<LayoutA>(nameof(LayoutA.Status));
        PrintOffset<LayoutA>(nameof(LayoutA.Amount));
        PrintOffset<LayoutA>(nameof(LayoutA.Currency));

        PrintOffset<LayoutB>(nameof(LayoutB.Amount));
        PrintOffset<LayoutB>(nameof(LayoutB.Status));
        PrintOffset<LayoutB>(nameof(LayoutB.Currency));

        Console.WriteLine(
            $"Class reference representation: " +
            $"{Unsafe.SizeOf<TransactionObject>()}");
    }

    private static void PrintOffset<T>(string field)
        where T : struct
    {
        Console.WriteLine(
            $"{typeof(T).Name}.{field}: " +
            $"{Marshal.OffsetOf<T>(field)}");
    }
}
```

The reported values should be recorded alongside the runtime version and architecture.

Do not substitute assumed object-header sizes for actual measurement evidence.

# **12 — Performance Benchmarking and Optimization**

We will now design controlled experiments connecting memory representation to execution performance.

## **12.1 Benchmark experiment matrix**

| Experiment        | Baseline              | Candidate                       |
| ----------------- | --------------------- | ------------------------------- |
| Allocation        | Class objects         | Inline structs                  |
| Traversal         | Class-reference array | Struct array                    |
| Boxing            | `object[]`            | `int[]`                         |
| Parameter passing | Large struct by value | Large struct by `in`            |
| Slicing           | Allocate and copy     | Span view                       |
| Copying           | Full graph copy       | Shared immutable representation |

Each comparison requires an equivalent logical contract.

## **12.2 BenchmarkDotNet setup**

```bash
dotnet new console -n MemoryBenchmarkLab --framework net8.0
cd MemoryBenchmarkLab

dotnet add package BenchmarkDotNet
```

Record the resolved package version in the project file.

## **12.3 Complete benchmark implementation**

```csharp
using System;
using System.Runtime.CompilerServices;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

public readonly record struct TransactionValue(
    long Id,
    long AmountCents);

public sealed record TransactionObject(
    long Id,
    long AmountCents);

[MemoryDiagnoser]
public class AllocationBenchmarks
{
    [Params(1000, 10000, 100000)]
    public int N { get; set; }

    [Benchmark(Baseline = true)]
    public TransactionObject[] ClassArray()
    {
        var data = new TransactionObject[N];

        for (int i = 0; i < N; i++)
            data[i] = new TransactionObject(i, i);

        return data;
    }

    [Benchmark]
    public TransactionValue[] StructArray()
    {
        var data = new TransactionValue[N];

        for (int i = 0; i < N; i++)
            data[i] = new TransactionValue(i, i);

        return data;
    }
}

[MemoryDiagnoser]
public class TraversalBenchmarks
{
    [Params(1000, 10000, 100000, 1000000)]
    public int N { get; set; }

    private TransactionObject[] _objects = null!;
    private TransactionValue[] _values = null!;

    [GlobalSetup]
    public void Setup()
    {
        _objects = new TransactionObject[N];
        _values = new TransactionValue[N];

        for (int i = 0; i < N; i++)
        {
            long amount = i % 1000;

            _objects[i] =
                new TransactionObject(i, amount);

            _values[i] =
                new TransactionValue(i, amount);
        }

        if (ClassTraversal() != StructTraversal())
            throw new InvalidOperationException(
                "Traversal results differ.");
    }

    [Benchmark(Baseline = true)]
    public long ClassTraversal()
    {
        long sum = 0;

        for (int i = 0; i < _objects.Length; i++)
            sum += _objects[i].AmountCents;

        return sum;
    }

    [Benchmark]
    public long StructTraversal()
    {
        long sum = 0;

        for (int i = 0; i < _values.Length; i++)
            sum += _values[i].AmountCents;

        return sum;
    }
}

[MemoryDiagnoser]
public class BoxingBenchmarks
{
    [Params(1000, 10000, 100000)]
    public int N { get; set; }

    [Benchmark(Baseline = true)]
    public object[] BoxedIntegers()
    {
        var data = new object[N];

        for (int i = 0; i < N; i++)
            data[i] = i;

        return data;
    }

    [Benchmark]
    public int[] InlineIntegers()
    {
        var data = new int[N];

        for (int i = 0; i < N; i++)
            data[i] = i;

        return data;
    }
}

[MemoryDiagnoser]
public class SliceBenchmarks
{
    [Params(128, 1024, 8192)]
    public int N { get; set; }

    private int[] _data = null!;

    [GlobalSetup]
    public void Setup()
    {
        _data = new int[N + 2];

        for (int i = 0; i < _data.Length; i++)
            _data[i] = i;

        if (CopyAndSum() != ViewAndSum())
            throw new InvalidOperationException(
                "Slice results differ.");
    }

    [Benchmark(Baseline = true)]
    public long CopyAndSum()
    {
        int[] copy = new int[N];

        Array.Copy(_data, 1, copy, 0, N);

        return Sum(copy);
    }

    [Benchmark]
    public long ViewAndSum()
    {
        return Sum(_data.AsSpan(1, N));
    }

    private static long Sum(ReadOnlySpan<int> values)
    {
        long total = 0;

        foreach (int value in values)
            total += value;

        return total;
    }
}

public readonly struct LargeValue
{
    public readonly long A, B, C, D;
    public readonly long E, F, G, H;
    public readonly long I, J, K, L;
    public readonly long M, N, O, P;

    public LargeValue(long x)
    {
        A = B = C = D = x;
        E = F = G = H = x;
        I = J = K = L = x;
        M = N = O = P = x;
    }

    public long Sum()
    {
        return A + B + C + D +
               E + F + G + H +
               I + J + K + L +
               M + N + O + P;
    }
}

[MemoryDiagnoser]
[DisassemblyDiagnoser]
public class ParameterBenchmarks
{
    private LargeValue[] _data = null!;

    [Params(1000, 10000)]
    public int N { get; set; }

    [GlobalSetup]
    public void Setup()
    {
        _data = new LargeValue[N];

        for (int i = 0; i < N; i++)
            _data[i] = new LargeValue(i);

        if (ByValue() != ByReference())
            throw new InvalidOperationException(
                "Parameter results differ.");
    }

    [Benchmark(Baseline = true)]
    public long ByValue()
    {
        long sum = 0;

        for (int i = 0; i < N; i++)
            sum += ConsumeValue(_data[i]);

        return sum;
    }

    [Benchmark]
    public long ByReference()
    {
        long sum = 0;

        for (int i = 0; i < N; i++)
            sum += ConsumeReference(in _data[i]);

        return sum;
    }

    [MethodImpl(MethodImplOptions.NoInlining)]
    private static long ConsumeValue(LargeValue value)
    {
        return value.Sum();
    }

    [MethodImpl(MethodImplOptions.NoInlining)]
    private static long ConsumeReference(
        in LargeValue value)
    {
        return value.Sum();
    }
}

public static class Program
{
    public static void Main(string[] args)
    {
        BenchmarkSwitcher
            .FromAssembly(typeof(Program).Assembly)
            .Run(args);
    }
}
```

## **12.4 Running the experiments**

```bash
dotnet run -c Release -- --filter "*AllocationBenchmarks*"
```

```bash
dotnet run -c Release -- --filter "*TraversalBenchmarks*"
```

```bash
dotnet run -c Release -- --filter "*BoxingBenchmarks*"
```

```bash
dotnet run -c Release -- --filter "*SliceBenchmarks*"
```

```bash
dotnet run -c Release -- --filter "*ParameterBenchmarks*"
```

## **12.5 Analytical allocation experiment**

Assuming the illustrative object sizes from Section 04:

| Elements  | Struct array | Class array plus objects |
| --------- | ------------ | ------------------------ |
| 1,000     | 16,024 B     | 40,024 B                 |
| 10,000    | 160,024 B    | 400,024 B                |
| 100,000   | 1,600,024 B  | 4,000,024 B              |
| 1,000,000 | 16,000,024 B | 40,000,024 B             |

Struct array

Class array + objects

0 MiB15 MiB30 MiB45 MiB10K100K1M

Analytical representation-size estimates, not BenchmarkDotNet measurements.

The number of separately allocated managed objects is also different.

For the struct representation:

\\[ A\_{\mathrm{struct}}=1 \\]

For the class representation:

\\[ A\_{\mathrm{class}}=n+1 \\]

assuming one array and \\(n\\) independently constructed objects.

## **12.6 Analytical boxing experiment**

Under an illustrative 64-bit model:

- Boxed integer object: 24 bytes.
- Reference: 8 bytes.
- Inline integer: 4 bytes.
- Array overhead: 24 bytes.

Then:

\\[ M\_{\mathrm{boxed}}=24+32n \\]

\\[ M\_{\mathrm{inline}}=24+4n \\]

For one million integers:

\\[ M\_{\mathrm{boxed}}\approx30.52\text{ MiB} \\]

\\[ M\_{\mathrm{inline}}\approx3.81\text{ MiB} \\]

### **Modeled storage for one million integers**

Boxed representation**30.52 MiB**

Inline representation**3.81 MiB**

Approximate 87.5% representation-size reduction under the stated assumptions.

## **12.7 Copy versus span complexity**

| Operation           | Time            | Additional element storage  |
| ------------------- | --------------- | --------------------------- |
| Create copied slice | \\(\Theta(k)\\) | \\(\Theta(k)\\)             |
| Create span slice   | \\(\Theta(1)\\) | \\(\Theta(1)\\)             |
| Sum copied slice    | \\(\Theta(k)\\) | \\(\Theta(1)\\) beyond copy |
| Sum span slice      | \\(\Theta(k)\\) | \\(\Theta(1)\\)             |

For the complete copy-and-sum operation:

\\[ T\_{\mathrm{copy+sum}}=\Theta(k) \\]

For the complete view-and-sum operation:

\\[ T\_{\mathrm{view+sum}}=\Theta(k) \\]

The span version does not improve the overall asymptotic time class, but it eliminates an element-copying pass and an array allocation.

## **12.8 Large-struct parameter passing**

The benchmark's `LargeValue` contains sixteen `long` fields.

Its logical field payload is:

\\[ 16\times8=128\text{ bytes} \\]

For 100,000 calls, a model that physically copies the complete value once per call gives:

\\[ 128\times100000=12,800,000\text{ bytes} \\]

By-reference passing can avoid this copying, but introduces indirection and may interact with the calling convention and JIT optimizations.

Disassembly is required to determine what the generated native code actually does.

The benchmark deliberately disables inlining for the two consumption methods to investigate the method-boundary behavior more directly.

## **12.9 Actual experiment status**

I checked the current x86-64 execution environment. No `dotnet`, `csc` or `mono` executable was found.

Therefore, the benchmark implementations have not been compiled or executed. No actual nanosecond timings, allocation measurements, hardware-counter results or empirical speedups are claimed.

The numerical results in this section are explicitly analytical estimates.

# **13 — Problem-Solving Patterns and Representation Selection**

## **13.1 Choosing a struct or class**

This is a decision heuristic, not a rigid rule.

## **13.2 Representation-selection matrix**

| Requirement                         | Suitable representation                       |
| ----------------------------------- | --------------------------------------------- |
| Small immutable numeric value       | `readonly struct`                             |
| Currency amount with value equality | Immutable struct or record struct             |
| Entity with identity and lifecycle  | Class                                         |
| Shared mutable object               | Class with explicit synchronization/ownership |
| Immutable domain record             | Record class or readonly record struct        |
| Dense homogeneous data              | Array of values                               |
| Temporary contiguous view           | `Span<T>`                                     |
| Readonly temporary view             | `ReadOnlySpan<T>`                             |
| Stored or asynchronous buffer view  | `Memory<T>`                                   |
| Short bounded temporary buffer      | `stackalloc` where appropriate                |
| Reusable larger temporary buffer    | `ArrayPool<T>` with ownership discipline      |

## **13.3 Ownership models**

C# does not generally enforce unique ownership of ordinary reference-type objects.

Ownership is therefore often an API and architecture contract.

| Ownership model     | Meaning                                     |
| ------------------- | ------------------------------------------- |
| Exclusive ownership | One component controls mutation and release |
| Shared ownership    | Multiple components retain references       |
| Borrowed access     | Temporary access without ownership transfer |
| Immutable sharing   | Multiple consumers share immutable state    |
| Ownership transfer  | Responsibility moves to another component   |
| Defensive copy      | Receiver obtains independent state          |

For example:

```csharp
void Process(ReadOnlySpan<byte> buffer);
```

suggests temporary readonly access.

```csharp
void Store(byte[] buffer);
```

does not communicate whether the receiver retains the array, copies it or assumes ownership.

That behavior should be documented explicitly.

## **13.4 Ownership versus garbage collection**

Garbage collection manages managed-memory reclamation.

It does not automatically provide:

- Unique ownership.
- Thread safety.
- Deterministic resource release.
- Transactional consistency.
- Mutation isolation.
- Prevention of unintended retention.

Resources such as file handles, sockets and pooled buffers may require explicit release.

```csharp
using var stream = File.OpenRead("transactions.dat");
```

`using` provides deterministic disposal according to the resource's `IDisposable` contract. It does not directly instruct the GC to reclaim the managed object.

## **13.5 Common memory-engineering mistakes**

| Mistake                                    | Consequence                          |
| ------------------------------------------ | ------------------------------------ |
| Assuming all structs live on the stack     | Incorrect memory model               |
| Assuming struct copies are always deep     | Shared nested state                  |
| Treating `readonly` as deep immutability   | Unexpected mutation                  |
| Using mutable dictionary keys              | Broken lookup behavior               |
| Returning pooled memory after releasing it | Use-after-return bugs                |
| Retaining small views into large buffers   | Unexpected memory retention          |
| Excessive boxing                           | Allocation and GC pressure           |
| Using very large structs indiscriminately  | Copying and calling overhead         |
| Deep recursion                             | Stack overflow                       |
| Comparing object addresses as identity     | Invalid under relocation             |
| Assuming `Span<T>` owns memory             | Lifetime and mutation bugs           |
| Copying every object unnecessarily         | Excess allocation and memory traffic |

# **14 — Guided Practice**

No LeetCode assignments are included.

This lesson focuses on language semantics, memory representation, correctness proofs, original C# implementations and controlled engineering laboratories.

The deterministic software tests validate the implementations rather than assessing the learner.

# **15 — Practical Engineering Laboratories and Enterprise Banking Applications**

## **Laboratory 15.1 — Transaction snapshot isolation**

### **Business scenario**

A banking transaction enters a fraud-review workflow.

The system must retain the transaction state observed when the review began, even if the live transaction is subsequently modified.

Consider:

```csharp
var live = new Transaction
{
    Id = 101,
    AmountCents = 10000,
    Status = "PENDING"
};

var audit = live;
```

This does not create a snapshot.

Both references identify the same mutable transaction.

If the live transaction changes:

```csharp
live.Status = "APPROVED";
```

the supposed audit snapshot also observes `"APPROVED"`.

**Incorrect: shared mutable state**

**Correct: independent snapshot**

### **Required contract**

A snapshot captured at time \\(t_0\\) must preserve the captured logical state for subsequent observations.

\\[ S(t)=S(t_0),\qquad t\geq t_0 \\]

This assumes no mutation through the snapshot's own public API.

### **Standalone C# implementation**

```csharp
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;

public enum TransactionStatus
{
    Pending,
    Approved,
    Rejected
}

public sealed class Transaction
{
    public long Id { get; }

    public long AmountCents { get; private set; }

    public TransactionStatus Status { get; private set; }

    private readonly List<string> _tags = new();

    private readonly object _gate = new();

    public Transaction(long id, long amountCents)
    {
        if (id <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(id));

        Id = id;
        AmountCents = amountCents;
        Status = TransactionStatus.Pending;
    }

    public void AddTag(string tag)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(tag);

        lock (_gate)
        {
            _tags.Add(tag);
        }
    }

    public void Update(
        long amountCents,
        TransactionStatus status)
    {
        if (!Enum.IsDefined(status))
            throw new ArgumentOutOfRangeException(
                nameof(status));

        lock (_gate)
        {
            AmountCents = amountCents;
            Status = status;
        }
    }

    public TransactionSnapshot Capture()
    {
        lock (_gate)
        {
            return new TransactionSnapshot(
                Id,
                AmountCents,
                Status,
                _tags);
        }
    }
}

public sealed class TransactionSnapshot
{
    public long Id { get; }

    public long AmountCents { get; }

    public TransactionStatus Status { get; }

    private readonly ReadOnlyCollection<string> _tags;

    public IReadOnlyList<string> Tags => _tags;

    internal TransactionSnapshot(
        long id,
        long amountCents,
        TransactionStatus status,
        IEnumerable<string> tags)
    {
        Id = id;
        AmountCents = amountCents;
        Status = status;

        var privateCopy = new List<string>(tags);

        _tags = privateCopy.AsReadOnly();
    }
}

public static class Program
{
    public static void Main()
    {
        var live = new Transaction(101, 10000);

        live.AddTag("NEW");

        TransactionSnapshot snapshot = live.Capture();

        live.Update(
            15000,
            TransactionStatus.Approved);

        live.AddTag("REVIEWED");

        TransactionSnapshot current = live.Capture();

        Require(
            snapshot.AmountCents == 10000,
            "Snapshot amount changed.");

        Require(
            snapshot.Status == TransactionStatus.Pending,
            "Snapshot status changed.");

        Require(
            snapshot.Tags.Count == 1,
            "Snapshot tags changed.");

        Require(
            current.AmountCents == 15000,
            "Live amount mismatch.");

        Require(
            current.Tags.Count == 2,
            "Live tags mismatch.");

        Console.WriteLine(
            $"Snapshot: {snapshot.AmountCents}, " +
            $"{snapshot.Status}");

        Console.WriteLine(
            $"Current: {current.AmountCents}, " +
            $"{current.Status}");
    }

    private static void Require(
        bool condition, string message)
    {
        if (!condition)
            throw new InvalidOperationException(message);
    }
}
```

### **Expected output**

```plaintext
Snapshot: 10000, Pending
Current: 15000, Approved
```

The snapshot owns an independent list of immutable strings.

The lock ensures capture is consistent with mutations performed through the provided locked methods.

For production concurrent readers, related live fields should also be observed through a consistent locked read or snapshot API rather than independent property reads.

### **Complexity**

For \\(k\\) transaction tags:

\\[ T\_{\mathrm{capture}}=\Theta(k) \\]

\\[ S\_{\mathrm{snapshot}}=\Theta(k) \\]

The string objects themselves are shared because strings are immutable.

This laboratory demonstrates in-memory snapshot isolation. It is not a durable, tamper-evident financial audit system.

## **Laboratory 15.2 — Immutable financial value objects**

### **Business scenario**

A money amount must contain:

- An exact integer amount in minor units.
- A currency identifier.
- A defined overflow policy.
- Value-based equality.

An immutable value type is a natural representation.

```csharp
using System;

public enum Currency
{
    Unspecified = 0,
    USD = 840,
    SGD = 702,
    EUR = 978
}

public readonly record struct Money
{
    public long MinorUnits { get; }

    public Currency Currency { get; }

    public bool IsValid =>
        Currency == Currency.USD ||
        Currency == Currency.SGD ||
        Currency == Currency.EUR;

    public Money(long minorUnits, Currency currency)
    {
        if (currency != Currency.USD &&
            currency != Currency.SGD &&
            currency != Currency.EUR)
        {
            throw new ArgumentOutOfRangeException(
                nameof(currency));
        }

        MinorUnits = minorUnits;
        Currency = currency;
    }

    public Money Add(Money other)
    {
        EnsureValid();
        other.EnsureValid();

        if (Currency != other.Currency)
        {
            throw new InvalidOperationException(
                "Currency mismatch.");
        }

        return new Money(
            checked(MinorUnits + other.MinorUnits),
            Currency);
    }

    private void EnsureValid()
    {
        if (!IsValid)
        {
            throw new InvalidOperationException(
                "Invalid money value.");
        }
    }
}

public static class Program
{
    public static void Main()
    {
        var a = new Money(10000, Currency.SGD);
        var b = new Money(2500, Currency.SGD);

        Money total = a.Add(b);

        Require(total.MinorUnits == 12500);
        Require(a.MinorUnits == 10000);

        Require(
            a == new Money(10000, Currency.SGD));

        Require(!default(Money).IsValid);

        Expect<InvalidOperationException>(() =>
            a.Add(new Money(100, Currency.USD)));

        Expect<InvalidOperationException>(() =>
            default(Money).Add(a));

        Expect<OverflowException>(() =>
            new Money(long.MaxValue, Currency.SGD)
                .Add(new Money(1, Currency.SGD)));

        Console.WriteLine(
            $"{total.MinorUnits} {total.Currency}");
    }

    private static void Require(bool condition)
    {
        if (!condition)
            throw new InvalidOperationException(
                "Validation failed.");
    }

    private static void Expect<T>(Action action)
        where T : Exception
    {
        try
        {
            action();
        }
        catch (T)
        {
            return;
        }

        throw new InvalidOperationException(
            $"Expected {typeof(T).Name}.");
    }
}
```

### **Representation invariant**

For a valid money value:

\\[ Currency\in\\{USD,SGD,EUR\\} \\]

Addition requires:

\\[ Currency(a)=Currency(b) \\]

and:

\\[ -2^{63}\leq a+b\leq2^{63}-1 \\]

The default struct state is explicitly invalid.

The type guards its arithmetic operations against that state.

This introduces the numeric-representation and overflow topics that we will study in Lesson 018.

## **Laboratory 15.3 — Dense transaction analytics**

### **Business scenario**

A banking analytics service needs to process a batch of one million transactions.

Each transaction contains:

```csharp
public readonly record struct Transaction(
    long Id,
    long AccountId,
    long AmountCents,
    long Timestamp);
```

The logical field payload is:

\\[ 4\times8=32\text{ bytes} \\]

For one million transactions:

\\[ M=32,000,000\text{ bytes} \\]

The service needs to calculate only the total amount.

Three representations are available:

**Array of class references**

**Array of structures**

**Structure of arrays**

Blue fields indicate the amount data required by the analytical scan.

All three approaches can implement a linear summation.

\\[ T(n)=\Theta(n) \\]

However, their memory locality, indirection and relevant working-set sizes differ.

A separate amount column requires only:

\\[ 8n \\]

bytes of amount payload.

For one million transactions, this is 8 MB instead of 32 MB of complete record payload.

The total storage for all columns is not reduced merely by changing to a structure-of-arrays representation. The advantage is that a column-specific operation need not access every attribute.

This representation principle is fundamental to analytical database engines, columnar file formats and vectorized query processing.

## **Laboratory 15.4 — Buffer ownership and pool lifetime**

### **Scenario**

A banking message parser rents a temporary buffer.

```csharp
byte[] buffer = ArrayPool<byte>.Shared.Rent(1024);
```

After returning the buffer:

```csharp
ArrayPool<byte>.Shared.Return(buffer);
```

the caller must stop accessing it.

The managed array may still exist, but the caller no longer owns its use.

This is a logical lifetime violation rather than necessarily an invalid physical address.

### **Pooled buffer ownership lifecycle**

**Available in pool**

Pool controls the buffer

**Rent**

Caller receives exclusive use under the contract

**Process**

Read/write only within the permitted lifetime

**Return**

Caller relinquishes ownership

**Reused by another operation**

Previous caller must not access it

Correct pattern:

```csharp
using System;
using System.Buffers;

static long ProcessMessage(ReadOnlySpan<byte> message)
{
    byte[] rented =
        ArrayPool<byte>.Shared.Rent(message.Length);

    try
    {
        Span<byte> working =
            rented.AsSpan(0, message.Length);

        message.CopyTo(working);

        long checksum = 0;

        foreach (byte value in working)
            checksum += value;

        return checksum;
    }
    finally
    {
        ArrayPool<byte>.Shared.Return(
            rented,
            clearArray: true);
    }
}
```

The logical length must be tracked separately because the pool may return an array larger than requested.

For sensitive financial data, clearing policies should be explicitly designed. If guaranteed erasure of the rented array is required before relinquishing ownership, clear it explicitly before returning it rather than relying solely on the pool's conditional clearing behavior.

## **Laboratory 15.5 — Reference retention and memory leaks**

Managed memory leaks can occur when objects remain reachable even though the application no longer needs them.

Consider:

```csharp
public static class TransactionCache
{
    public static readonly List<TransactionObject>
        Items = new();
}
```

If every processed transaction is appended indefinitely:

```csharp
TransactionCache.Items.Add(transaction);
```

the static collection can retain the entire transaction history.

The garbage collector cannot reclaim objects that remain strongly reachable.

### **Unbounded retention model**

Transactions retained per second

1,000

Retention duration

60 min

Modeled bytes retained per transaction

64 B128 B256 B1 KiB

Retained transactions

# **3,600,000**

Modeled retained memory

# **439.45 MiB**

Assumes no eviction, removal or deduplication. Excludes additional collection capacity and runtime overhead.

Mathematically, if objects are retained at rate \\(\lambda\\) and each retains \\(s\\) bytes:

\\[ M(t)=M_0+\lambda st \\]

Without eviction:

\\[ M(t)=\Theta(t) \\]

Possible remediation includes bounded caches, explicit eviction, lifecycle-scoped collections and appropriate ownership policies.

Detailed GC-root analysis, heap dumps, allocation rates and retained-object investigation belong to Lesson 019.

# **16 — Technical Summary, Official References and Next Lesson**

## **16.1 Fundamental distinctions**

| Concept A          | Concept B      | Critical difference                        |
| ------------------ | -------------- | ------------------------------------------ |
| Value type         | Reference type | Assignment semantics                       |
| Stack              | Heap           | Storage and allocation model               |
| Identity           | Equality       | Same object versus equivalent value        |
| Scope              | Lifetime       | Name visibility versus validity duration   |
| Shallow copy       | Deep copy      | Shared references versus isolated graph    |
| Readonly           | Immutable      | Access restriction versus state stability  |
| Allocation         | Retention      | Created memory versus still-live memory    |
| Reference          | Ownership      | Access capability versus responsibility    |
| Span               | Array          | Memory view versus managed array object    |
| Garbage collection | Disposal       | Memory reclamation versus resource release |

## **16.2 Essential mathematical formulas**

| Concept                     | Formula                 |
| --------------------------- | ----------------------- |
| Array element address       | \\(B+is\\)              |
| Rectangular array offset    | \\((rC+c)s\\)           |
| Alignment                   | \\(k\lceil a/k\rceil\\) |
| Array payload               | \\(ns\\)                |
| Recursive stack model       | \\(DF\\)                |
| Graph clone expected time   | \\(\Theta(V+E+P)\\)     |
| Graph clone auxiliary space | \\(O(V)\\)              |
| Span creation               | \\(\Theta(1)\\)         |
| Array slice copying         | \\(\Theta(k)\\)         |
| Unbounded memory retention  | \\(M_0+\lambda st\\)    |

## **16.3 Complexity reference**

| Operation                   | Time                         | Auxiliary space                   |
| --------------------------- | ---------------------------- | --------------------------------- |
| Fixed-size value assignment | \\(\Theta(1)\\)              | \\(\Theta(1)\\)                   |
| Reference assignment        | \\(\Theta(1)\\)              | \\(\Theta(1)\\)                   |
| Array indexing              | \\(\Theta(1)\\)              | \\(\Theta(1)\\)                   |
| Array traversal             | \\(\Theta(n)\\)              | \\(\Theta(1)\\)                   |
| Array clone                 | \\(\Theta(n)\\)              | \\(\Theta(1)\\), excluding output |
| Span slicing                | \\(\Theta(1)\\)              | \\(\Theta(1)\\)                   |
| Span reversal               | \\(\Theta(n)\\)              | \\(\Theta(1)\\)                   |
| Graph deep copy             | Expected \\(\Theta(V+E+P)\\) | \\(O(V)\\), excluding output      |
| Recursive linear traversal  | \\(\Theta(n)\\)              | \\(\Theta(n)\\) call stack        |

## **16.4 Language guarantees versus runtime details**

| Property                                                    | Classification                    |
| ----------------------------------------------------------- | --------------------------------- |
| Struct assignment copies its value                          | C# semantic guarantee             |
| Class assignment copies its reference                       | C# semantic guarantee             |
| Ordinary parameters are passed by value                     | C# semantic guarantee             |
| `ref` parameters alias caller storage                       | C# semantic guarantee             |
| Array bounds are enforced                                   | Managed-language/runtime contract |
| Local variable resides in a register                        | Runtime optimization decision     |
| Object header occupies a particular number of bytes         | Implementation detail             |
| Struct padding and physical field offsets                   | Layout/runtime-dependent          |
| JIT eliminates a particular copy                            | Runtime optimization decision     |
| GC relocates a particular object                            | Runtime-dependent behavior        |
| Class-array traversal is slower than struct-array traversal | Empirical hypothesis              |

Keeping these categories separate is essential for rigorous DSA engineering.

## **16.5 Official references**

### **C# language and type system**

| Resource                                                                                                                                       | Subject                       |
| ---------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [C# type system](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/?utm_source=chatgpt.com)                                   | Value and reference semantics |
| [Structure types](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/builtin-types/struct?utm_source=chatgpt.com)              | Structs and readonly structs  |
| [Method parameters](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/keywords/method-parameters?utm_source=chatgpt.com)      | `ref`, `in`, `out`            |
| [Reference variables](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/declarations?utm_source=chatgpt.com)       | Ref locals and lifetime       |
| [Records](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/records?utm_source=chatgpt.com)                                   | Value equality                |
| [Boxing and unboxing](https://learn.microsoft.com/en-us/dotnet/csharp/programming-guide/types/boxing-and-unboxing?utm_source=chatgpt.com)      | Value-to-object conversion    |
| [C# language specification](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/language-specification/?utm_source=chatgpt.com) | Formal language semantics     |

### **Memory management and runtime**

| Resource                                                                                                                                                | Subject                   |
| ------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------- |
| [Span\<T>](https://learn.microsoft.com/en-us/dotnet/api/system.span-1?utm_source=chatgpt.com)                                                           | Contiguous memory views   |
| [Memory\<T>](https://learn.microsoft.com/en-us/dotnet/api/system.memory-1?utm_source=chatgpt.com)                                                       | Storable memory views     |
| [Memory and span usage guidelines](https://learn.microsoft.com/en-us/dotnet/standard/memory-and-spans/memory-t-usage-guidelines?utm_source=chatgpt.com) | Ownership and lifetime    |
| [stackalloc](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/operators/stackalloc?utm_source=chatgpt.com)                            | Explicit stack allocation |
| [ArrayPool\<T>](https://learn.microsoft.com/en-us/dotnet/api/system.buffers.arraypool-1?utm_source=chatgpt.com)                                         | Buffer pooling            |
| [Garbage collection fundamentals](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/fundamentals?utm_source=chatgpt.com)             | Managed object lifetime   |
| [CoreCLR source](https://github.com/dotnet/runtime/tree/v8.0.0/src/coreclr?utm_source=chatgpt.com)                                                      | Runtime implementation    |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                  | Performance measurement   |

## **16.6 Implementation and evidence status**

| Activity                          | Status                         |
| --------------------------------- | ------------------------------ |
| Canonical roadmap title and scope | Confirmed from updated roadmap |
| Established lesson standard       | Retrieved and followed         |
| Mathematical derivations          | Provided                       |
| Graph-copy correctness proof      | Provided                       |
| Standalone C# memory laboratory   | Implemented, not compiled      |
| Randomized graph validation       | Implemented, not executed      |
| Span and buffer laboratory        | Implemented, not executed      |
| Banking snapshot laboratory       | Implemented, not executed      |
| Financial value object            | Implemented, not executed      |
| BenchmarkDotNet experiments       | Implemented, not executed      |
| Memory-size comparisons           | Analytical estimates           |
| Actual runtime measurements       | Unavailable                    |

The current execution environment lacks a .NET SDK and C# runtime. The supplied programs therefore remain uncompiled and unexecuted. The linked .NET source files are investigation references rather than a freshly performed line-by-line source audit.

I selected .NET 8 as the target framework, used synthetic banking data, and replaced the original second-language implementation section with advanced C# memory engineering. All physical object-size and alignment assumptions are explicitly illustrative.

# **Next Lesson**

## **Lesson 018 — Data Representation & Integer Arithmetic**

The canonical next lesson has also been confirmed from our updated roadmap.&#x20;

dsa-engineering-master-roadmap(1).md



We will investigate how computers represent numbers at the binary level and how numeric representation affects algorithm correctness, memory consumption and financial calculations.

| Topic                  | Technical coverage                                  |
| ---------------------- | --------------------------------------------------- |
| Binary representation  | Bits, bytes, binary and hexadecimal                 |
| Integer representation | Signed and unsigned integers                        |
| Two's complement       | Encoding, decoding and mathematical derivation      |
| Numeric ranges         | Int8, Int16, Int32, Int64, Int128                   |
| Arithmetic overflow    | Wraparound and overflow detection                   |
| C# arithmetic          | `checked` and `unchecked`                           |
| Numeric conversion     | Widening, narrowing and truncation                  |
| Bit operations         | AND, OR, XOR, NOT, shifts and masks                 |
| Endianness             | Little-endian and big-endian                        |
| Arbitrary precision    | `BigInteger` representation and complexity          |
| Floating point         | IEEE 754 fundamentals and non-associativity         |
| Financial arithmetic   | Integer minor units, decimal and exact calculations |
| Algorithm safety       | Safe midpoint, bounds and overflow-safe comparisons |
| Runtime investigation  | .NET numeric types and binary primitives            |
| Practical laboratory   | Banking arithmetic and extreme-value validation     |

**Complete Lesson 018 prompt**

Start Lesson 018 — Data Representation & Integer Arithmetic. Continue Phase 03 — Memory, Data Representation & Language Internals.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard. Teach me in full technical detail, including binary and hexadecimal representation, fixed-width integers, signed and unsigned arithmetic, two's complement, bit length, numeric bounds, checked and unchecked arithmetic, widening and narrowing conversions, overflow and underflow, safe midpoint calculation, bit masks, shifts, endianness, Int128, BigInteger, floating-point non-associativity, decimal representation and exact financial arithmetic.

Include mathematical derivations, internal memory diagrams, worked examples, formal correctness proofs, bit-complexity analysis, standalone C# implementations from scratch, .NET source-code investigation, deterministic extreme-value validation, controlled BenchmarkDotNet experiments and enterprise banking laboratories.

Distinguish language guarantees, runtime implementation details, analytical evidence and actual execution results.

Use C# only. No Python implementations, cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy Lesson 018 promptStart Lesson 018&#x20;
