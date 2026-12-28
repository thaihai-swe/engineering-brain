# **Lesson 008 — Abstraction, Encapsulation, Coupling and Cohesion**

# **1. Lesson Context and Engineering Motivation**

In Lesson 007, we established how to specify correct system behavior using preconditions, postconditions, invariants, state transitions and formal contracts.

However, even when individual functions are correct, a software system can become extremely difficult to maintain if its components are poorly organized.

Consider an enterprise banking application containing:

- 2 million lines of code.
- 150 application services.
- 300 database tables.
- 80 external integrations.
- 40 engineering teams.
- Millions of daily financial transactions.

A seemingly simple change to a transaction fee calculation might require modifications to the payment service, account service, reporting service, mobile application, database procedures and reconciliation engine.

This is not necessarily a computational performance problem. It is a **software structural complexity problem**.

Four fundamental concepts help engineers control this complexity.

**Abstraction**

Expose essential behavior while suppressing unnecessary implementation details.

**Encapsulation**

Establish controlled boundaries around state and behavior.

**Coupling**

Measure the nature and strength of dependencies between components.

**Cohesion**

Measure how strongly the responsibilities within a component belong together.

The conventional architectural objective is:

\\[ \boxed{\text{High cohesion + appropriately low coupling}} \\]

However, this is not an absolute rule.

Some components must be strongly coordinated to preserve business invariants. Excessively separating those components can introduce distributed transactions, network latency and additional failure modes.

A good architect does not simply minimize dependencies. A good architect understands which dependencies are necessary, which are accidental, and which should be controlled through explicit boundaries.

## **1.1. Structural complexity**

Consider two software architectures.

In the first architecture, implementation changes can propagate through many components.

In the second architecture, components communicate through deliberately designed interfaces. Internal changes can often remain local.

This is one of the foundations of scalable software engineering and technical leadership.

## **1.2. Accidental versus essential complexity**

Fred Brooks distinguished essential complexity from accidental complexity.

| Complexity    | Meaning                                  | Banking example                              |
| ------------- | ---------------------------------------- | -------------------------------------------- |
| Essential     | Inherent in the problem domain           | Double-entry accounting                      |
| Accidental    | Introduced by implementation choices     | Duplicated fee calculations                  |
| Computational | Cost of executing algorithms             | Fraud model inference                        |
| Structural    | Complexity of component relationships    | Circular service dependencies                |
| Operational   | Complexity of running the system         | Coordinating 30 service deployments          |
| Cognitive     | Effort required to understand the system | Understanding undocumented transaction rules |

Abstraction and modularity primarily help manage structural and cognitive complexity. They do not eliminate the essential complexity of banking.

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisites**

This lesson builds on the preceding seven lessons.

| Previous lesson                   | Relevant foundation                  |
| --------------------------------- | ------------------------------------ |
| 001 — Systems and System Design   | Components and system structure      |
| 002 — Systems Thinking            | Boundaries and interfaces            |
| 003 — Functional Requirements     | Required behavior                    |
| 004 — Non-Functional Requirements | Maintainability and modifiability    |
| 005 — Client-Server Architecture  | Communication boundaries             |
| 006 — State and Persistence       | State ownership                      |
| 007 — Correctness and Contracts   | Invariants and behavioral guarantees |

Programming prerequisites include basic C#, classes, interfaces, methods, collections and exception handling.

## **2.2. Learning objectives**

By the end of this lesson, you should understand how to:

| Engineering area            | Capability                                                 |
| --------------------------- | ---------------------------------------------------------- |
| Abstraction                 | Design appropriate levels of detail                        |
| Encapsulation               | Protect state and business invariants                      |
| Information hiding          | Isolate implementation decisions                           |
| Representation independence | Replace implementations without breaking clients           |
| Dependency management       | Control compile-time and runtime relationships             |
| Coupling                    | Identify structural, semantic and operational dependencies |
| Cohesion                    | Group responsibilities around coherent purposes            |
| SOLID                       | Apply object-oriented design principles appropriately      |
| Architecture mathematics    | Calculate dependency and modularity metrics                |
| Change propagation          | Analyze the blast radius of modifications                  |
| Component decomposition     | Identify appropriate module and service boundaries         |
| Verification                | Enforce architectural rules using automated tests          |

# **3. Terminology and Foundational Concepts**

## **3.1. Fundamental terminology**

| Term                        | Definition                                                                              |
| --------------------------- | --------------------------------------------------------------------------------------- |
| Abstraction                 | A representation emphasizing relevant properties while suppressing others               |
| Encapsulation               | Packaging state and behavior behind controlled access boundaries                        |
| Information hiding          | Concealing design decisions likely to change                                            |
| Interface                   | A defined interaction surface between components                                        |
| Contract                    | Behavioral obligations and guarantees associated with an interface                      |
| Implementation              | Internal mechanisms that realize a contract                                             |
| Module                      | A logically bounded unit of software organization                                       |
| Component                   | A compositional software unit with defined responsibilities and interfaces              |
| Dependency                  | A relationship in which one element relies on another                                   |
| Coupling                    | The nature or degree of interdependence between elements                                |
| Cohesion                    | The degree to which responsibilities within an element belong together                  |
| Modularity                  | Organization of software into meaningful, controlled units                              |
| Separation of concerns      | Distinguishing responsibilities to reduce unnecessary interference                      |
| Connascence                 | A relationship in which changes to one element require corresponding changes to another |
| Architectural erosion       | Progressive divergence from intended architectural rules                                |
| Representation independence | Ability to change internal representation while preserving observable behavior          |

## **3.2. Abstraction versus encapsulation versus information hiding**

These concepts are related but not interchangeable.

Consider a bank account.

```csharp
public interface IBankAccount
{
    decimal GetBalance();

    void Deposit(decimal amount);

    bool TryWithdraw(decimal amount);
}
```

The interface is an abstraction of account behavior.

A concrete implementation might store its balance in:

- A private field.
- A SQL Server database.
- An append-only ledger.
- A remote core banking platform.

Encapsulation controls how callers interact with that implementation.

Information hiding prevents callers from depending on the chosen storage representation.

| Concept            | Fundamental question                                            |
| ------------------ | --------------------------------------------------------------- |
| Abstraction        | What should the caller understand?                              |
| Encapsulation      | What may the caller access or modify?                           |
| Information hiding | Which implementation decisions should the caller not depend on? |

## **3.3. Interface versus contract**

An interface describes the available operations and their type signatures.

```csharp
public interface ITransferService
{
    Task TransferAsync(
        Guid source,
        Guid destination,
        decimal amount);
}
```

The signature does not establish whether:

- Negative amounts are rejected.
- The operation is atomic.
- Duplicate requests are safe.
- The transfer is durably committed before returning.
- Cancellation guarantees that no money moved.

These are behavioral contract questions.

An interface without meaningful behavioral semantics can still produce strong and dangerous semantic coupling.

## **3.4. Separation of concerns**

A concern is a particular aspect of system behavior or design.

Examples include authentication, authorization, transaction processing, persistence, caching, auditing and observability.

A single payment operation may involve all of them, but they need not be implemented as one inseparable block of code.

Separation of concerns does not require a separate microservice for every concern. It can be achieved using functions, classes, modules, libraries, middleware or deployment boundaries.

# **4. Conceptual Mental Models**

## **4.1. Abstraction levels**

A banking transfer can be understood at several abstraction levels.

**Level 1 — Business**

Transfer SGD 300 between customer accounts.

**Level 2 — System**

Payment, authorization, ledger and notification components.

**Level 3 — Application**

Commands, domain services, interfaces and transaction orchestration.

**Level 4 — Implementation**

C# objects, SQL statements, locks and data structures.

**Level 5 — Runtime**

.NET execution, threads, memory allocation and system calls.

**Level 6 — Hardware**

CPU instructions, caches, memory and persistent storage.

Each level hides details from the level above it.

A business analyst does not need to understand CPU cache coherence to specify a transfer. A runtime engineer does not need to understand every banking product to optimize memory allocation.

Nevertheless, architects must understand when lower-level details affect higher-level guarantees.

For example, database durability configuration can affect whether a successful payment response actually guarantees persistence.

## **4.2. Types of abstraction**

| Abstraction                | Example                                      |
| -------------------------- | -------------------------------------------- |
| Data abstraction           | Stack, queue, account, ledger                |
| Procedural abstraction     | `CalculateInterest()`                        |
| Behavioral abstraction     | Payment processor contract                   |
| Control abstraction        | Iterator, async/await                        |
| Resource abstraction       | File system, database connection             |
| Communication abstraction  | HTTP client, message publisher               |
| Architectural abstraction  | Service, bounded context, deployment unit    |
| Infrastructure abstraction | Container, virtual machine, managed database |

## **4.3. Abstract data types**

An abstract data type (ADT) is defined by its values and operations rather than its physical representation.

For a stack:

```plaintext
Stack:
    Push(x)
    Pop()
    Peek()
    IsEmpty()
```

Possible representations include:

```plaintext
Array-based stack

Index:    0    1    2    3
        [ A ][ B ][ C ][   ]
                    ↑
                   Top
```

```plaintext
Linked stack

Top → C → B → A → null
```

Both implementations can satisfy the same LIFO contract.

The client need not depend on whether the stack uses an array or linked nodes.

This principle extends directly to system architecture.

## **4.4. Leaky abstractions**

An abstraction is leaky when hidden implementation characteristics become observable or important to its clients.

| Abstraction          | Implementation detail that may leak         |
| -------------------- | ------------------------------------------- |
| Database repository  | Query translation and transaction semantics |
| Distributed cache    | Eviction and stale values                   |
| Remote service proxy | Network latency and partial failures        |
| Virtual machine      | Hardware contention                         |
| Cloud object storage | Request latency and consistency semantics   |
| ORM                  | N+1 queries and generated SQL               |
| Async operation      | Scheduling and cancellation behavior        |

For example:

```csharp
var customer = repository.GetCustomer(id);
```

This operation might take 50 nanoseconds for an in-memory lookup or 50 milliseconds for a remote database query.

The type signature hides that difference.

A good abstraction should hide irrelevant implementation details while exposing important behavioral and operational guarantees.

## **4.5. Encapsulation as a correctness boundary**

In Lesson 007, we established the invariant:

\\[ Balance \geq 0 \\]

Poor encapsulation:

```csharp
public sealed class Account
{
    public decimal Balance { get; set; }
}
```

Better encapsulation:

```csharp
public sealed class Account
{
    public decimal Balance { get; private set; }

    public Account(decimal openingBalance)
    {
        if (openingBalance < 0)
            throw new ArgumentOutOfRangeException(
                nameof(openingBalance));

        Balance = openingBalance;
    }

    public bool TryWithdraw(decimal amount)
    {
        if (amount <= 0 || amount > Balance)
            return false;

        Balance -= amount;

        return true;
    }
}
```

The second design reduces the number of paths through which the invariant can be violated.

It is still a single-threaded domain model. Encapsulation does not independently provide thread safety, transaction isolation or distributed consistency.

## **4.6. Information hiding and likely changes**

David Parnas's approach to modular decomposition emphasizes hiding design decisions that are likely to change.

Consider a banking fee calculation.

Potential changes include:

| Design decision                     | Likelihood of independent change |
| ----------------------------------- | -------------------------------- |
| Fee formula                         | High                             |
| Customer tier rules                 | High                             |
| Promotional discounts               | High                             |
| Database connection implementation  | Independent                      |
| Notification provider               | Independent                      |
| Double-entry accounting requirement | Relatively stable                |

A module boundary should often follow a coherent design decision or business capability rather than merely the chronological steps of an algorithm.

## **4.7. Representation independence**

Two implementations are representation-independent with respect to an interface when clients cannot distinguish them through the observations permitted by the contract.

For example:

The implementations are substitutable only if they satisfy the required contract.

A stale ledger projection is not automatically interchangeable with an authoritative account reader when current balance accuracy is required.

# **5. Mathematical Foundations and Formal Definitions**

## **5.1. Abstraction functions**

Let:

\\[ C=\text{set of concrete representation states} \\]

\\[ A=\text{set of abstract states} \\]

An abstraction function maps valid concrete representations into abstract values:

\\[ \alpha:C\rightarrow A \\]

For an array-backed stack:

\\[ c=([10,20,30,0,0],3) \\]

The abstract stack is:

\\[ \alpha(c)=\langle10,20,30\rangle \\]

The unused array capacity is not part of the abstract stack value.

## **5.2. Representation invariants**

A representation invariant defines which concrete states are valid.

For an array-backed stack:

\\[ RI(c)=0\leq count\leq capacity \\]

Additional conditions may constrain the active elements.

A correct implementation must preserve:

\\[ RI(c)\land Pre(c,x) \Rightarrow RI(f_C(c,x)) \\]

Where \\(f_C\\) is the concrete implementation of an operation.

## **5.3. Correct abstraction implementation**

A concrete operation correctly implements an abstract operation when:

\\[ \boxed{ \alpha(f_C(c,x)) = f_A(\alpha(c),x) } \\]

This is a commutative diagram.

It provides a formal foundation for representation independence.

## **5.4. Dependency graph**

A software architecture can be modeled as a directed graph:

\\[ G=(V,E) \\]

Where:

- \\(V\\) is the set of software components.
- \\(E\\) is the set of directed dependencies.

Define:

\\[ (u,v)\in E \\]

to mean that component \\(u\\) depends on component \\(v\\).

For example:

```plaintext
Payment API → Payment Service
Payment Service → Ledger
Payment Service → Fee Policy
Ledger → Database Adapter
```

The dependency direction is from consumer to supplier.

## **5.5. Maximum dependency count**

For \\(n\\) components, excluding self-dependencies, the maximum number of directed dependencies is:

\\[ E\_{max}=n(n-1) \\]

For 100 components:

\\[ E\_{max}=100(99)=9900 \\]

For an undirected relationship graph:

\\[ E\_{max}=\frac{n(n-1)}{2} \\]

These formulas illustrate why unrestricted interconnection becomes difficult to manage.

## **5.6. Dependency density**

Define directed dependency density:

\\[ D=\frac{|E|}{|V|(|V|-1)} \\]

For a graph containing 10 modules and 18 directed dependencies:

\\[ D=\frac{18}{10(9)}=0.2 \\]

Density is a structural indicator, not a direct measurement of architectural quality.

**Dependency complexity calculator**

Components

## **20**

Dependency density

## **15%**

Maximum directed edges

# **380**

Estimated actual edges

# **57**

Assumes a simple directed graph without self-loops.

## **5.7. Afferent and efferent coupling**

Robert C. Martin's package metrics distinguish incoming and outgoing dependencies.

### **Afferent coupling — Ca**

The number of distinct external units that depend on a particular unit.

\\[ C_a(v)=|\\{u:(u,v)\in E\\}| \\]

### **Efferent coupling — Ce**

The number of distinct external units on which the particular unit depends.

\\[ C_e(v)=|\\{u:(v,u)\in E\\}| \\]

The unit of analysis may be a class, namespace, assembly or module. It must be defined consistently.

## **5.8. Instability metric**

\\[ \boxed{I=\frac{C_e}{C_a+C_e}} \\]

Where:

\\[ 0\leq I\leq1 \\]

| Value | Interpretation                               |
| ----- | -------------------------------------------- |
| 0     | Maximally stable by this structural metric   |
| 0.5   | Balanced incoming and outgoing dependencies  |
| 1     | Maximally unstable by this structural metric |

If both Ca and Ce are zero, the ratio is undefined. Some tools report zero by convention.

For the payment module:

\\[ I=\frac{2}{3+2}=0.4 \\]

Here, stability refers to dependency structure and resistance to change, not uptime or operational reliability.

## **5.9. Abstractness metric**

\\[ \boxed{A=\frac{N_a}{N_c}} \\]

Where:

- \\(N_a\\): number of abstract classes and interfaces.
- \\(N_c\\): total counted types, including abstract types.

For a package with 12 interfaces or abstract classes among 20 types:

\\[ A=\frac{12}{20}=0.6 \\]

A package containing no counted types has an undefined ratio.

Abstractness is not a measure of abstraction quality. Creating unnecessary interfaces can artificially increase the metric.

## **5.10. Distance from the main sequence**

Martin's main sequence is:

\\[ A+I=1 \\]

A normalized distance metric is:

\\[ \boxed{D=|A+I-1|} \\]

The literal perpendicular Euclidean distance is:

\\[ D\_{\perp}=\frac{|A+I-1|}{\sqrt{2}} \\]

The normalized version is commonly used in architecture tooling.

**Interactive architecture metrics laboratory**

Afferent coupling (Ca)

**8**

Efferent coupling (Ce)

**2**

Abstractness (A)

**0.30**

Instability

# **0.20**

Abstractness

# **0.30**

Distance

# **0.50**

These are heuristic design metrics, not mandatory architectural targets.

### **Zone of pain**

A package is highly depended upon but contains mostly concrete implementation details.

Changing it may affect many consumers.

### **Zone of uselessness**

A package is highly abstract but has few consumers.

It may represent speculative or unnecessary abstractions.

Neither zone automatically proves a design defect. Stable concrete value types and intentionally isolated abstractions can be appropriate.

## **5.11. Lack of cohesion of methods — LCOM**

LCOM is a family of metrics rather than one universal formula.

### **Chidamber-Kemerer LCOM**

Let \\(F_i\\) represent the instance fields accessed by method \\(M_i\\).

Define:

\\[ P=\\{(i,j):i\<j,\ F_i\cap F_j=\varnothing\\} \\]

\\[ Q=\\{(i,j):i\<j,\ F_i\cap F_j\neq\varnothing\\} \\]

Then:

\\[ \boxed{LCOM=\max(|P|-|Q|,0)} \\]

A larger value can indicate that a class contains methods operating on unrelated state.

### **Henderson-Sellers LCOM**

For \\(m\\) methods and \\(a\\) attributes, let \\(\mu(A_j)\\) count the methods accessing attribute \\(j\\).

\\[ LCOM\_{HS}= \frac{ m-\frac{1}{a}\sum\_{j=1}^{a}\mu(A_j) }{ m-1 } \\]

This formula requires \\(m>1\\) and \\(a>0\\).

Different tools count constructors, inherited fields, accessors and static methods differently. Metric comparisons require consistent definitions.

# **6. Internal Architecture and Component Mechanisms**

## **6.1. Encapsulation boundaries in C#/.NET**

C# provides several access modifiers that help establish implementation boundaries.

| Modifier             | Accessibility                                                        |
| -------------------- | -------------------------------------------------------------------- |
| `public`             | Wherever the containing type is accessible                           |
| `private`            | Within the containing type                                           |
| `protected`          | Containing type and derived types, subject to access rules           |
| `internal`           | Within the same assembly                                             |
| `protected internal` | Same assembly or derived types                                       |
| `private protected`  | Derived types within the same assembly, including the declaring type |
| `file`               | Top-level type restricted to its source file                         |

These mechanisms operate at different structural levels.

Access modifiers help enforce software design rules. They are not security isolation boundaries against arbitrary code executing with sufficient privileges in the same process.

## **6.2. Mutable representation exposure**

Consider:

```csharp
public sealed class Ledger
{
    private readonly List<string> _entries = new();

    public List<string> Entries => _entries;
}
```

Although `_entries` is private, the public property exposes the original mutable collection.

A caller can execute:

```csharp
ledger.Entries.Clear();
```

The ledger has leaked its internal representation.

A better implementation:

```csharp
public sealed class Ledger
{
    private readonly List<string> _entries = new();

    public IReadOnlyList<string> GetEntries()
    {
        return _entries.ToArray();
    }

    public void Append(string entry)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(entry);

        _entries.Add(entry);
    }
}
```

The returned array is a snapshot. Modifying that array does not modify the ledger's internal collection.

Simply returning `IReadOnlyList<T>` is not always sufficient if the underlying mutable object remains accessible through casting or other references.

For concurrent access, snapshot creation and mutation also require appropriate synchronization.

## **6.3. Compile-time dependencies**

A compile-time dependency exists when source code or compiled metadata refers to another type, assembly or contract.

```csharp
public sealed class PaymentService
{
    private readonly SqlLedgerRepository _repository;

    public PaymentService(SqlLedgerRepository repository)
    {
        _repository = repository;
    }
}
```

`PaymentService` directly depends on the concrete repository type.

Changing the repository's public interface may require recompilation or modification of its consumers.

## **6.4. Runtime dependencies**

A runtime dependency exists when execution requires another component or resource.

```csharp
public sealed class PaymentService
{
    private readonly ILedgerRepository _repository;

    public PaymentService(ILedgerRepository repository)
    {
        _repository = repository;
    }
}
```

The compile-time dependency is now on `ILedgerRepository`.

At runtime, the object might be:

```plaintext
SqlLedgerRepository
InMemoryLedgerRepository
RemoteLedgerRepository
```

The runtime dependency still exists.

Dependency inversion changes the direction and nature of source-code dependencies. It does not eliminate runtime requirements.

## **6.5. Dependency classifications by lifecycle**

| Dependency                | Example                                    |
| ------------------------- | ------------------------------------------ |
| Compile-time              | C# project reference                       |
| Link/load-time            | Required assembly or native library        |
| Startup-time              | Required configuration or credential       |
| Runtime                   | Database query or service call             |
| Deployment-time           | Required database schema migration         |
| Data dependency           | Consumer relies on producer's schema       |
| Operational dependency    | Services share infrastructure or capacity  |
| Organizational dependency | Changes require coordination between teams |

A system may have very little compile-time coupling while remaining highly coupled operationally.

## **6.6. Dependency inversion principle**

The dependency inversion principle states that high-level policy should not depend directly on low-level implementation details. Both should depend on suitable abstractions.

### **Before dependency inversion**

### **After dependency inversion**

The application core defines the behavior it requires. Infrastructure implements that behavior.

This is the foundation of ports-and-adapters architecture and Clean Architecture.

## **6.7. Dependency injection**

Dependency injection (DI) supplies a component's dependencies from outside that component.

It is one mechanism for implementing inversion of control.

| Technique             | Description                                                |
| --------------------- | ---------------------------------------------------------- |
| Constructor injection | Dependencies supplied during construction                  |
| Method injection      | Dependencies supplied to a particular operation            |
| Property injection    | Dependencies assigned through properties                   |
| Factory injection     | A factory supplies dependencies when needed                |
| Service locator       | Component explicitly requests dependencies from a registry |

Constructor injection is generally a useful default for mandatory dependencies because it makes them explicit.

```csharp
public sealed class PaymentService
{
    private readonly IFeePolicy _feePolicy;

    public PaymentService(IFeePolicy feePolicy)
    {
        _feePolicy = feePolicy
            ?? throw new ArgumentNullException(
                nameof(feePolicy));
    }
}
```

Dependency injection does not require a DI container.

Manual construction is sufficient:

```csharp
IFeePolicy policy = new StandardFeePolicy();

var service = new PaymentService(policy);
```

## **6.8. .NET dependency injection lifetimes**

| Lifetime  | Typical behavior                             |
| --------- | -------------------------------------------- |
| Transient | New instance for each resolution             |
| Scoped    | One instance per dependency injection scope  |
| Singleton | One instance per root container registration |

In ASP.NET Core, a request normally receives its own scope.

A captive dependency occurs when a longer-lived component retains a dependency intended to have a shorter lifetime.

For example, injecting a scoped EF Core `DbContext` directly into a singleton can create lifetime and concurrency problems.

DI container scope validation helps detect some of these errors.

## **6.9. Dependency inversion versus dependency injection**

| Principle or technique | Purpose                                                     |
| ---------------------- | ----------------------------------------------------------- |
| Dependency inversion   | Control architectural dependency direction                  |
| Inversion of control   | Transfer control over a responsibility to another mechanism |
| Dependency injection   | Supply dependencies externally                              |
| DI container           | Automate object construction and lifetime management        |

Injecting a concrete `SqlConnection` into a high-level domain service is dependency injection, but it does not necessarily satisfy dependency inversion.

# **7. Detailed Classifications, Algorithms and Execution Flows**

## **7.1. Classical coupling classifications**

Classical structured-design literature identifies several forms of coupling.

A commonly used ordering, from stronger to weaker structural coupling, is:

**Content coupling**

Depends on or modifies another component's internals

**Common coupling**

Shares mutable global state

**External coupling**

Depends on an externally imposed format or protocol

**Control coupling**

Passes instructions controlling another component's logic

**Stamp coupling**

Passes a composite structure when only part is needed

**Data coupling**

Passes only required data through explicit parameters

**Message coupling**

Communicates through defined messages or public contracts

The ordering is a useful teaching model, not a universal ranking for all distributed or object-oriented systems.

## **7.2. Content coupling**

Content coupling occurs when one component relies directly on the internal implementation of another.

Example:

```csharp
// Payment module directly modifies
// the internal database table of Ledger.

await connection.ExecuteAsync("""
    UPDATE LedgerInternalState
    SET Balance = Balance - @Amount
    WHERE AccountId = @Id
    """);
```

If the ledger owns that table, the payment module has bypassed its implementation boundary.

Consequences include:

- Broken ledger invariants.
- Difficult schema evolution.
- Hidden transaction dependencies.
- Inability to change the ledger representation independently.

A better design uses an authoritative ledger posting operation.

```csharp
await ledger.PostTransferAsync(command);
```

## **7.3. Common coupling**

Common coupling occurs when multiple components share mutable global state.

```csharp
public static class GlobalBankState
{
    public static decimal DailyTransferTotal;
}
```

Several services might update the same field:

```csharp
GlobalBankState.DailyTransferTotal += amount;
```

Problems include hidden dependencies, race conditions, unpredictable tests and unclear ownership.

An explicitly owned shared state service can be appropriate, but its concurrency and behavioral contracts must be defined.

## **7.4. External coupling**

External coupling occurs when components depend on externally imposed formats, devices, protocols or standards.

Examples:

| External dependency | Banking example            |
| ------------------- | -------------------------- |
| File format         | Settlement CSV file        |
| Message standard    | ISO 20022                  |
| Protocol            | HTTP or FIX                |
| Device interface    | ATM hardware               |
| External API        | Payment network            |
| Regulatory schema   | Mandatory reporting format |

External coupling cannot always be removed.

An adapter can contain its impact:

```plaintext
External ISO 20022 message
           ↓
ISO 20022 adapter
           ↓
Internal payment command
           ↓
Payment domain
```

The domain remains coupled to the meaning of external transactions, but need not depend on every detail of their wire representation.

## **7.5. Control coupling**

Control coupling occurs when a caller passes information that dictates another component's internal processing path.

```csharp
public decimal CalculateFee(
    decimal amount,
    int mode)
{
    return mode switch
    {
        1 => amount * 0.01m,
        2 => amount * 0.005m,
        3 => 0m,
        _ => throw new ArgumentException()
    };
}
```

The caller must understand the meaning of internal mode values.

An alternative:

```csharp
public interface IFeePolicy
{
    decimal Calculate(decimal amount);
}
```

```csharp
public sealed class PremiumFeePolicy : IFeePolicy
{
    public decimal Calculate(decimal amount)
        => amount * 0.005m;
}
```

Not every Boolean or enum parameter is harmful. A parameter representing a genuine domain choice can be appropriate. The problem is exposing internal control decisions unnecessarily.

## **7.6. Stamp coupling**

Stamp coupling, also called data-structured coupling, occurs when a component receives a composite structure but requires only a subset of its fields.

```csharp
public decimal CalculateFee(Customer customer)
{
    return customer.IsPremium ? 0m : 5m;
}
```

The method depends on the entire `Customer` type even though it only requires premium status.

An alternative:

```csharp
public decimal CalculateFee(bool isPremium)
{
    return isPremium ? 0m : 5m;
}
```

For more complex operations, a focused domain value object may be better than a long list of primitive parameters.

## **7.7. Data coupling**

Data coupling occurs when components communicate through explicitly required data.

```csharp
decimal CalculateInterest(
    decimal principal,
    decimal annualRate,
    int days)
{
    return principal * annualRate * days / 365;
}
```

The method requires only the data needed for the calculation.

However, it still has semantic assumptions:

- `annualRate` is a fractional rate, not a percentage integer.
- `days` uses the specified day-count convention.
- The monetary rounding policy is defined elsewhere or in the contract.

Data coupling does not eliminate semantic coupling.

## **7.8. Message coupling**

Message coupling occurs when components interact through messages or public behavioral contracts rather than accessing internal implementation.

```json
{
  "eventType": "PaymentPosted",
  "eventVersion": 1,
  "paymentId": "PAY-1001",
  "amountMinor": 30000,
  "currency": "SGD"
}
```

The producer does not need to know every consumer.

However, the consumer still depends on:

- Event meaning.
- Schema compatibility.
- Delivery guarantees.
- Ordering assumptions.
- Identifier semantics.

Message-based communication reduces some forms of coupling while potentially introducing others.

## **7.9. Temporal coupling**

Temporal coupling occurs when components must interact at particular times or in a particular sequence.

### **Availability-related temporal coupling**

A durable broker can reduce the need for producer and consumer to be simultaneously available.

It does not remove the need for eventual consumer availability or broker durability.

### **Sequence-related temporal coupling**

```csharp
processor.Initialize();

processor.Configure();

processor.Execute();

processor.Dispose();
```

The caller must follow a required sequence.

This is sometimes necessary, but invalid sequences should be difficult to express or explicitly rejected.

## **7.10. Spatial coupling**

Spatial coupling describes dependence on the location, identity or topology of another component.

Strong spatial coupling:

```csharp
var client = new HttpClient
{
    BaseAddress =
        new Uri("http://10.0.0.25:8080")
};
```

The application depends on a particular network location.

Possible reductions include:

- DNS names.
- Service discovery.
- Load balancers.
- Configuration-based endpoints.
- Broker-based message routing.

Location transparency should not conceal important network failure semantics.

## **7.11. Semantic coupling**

Semantic coupling occurs when components depend on a shared understanding of meaning.

Consider:

```json
{
  "balance": 1000
}
```

Questions arise:

| Question               | Possible interpretation      |
| ---------------------- | ---------------------------- |
| What currency?         | SGD, USD or another currency |
| What unit?             | Dollars or cents             |
| What balance?          | Available, current or ledger |
| What time?             | Current or end-of-day        |
| Does it include holds? | Yes or no                    |
| Is it authoritative?   | Primary state or projection  |

A better contract:

```json
{
  "availableBalanceMinor": 100000,
  "currency": "SGD",
  "asOf": "2026-01-01T10:00:00Z"
}
```

Even this contract requires documented semantics concerning freshness, pending authorizations and rounding.

Semantic coupling is particularly important in enterprise banking because two technically compatible systems can interpret financial data differently.

## **7.12. Additional architectural coupling dimensions**

| Coupling dimension      | Example                                                   |
| ----------------------- | --------------------------------------------------------- |
| Deployment coupling     | Two services must be released together                    |
| Version coupling        | Consumer requires an exact producer version               |
| Schema coupling         | Services share database tables                            |
| Transaction coupling    | Operations must commit together                           |
| Failure coupling        | One component's failure prevents another from functioning |
| Resource coupling       | Components compete for a shared thread pool               |
| Security coupling       | Multiple services depend on one identity authority        |
| Organizational coupling | Teams require synchronized approval and delivery          |
| Configuration coupling  | Services require matching configuration values            |

These dimensions often matter more at system scale than classical class-level coupling.

## **7.13. Classical cohesion classifications**

Cohesion concerns the internal organization of a component.

**Functional cohesion**

Everything contributes to one coherent function

**Sequential cohesion**

One operation's output feeds the next

**Communicational cohesion**

Operations work on the same data

**Procedural cohesion**

Operations follow a required procedure

**Temporal cohesion**

Operations happen at the same time

**Logical cohesion**

Operations belong to a broad logical category

**Coincidental cohesion**

Unrelated operations grouped arbitrarily

This traditional ordering is most useful for reasoning about procedures and modules. Object-oriented and domain-driven designs also emphasize informational and domain cohesion.

## **7.14. Coincidental cohesion**

Unrelated functions are grouped without a meaningful common purpose.

```csharp
public static class CommonUtils
{
    public static decimal CalculateInterest() => 0m;

    public static void SendEmail() { }

    public static string EncryptPassword() => "";

    public static void DeleteTemporaryFiles() { }
}
```

The class becomes a miscellaneous collection of responsibilities.

Changes in unrelated business and infrastructure concerns accumulate in the same module.

## **7.15. Logical cohesion**

Operations are grouped because they belong to a broad logical category.

```csharp
public sealed class NotificationManager
{
    public void Send(string type, string message)
    {
        switch (type)
        {
            case "email":
                // Send email.
                break;

            case "sms":
                // Send SMS.
                break;

            case "push":
                // Send push notification.
                break;
        }
    }
}
```

This may evolve into control coupling as callers choose internal modes.

A strategy-based implementation can isolate independently changing delivery mechanisms.

## **7.16. Temporal cohesion**

Operations are grouped because they occur at the same time.

```csharp
public void InitializeApplication()
{
    LoadConfiguration();
    InitializeLogging();
    WarmCache();
    ConnectToDatabase();
}
```

This is a legitimate form of cohesion for application startup orchestration.

The orchestration module should not necessarily implement all those underlying responsibilities itself.

## **7.17. Procedural cohesion**

Operations are grouped because they must follow a particular procedure.

```csharp
public void ProcessPayment()
{
    ValidateRequest();
    CheckAuthorization();
    PostLedger();
    SendConfirmation();
}
```

The procedure defines an execution order.

The underlying validation, authorization, ledger and notification mechanisms may still belong to distinct modules.

## **7.18. Communicational cohesion**

Operations are grouped because they use the same data.

```csharp
public sealed class CustomerProfile
{
    public string Name { get; private set; } = "";

    public string Email { get; private set; } = "";

    public void ChangeName(string name)
        => Name = name;

    public void ChangeEmail(string email)
        => Email = email;
}
```

The operations work on the same customer profile.

Shared data alone is not sufficient to justify combining all customer-related responsibilities into one giant class.

## **7.19. Sequential cohesion**

Operations are grouped because one operation produces the input for another.

```plaintext
Raw settlement file
        ↓
Parse records
        ↓
Normalize records
        ↓
Validate records
        ↓
Reconcile records
```

This is common in ETL, stream processing and data pipelines.

Each stage may be independently implemented while the pipeline retains sequential cohesion.

## **7.20. Functional cohesion**

Every element contributes to one clearly defined purpose.

```csharp
public static class JournalBalanceValidator
{
    public static bool IsBalanced(
        decimal totalDebits,
        decimal totalCredits)
    {
        return totalDebits == totalCredits;
    }
}
```

The responsibility is narrowly defined.

Functional cohesion does not require every class to contain only one method.

A cohesive ledger module may contain many operations if they collectively protect ledger semantics and invariants.

## **7.21. Informational cohesion**

Informational cohesion describes a module containing multiple operations around a well-defined data abstraction, each with its own entry point.

For example:

```plaintext
Account
    Deposit()
    Withdraw()
    Freeze()
    GetAvailableBalance()
```

These operations share the account abstraction and its invariants.

This form of cohesion is particularly important in object-oriented design and abstract data types.

# **8. Internal Architecture Diagrams**

## **8.1. Coupling and cohesion matrix**

The upper-left quadrant is a useful general design objective.

However, highly cohesive components may legitimately require strong coordination when they jointly enforce an invariant.

## **8.2. Tightly coupled layered architecture**

\#chatgpt-mermaid-\_r_98a\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_98a\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98a\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98a\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_98a\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_98a\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_98a\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_98a\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_98a\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_98a\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98a\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98a\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_98a\_ p{margin:0;}#chatgpt-mermaid-\_r_98a\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_98a\_ .label text,#chatgpt-mermaid-\_r_98a\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ .node rect,#chatgpt-mermaid-\_r_98a\_ .node circle,#chatgpt-mermaid-\_r_98a\_ .node ellipse,#chatgpt-mermaid-\_r_98a\_ .node polygon,#chatgpt-mermaid-\_r_98a\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ .rough-node .label text,#chatgpt-mermaid-\_r_98a\_ .node .label text,#chatgpt-mermaid-\_r_98a\_ .image-shape .label,#chatgpt-mermaid-\_r_98a\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_98a\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ .rough-node .label,#chatgpt-mermaid-\_r_98a\_ .node .label,#chatgpt-mermaid-\_r_98a\_ .image-shape .label,#chatgpt-mermaid-\_r_98a\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_98a\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_98a\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98a\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98a\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_98a\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98a\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98a\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98a\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_98a\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_98a\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98a\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_98a\_ .icon-shape,#chatgpt-mermaid-\_r_98a\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98a\_ .icon-shape p,#chatgpt-mermaid-\_r_98a\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_98a\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_98a\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98a\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_98a\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_98a\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_98a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_98a\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_98a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_98a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98a\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_98a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98a\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98a\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98a\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_98a\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_98a\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ .node rect,#chatgpt-mermaid-\_r_98a\_ .node circle,#chatgpt-mermaid-\_r_98a\_ .node ellipse,#chatgpt-mermaid-\_r_98a\_ .node polygon,#chatgpt-mermaid-\_r_98a\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98a\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_98a\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_98a\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_98a\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98a\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Presentation LayerApplication LayerDomain LayerData Access LayerSQL Server

In this example, the domain directly depends on persistence implementation.

A database change may therefore affect domain code.

Layering alone does not guarantee dependency inversion.

## **8.3. Ports-and-adapters architecture**

\#chatgpt-mermaid-\_r_98b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_98b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98b\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_98b\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_98b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_98b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_98b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_98b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_98b\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98b\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_98b\_ p{margin:0;}#chatgpt-mermaid-\_r_98b\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_98b\_ .label text,#chatgpt-mermaid-\_r_98b\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ .node rect,#chatgpt-mermaid-\_r_98b\_ .node circle,#chatgpt-mermaid-\_r_98b\_ .node ellipse,#chatgpt-mermaid-\_r_98b\_ .node polygon,#chatgpt-mermaid-\_r_98b\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .rough-node .label text,#chatgpt-mermaid-\_r_98b\_ .node .label text,#chatgpt-mermaid-\_r_98b\_ .image-shape .label,#chatgpt-mermaid-\_r_98b\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_98b\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .rough-node .label,#chatgpt-mermaid-\_r_98b\_ .node .label,#chatgpt-mermaid-\_r_98b\_ .image-shape .label,#chatgpt-mermaid-\_r_98b\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_98b\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_98b\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98b\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98b\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_98b\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98b\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98b\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98b\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_98b\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_98b\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98b\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_98b\_ .icon-shape,#chatgpt-mermaid-\_r_98b\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98b\_ .icon-shape p,#chatgpt-mermaid-\_r_98b\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_98b\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_98b\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98b\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_98b\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_98b\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98b\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98b\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_98b\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_98b\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .node rect,#chatgpt-mermaid-\_r_98b\_ .node circle,#chatgpt-mermaid-\_r_98b\_ .node ellipse,#chatgpt-mermaid-\_r_98b\_ .node polygon,#chatgpt-mermaid-\_r_98b\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_98b\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_98b\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_98b\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP AdapterInbound Application PortScheduled Job AdapterApplication Use CasesDomain ModelOutbound Ledger PortSQL Server AdapterIn-Memory AdapterSQL ServerImplementsImplements

The arrows toward the application port represent source-code dependencies or implementation relationships.

At runtime, the application can invoke the SQL adapter through the outbound port.

Compile-time dependency direction and runtime call direction need not be identical.

## **8.4. Composition root**

The composition root is the location where concrete components are assembled.

\#chatgpt-mermaid-\_r_98c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_98c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98c\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_98c\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_98c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_98c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_98c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_98c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_98c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98c\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_98c\_ p{margin:0;}#chatgpt-mermaid-\_r_98c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_98c\_ .label text,#chatgpt-mermaid-\_r_98c\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ .node rect,#chatgpt-mermaid-\_r_98c\_ .node circle,#chatgpt-mermaid-\_r_98c\_ .node ellipse,#chatgpt-mermaid-\_r_98c\_ .node polygon,#chatgpt-mermaid-\_r_98c\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ .rough-node .label text,#chatgpt-mermaid-\_r_98c\_ .node .label text,#chatgpt-mermaid-\_r_98c\_ .image-shape .label,#chatgpt-mermaid-\_r_98c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_98c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ .rough-node .label,#chatgpt-mermaid-\_r_98c\_ .node .label,#chatgpt-mermaid-\_r_98c\_ .image-shape .label,#chatgpt-mermaid-\_r_98c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_98c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_98c\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98c\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98c\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_98c\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98c\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98c\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_98c\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_98c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_98c\_ .icon-shape,#chatgpt-mermaid-\_r_98c\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98c\_ .icon-shape p,#chatgpt-mermaid-\_r_98c\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_98c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_98c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_98c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_98c\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_98c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_98c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_98c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_98c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_98c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_98c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_98c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ .node rect,#chatgpt-mermaid-\_r_98c\_ .node circle,#chatgpt-mermaid-\_r_98c\_ .node ellipse,#chatgpt-mermaid-\_r_98c\_ .node polygon,#chatgpt-mermaid-\_r_98c\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_98c\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_98c\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_98c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Program.cs CompositionRootPayment ServiceFee Policy ImplementationSQL Ledger AdapterIFeePolicyILedgerPortImplementsImplements

The composition root knows the concrete implementations.

The business application does not need to construct them directly.

## **8.5. Cyclic dependencies**

**Cyclic dependency**

No independent topological ordering.

**Acyclic dependency**

Dependency-first order is possible.

Cycles can make components difficult to build, understand, test and change independently.

Not every runtime communication cycle is an architectural defect. Request-response interactions naturally involve communication in both directions.

The concern here is unwanted dependency cycles between independently intended architectural units.

## **8.6. Modular monolith**

\#chatgpt-mermaid-\_r_98n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_98n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98n\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_98n\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_98n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_98n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_98n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_98n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_98n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98n\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_98n\_ p{margin:0;}#chatgpt-mermaid-\_r_98n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_98n\_ .label text,#chatgpt-mermaid-\_r_98n\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ .node rect,#chatgpt-mermaid-\_r_98n\_ .node circle,#chatgpt-mermaid-\_r_98n\_ .node ellipse,#chatgpt-mermaid-\_r_98n\_ .node polygon,#chatgpt-mermaid-\_r_98n\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ .rough-node .label text,#chatgpt-mermaid-\_r_98n\_ .node .label text,#chatgpt-mermaid-\_r_98n\_ .image-shape .label,#chatgpt-mermaid-\_r_98n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_98n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ .rough-node .label,#chatgpt-mermaid-\_r_98n\_ .node .label,#chatgpt-mermaid-\_r_98n\_ .image-shape .label,#chatgpt-mermaid-\_r_98n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_98n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_98n\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98n\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98n\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_98n\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98n\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98n\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_98n\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_98n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_98n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_98n\_ .icon-shape,#chatgpt-mermaid-\_r_98n\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_98n\_ .icon-shape p,#chatgpt-mermaid-\_r_98n\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_98n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_98n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_98n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_98n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_98n\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_98n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_98n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_98n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_98n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_98n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_98n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_98n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_98n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ .node rect,#chatgpt-mermaid-\_r_98n\_ .node circle,#chatgpt-mermaid-\_r_98n\_ .node ellipse,#chatgpt-mermaid-\_r_98n\_ .node polygon,#chatgpt-mermaid-\_r_98n\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_98n\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_98n\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_98n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_98n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Single Deployment and ProcessApplication HostPayment ModuleAccount ModuleCustomer ModuleLedger Module Public APIRisk ModuleLedger SchemaAccount SchemaCustomer Schema

A modular monolith uses logical boundaries without necessarily introducing network boundaries.

It can provide:

- Independent module responsibilities.
- Controlled interfaces.
- Assembly-level dependency rules.
- Efficient in-process communication.
- Local transactional coordination.

It remains one deployment unit unless explicitly designed otherwise.

## **8.7. Microservice architecture**

\#chatgpt-mermaid-\_r_994\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_994\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_994\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_994\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_994\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_994\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_994\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_994\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_994\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_994\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_994\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_994\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_994\_ p{margin:0;}#chatgpt-mermaid-\_r_994\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_994\_ .label text,#chatgpt-mermaid-\_r_994\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ .node rect,#chatgpt-mermaid-\_r_994\_ .node circle,#chatgpt-mermaid-\_r_994\_ .node ellipse,#chatgpt-mermaid-\_r_994\_ .node polygon,#chatgpt-mermaid-\_r_994\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ .rough-node .label text,#chatgpt-mermaid-\_r_994\_ .node .label text,#chatgpt-mermaid-\_r_994\_ .image-shape .label,#chatgpt-mermaid-\_r_994\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_994\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ .rough-node .label,#chatgpt-mermaid-\_r_994\_ .node .label,#chatgpt-mermaid-\_r_994\_ .image-shape .label,#chatgpt-mermaid-\_r_994\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_994\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_994\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_994\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_994\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_994\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_994\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_994\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_994\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_994\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_994\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_994\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_994\_ .icon-shape,#chatgpt-mermaid-\_r_994\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_994\_ .icon-shape p,#chatgpt-mermaid-\_r_994\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_994\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_994\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_994\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_994\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_994\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_994\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_994\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_994\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_994\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_994\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_994\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_994\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_994\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_994\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_994\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_994\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_994\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_994\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ .node rect,#chatgpt-mermaid-\_r_994\_ .node circle,#chatgpt-mermaid-\_r_994\_ .node ellipse,#chatgpt-mermaid-\_r_994\_ .node polygon,#chatgpt-mermaid-\_r_994\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_994\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_994\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_994\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_994\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_994\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}API GatewayPayment ServiceAccount ServiceLedger ServiceRisk ServiceAccount DatabaseLedger DatabaseRisk DatabaseMessage BrokerNotification ServiceReporting Service

Microservices introduce additional isolation and deployment boundaries.

They also introduce network latency, serialization, partial failures, contract versioning and distributed data consistency problems.

A poorly decomposed microservice architecture may have worse coupling than a well-designed modular monolith.

# **9. Worked Mathematical Examples**

## **9.1. Coupling metric calculation**

Consider the following hypothetical module graph:

```plaintext
API → Payment
API → Customer
Payment → Ledger
Payment → Risk
Payment → Account
Risk → Customer
Account → Ledger
```

Calculate Ca, Ce and instability.

| Module   | Ca | Ce | Instability |
| -------- | -- | -- | ----------- |
| API      | 0  | 2  | 1.000       |
| Payment  | 1  | 3  | 0.750       |
| Customer | 2  | 0  | 0.000       |
| Ledger   | 2  | 0  | 0.000       |
| Risk     | 1  | 1  | 0.500       |
| Account  | 1  | 1  | 0.500       |

Verification:

\\[ \sum C_a=\sum C_e=|E|=7 \\]

Every directed edge contributes one outgoing dependency and one incoming dependency.

## **9.2. Abstractness and main-sequence calculation**

Suppose the packages contain these type counts:

| Module  | Abstract types | Total types | A    | I    | D    |
| ------- | -------------- | ----------- | ---- | ---- | ---- |
| API     | 0              | 8           | 0.00 | 1.00 | 0.00 |
| Payment | 3              | 12          | 0.25 | 0.75 | 0.00 |
| Ledger  | 4              | 10          | 0.40 | 0.00 | 0.60 |
| Risk    | 2              | 5           | 0.40 | 0.50 | 0.10 |
| Account | 3              | 6           | 0.50 | 0.50 | 0.00 |

Ledger has the greatest distance from the main sequence in this example.

That suggests an investigation, not an automatic requirement to add more interfaces.

Its concrete types may be stable domain value objects with appropriate contracts.

## **9.3. LCOM worked example**

Consider a class containing four methods and four fields.

| Method      | balance | status | email | phone |
| ----------- | ------- | ------ | ----- | ----- |
| Withdraw    | 1       | 1      | 0     | 0     |
| Freeze      | 0       | 1      | 0     | 0     |
| ChangeEmail | 0       | 0      | 1     | 0     |
| ChangePhone | 0       | 0      | 0     | 1     |

Number of unordered method pairs:

\\[ \binom{4}{2}=6 \\]

Only Withdraw and Freeze share a field.

Therefore:

\\[ |Q|=1 \\]

\\[ |P|=5 \\]

\\[ LCOM=\max(5-1,0)=4 \\]

The class may combine account financial state with customer contact information.

The metric identifies a possible cohesion problem.

## **9.4. Interactive LCOM laboratory**

**Method-field access matrix**

Toggle which fields each method accesses.

|             | Balance | Status | Email | Phone |
| ----------- | ------- | ------ | ----- | ----- |
| Withdraw    |         |        |       |       |
| Freeze      |         |        |       |       |
| ChangeEmail |         |        |       |       |
| ChangePhone |         |        |       |       |

Disjoint pairs (P)

# **5**

Shared pairs (Q)

# **1**

LCOM

# **4**

Withdraw / Freeze

Shared field

Withdraw / ChangeEmail

Disjoint

Withdraw / ChangePhone

Disjoint

Freeze / ChangeEmail

Disjoint

Freeze / ChangePhone

Disjoint

ChangeEmail / ChangePhone

Disjoint

Reset example

A low LCOM value does not prove high domain cohesion. A class can access one common logging field from every method and still contain unrelated responsibilities.

## **9.5. Graph reachability and change propagation**

Suppose:

```plaintext
API → Payment → Ledger → Database
        ↓
       Risk → Customer
```

If Ledger's public contract changes, its direct consumers may be affected.

The potential impact set includes components that transitively depend on Ledger.

Define:

\\[ Impact(v)= \\{u:u\leadsto v\\} \\]

Where \\(u\leadsto v\\) denotes a directed dependency path from \\(u\\) to \\(v\\).

For the graph above:

\\[ Impact(Ledger)=\\{Payment,API\\} \\]

The database is a dependency of Ledger, not a consumer of Ledger.

## **9.6. Interactive change propagation model**

**Architecture change impact simulator**

Modified componentLedger

Breaking contractCompatible internal change

Potentially affected consumers

# **3**

Blast radius including origin

# **57.1%**

Affected units: Ledger, Payment, Account, API

The breaking-change mode assumes every transitive dependency may propagate the change. Actual impact requires contract and code analysis.

## **9.7. Change propagation probability**

Suppose a change propagates across each dependency with independent probability \\(p\\).

For a single dependency path of length \\(k\\):

\\[ P(\text{propagation along path})=p^k \\]

For \\(p=0.4\\):

| Path length | Probability |
| ----------- | ----------- |
| 1           | 40.00%      |
| 2           | 16.00%      |
| 3           | 6.40%       |
| 4           | 2.56%       |
| 5           | 1.024%      |

For two independent paths with probabilities \\(p_1\\) and \\(p_2\\):

\\[ P(\text{at least one})= 1-(1-p_1)(1-p_2) \\]

Real software changes are rarely independent in this way. Shared schemas, common libraries and coordinated releases can create correlated propagation.

This is an illustrative risk model, not a calibrated prediction of maintenance effort.

# **10. Architectural Alternatives and Trade-off Analysis**

## **10.1. SOLID principles**

SOLID describes five influential object-oriented design principles.

| Principle                 | Primary concern                    |
| ------------------------- | ---------------------------------- |
| S — Single Responsibility | Cohesive reasons for change        |
| O — Open/Closed           | Controlled extensibility           |
| L — Liskov Substitution   | Behavioral compatibility           |
| I — Interface Segregation | Focused client contracts           |
| D — Dependency Inversion  | Architectural dependency direction |

These principles are design heuristics. They should not be applied mechanically.

## **10.2. Single Responsibility Principle — SRP**

A module should have a coherent responsibility or reason for change.

Consider:

```csharp
public sealed class PaymentManager
{
    public void ValidatePayment() { }

    public void CalculateFee() { }

    public void UpdateDatabase() { }

    public void SendEmail() { }

    public void GenerateTaxReport() { }
}
```

Different stakeholders may independently request changes to fee policy, database persistence, customer communications and reporting.

A possible decomposition:

```plaintext
PaymentApplicationService
    Coordinates the use case

FeePolicy
    Owns fee calculation

LedgerPort
    Defines financial posting behavior

NotificationAdapter
    Handles notification delivery

TaxReportingModule
    Owns reporting rules
```

The application service may still coordinate several responsibilities without implementing all of them.

SRP does not mean one class per method.

## **10.3. Open/Closed Principle — OCP**

Software should support appropriate extensions without repeatedly modifying stable policy.

Instead of:

```csharp
public decimal CalculateFee(
    string customerType,
    decimal amount)
{
    return customerType switch
    {
        "Standard" => amount * 0.01m,
        "Premium" => amount * 0.005m,
        "Corporate" => amount * 0.002m,
        _ => throw new ArgumentException()
    };
}
```

Introduce an extension point when independent policy variation justifies it:

```csharp
public interface IFeePolicy
{
    decimal Calculate(decimal amount);
}
```

```csharp
public sealed class CorporateFeePolicy : IFeePolicy
{
    public decimal Calculate(decimal amount)
        => amount * 0.002m;
}
```

The application service can remain unchanged while a new implementation is introduced.

However, a small, stable switch expression may be simpler than a hierarchy of unnecessary classes.

## **10.4. Liskov Substitution Principle — LSP**

If type \\(S\\) is a behavioral subtype of \\(T\\), consumers expecting \\(T\\) should continue to satisfy their specifications when supplied with \\(S\\).

Following Lesson 007:

\\[ P_T\Rightarrow P_S \\]

\\[ Q_S\Rightarrow Q_T \\]

A subtype must not strengthen required preconditions or weaken guaranteed postconditions.

Consider:

```csharp
public interface IWithdrawableAccount
{
    bool TryWithdraw(decimal amount);
}
```

Suppose the contract guarantees that a valid withdrawal succeeds whenever sufficient funds are available.

An implementation that rejects all withdrawals on weekends would violate that contract unless the original specification explicitly permits such restrictions.

A better design might define a separate withdrawal eligibility policy.

LSP also concerns invariants, exceptional behavior and permitted state histories—not merely matching method signatures.

## **10.5. Interface Segregation Principle — ISP**

Clients should not be forced to depend on operations they do not require.

Poor interface:

```csharp
public interface IAccountService
{
    decimal GetBalance(Guid id);

    void Deposit(Guid id, decimal amount);

    void Withdraw(Guid id, decimal amount);

    void Freeze(Guid id);

    void Close(Guid id);

    void GenerateStatement(Guid id);
}
```

A reporting application may only need read operations.

Better:

```csharp
public interface IAccountBalanceReader
{
    decimal GetBalance(Guid id);
}

public interface IAccountPosting
{
    void Deposit(Guid id, decimal amount);

    void Withdraw(Guid id, decimal amount);
}

public interface IAccountAdministration
{
    void Freeze(Guid id);

    void Close(Guid id);
}
```

This reduces unnecessary client dependencies and narrows the visible interaction surface.

Authorization must still be enforced separately. Interface segregation alone is not an access-control mechanism.

## **10.6. Dependency Inversion Principle — DIP**

High-level policy should depend on abstractions that express its needs.

The abstraction should not simply mirror every detail of a low-level framework.

Poor abstraction:

```csharp
public interface IPaymentDatabase
{
    IQueryable<PaymentEntity> QueryPayments();

    DbConnection GetConnection();

    void ExecuteSql(string sql);
}
```

This interface still exposes persistence implementation details.

A more focused domain-oriented abstraction:

```csharp
public interface IPaymentHistory
{
    Task<PaymentSummary?> FindAsync(
        Guid paymentId,
        CancellationToken cancellationToken);
}
```

The appropriate interface depends on the use case and required consistency semantics.

## **10.7. Law of Demeter**

The Law of Demeter is often summarized as "talk only to your immediate friends."

Problematic navigation:

```csharp
var country = payment
    .Customer
    .Profile
    .Address
    .Country;
```

The caller depends on several internal relationships.

A more focused operation:

```csharp
var country = customer.GetResidenceCountry();
```

Or, if only a country code is required, supply it directly to the relevant policy.

The Law of Demeter is not a prohibition on every chained method call. Fluent APIs and immutable query builders may intentionally expose composable operations.

The concern is unnecessary knowledge of another component's internal object structure.

## **10.8. Connascence**

Connascence describes relationships where elements must change together to preserve correctness.

It provides a richer vocabulary than simply calling components tightly coupled.

### **Static connascence**

| Type      | Meaning                                | Example                            |
| --------- | -------------------------------------- | ---------------------------------- |
| Name      | Elements agree on an identifier        | Method name                        |
| Type      | Elements agree on a type               | `long` account ID                  |
| Meaning   | Elements agree on interpretation       | `1` means approved                 |
| Position  | Elements agree on argument order       | Source before destination          |
| Algorithm | Elements implement matching algorithms | Request signature canonicalization |

### **Dynamic connascence**

| Type      | Meaning                                         | Example                      |
| --------- | ----------------------------------------------- | ---------------------------- |
| Execution | Operations must execute in a particular order   | Authorize before posting     |
| Timing    | Operations must occur within timing constraints | Lease renewal                |
| Value     | Multiple values must satisfy a relationship     | Debits equal credits         |
| Identity  | Elements must refer to the same entity          | Payment and matching journal |

Dynamic connascence is often harder to detect using static analysis.

## **10.9. Reducing connascence of meaning**

Poor implementation:

```csharp
if (payment.Status == 3)
{
    PostPayment();
}
```

Better:

```csharp
if (payment.Status == PaymentStatus.Authorized)
{
    PostPayment();
}
```

The enum replaces an implicit numerical convention with an explicit named concept.

## **10.10. Reducing connascence of position**

Consider:

```csharp
Transfer(accountA, accountB, 300m);
```

The caller must remember the parameter order.

An alternative:

```csharp
var command = new TransferCommand(
    SourceAccountId: accountA,
    DestinationAccountId: accountB,
    Amount: 300m);
```

Named parameters and domain-specific types can reduce accidental argument interchange.

## **10.11. Connascence strength, locality and degree**

Three important dimensions are:

| Dimension | Question                                                   |
| --------- | ---------------------------------------------------------- |
| Strength  | How difficult is the relationship to understand or change? |
| Locality  | How far apart are the coupled elements?                    |
| Degree    | How many elements participate?                             |

Strong connascence may be acceptable inside one small, cohesive module.

For example, ledger debit and credit entries must exhibit connascence of value.

That is essential financial correctness, not accidental coupling.

The objective is to keep necessary strong relationships within appropriate boundaries.

## **10.12. Architecture decomposition alternatives**

| Alternative           | Strength                                               | Cost or limitation                       |
| --------------------- | ------------------------------------------------------ | ---------------------------------------- |
| Single class          | Minimal indirection                                    | Limited separation of concerns           |
| Multiple classes      | Local modularity                                       | More relationships                       |
| Separate assemblies   | Enforceable source dependencies                        | Build and packaging complexity           |
| Modular monolith      | Strong logical boundaries, local transactions          | Shared process and deployment            |
| Microservices         | Independent deployment and failure isolation potential | Network and consistency complexity       |
| Event-driven services | Reduced temporal coupling                              | Event contracts and eventual consistency |

The correct boundary depends on business invariants, change patterns, performance, deployment requirements and team ownership.

# **11. Performance, Scalability and Capacity Modeling**

## **11.1. Abstraction overhead**

Abstractions can introduce computational overhead.

| Mechanism              | Potential cost                                   |
| ---------------------- | ------------------------------------------------ |
| Interface dispatch     | Indirect call and reduced inlining opportunities |
| Virtual dispatch       | Dynamic target resolution                        |
| Dependency injection   | Object construction and resolution               |
| Decorators             | Additional calls and objects                     |
| Serialization boundary | CPU, allocation and copying                      |
| ORM abstraction        | Query translation and materialization            |
| Remote service         | Network latency and partial failure              |
| Message broker         | Queueing, persistence and delivery overhead      |

The .NET JIT can sometimes devirtualize and inline interface or virtual calls.

Consequently, interface dispatch overhead is not a fixed constant.

It depends on runtime version, call-site behavior, tiered compilation, profile-guided optimization and other factors.

## **11.2. Local versus remote boundaries**

An illustrative comparison:

| Boundary                 | Assumed latency |
| ------------------------ | --------------- |
| Inlined function         | 2 ns            |
| Interface method         | 10 ns           |
| Local cache operation    | 100 ns          |
| Remote cache operation   | 0.5 ms          |
| Database operation       | 3 ms            |
| Remote service operation | 10 ms           |

These are hypothetical orders of magnitude for modeling—not benchmark results.

A local interface boundary and a remote service boundary are fundamentally different engineering decisions.

## **11.3. Synchronous dependency chains**

Consider:

```plaintext
Gateway → Payment → Risk → Account → Ledger
```

For sequential, non-overlapping operations, total latency is approximately:

\\[ T\_{total}=\sum\_{i=1}^{n}T_i \\]

Assume:

| Component | Exclusive latency |
| --------- | ----------------- |
| Gateway   | 2 ms              |
| Payment   | 3 ms              |
| Risk      | 15 ms             |
| Account   | 8 ms              |
| Ledger    | 12 ms             |

\\[ T\_{total}=40ms \\]

Adding a new synchronous dependency can increase the critical path.

If independent operations execute concurrently, the idealized elapsed time becomes:

\\[ T\_{parallel}=\max(T_1,T_2,\ldots,T_n) \\]

Actual execution also includes scheduling, communication and synchronization overhead.

## **11.4. Availability coupling**

Suppose a request requires \\(n\\) independent services to be available simultaneously.

\\[ A\_{system}=\prod\_{i=1}^{n}A_i \\]

For five required services, each with 99.9% availability:

\\[ A\_{system}=0.999^5 \\]

\\[ A\_{system}\approx99.501\\% \\]

**Synchronous dependency availability model**

Required services

**5**

Availability per service

99%

99.9%

99.99%

99.999%

Combined availability

# **99.5010%**

Expected annual unavailability

# **43.71 h**

Assumes independent availability, all services required, no fallback and a 365-day year. Shared infrastructure and correlated failures invalidate the simple product model.

Reducing unnecessary synchronous dependencies can improve end-to-end availability.

## **11.5. Chatty interfaces**

Suppose an account statement requires 100 transaction records.

A poorly designed remote interface:

```plaintext
GetTransaction(1)
GetTransaction(2)
...
GetTransaction(100)
```

Assume:

- Network round-trip overhead: 2 ms.
- Processing time per record: 0.1 ms.
- Sequential requests.

\\[ T\_{chatty}=100(2+0.1)=210ms \\]

A bulk operation:

```plaintext
GetTransactions(accountId, pageSize: 100)
```

\\[ T\_{bulk}=2+100(0.1)=12ms \\]

The theoretical improvement is:

\\[ Speedup=\frac{210}{12}=17.5 \\]

This model excludes payload transfer differences, database execution details and concurrency.

A fine-grained local interface may become inefficient when converted directly into a remote API.

## **11.6. Capacity amplification**

Suppose a payment API receives 5,000 requests per second.

Each request performs:

- One account lookup.
- One risk evaluation.
- Two ledger operations.
- One notification publication.

The total downstream operation rate is:

\\[ 5000(1+1+2+1)=25,000\ operations/s \\]

If each downstream component independently retries, the amplification may be greater.

Coupling therefore affects not only maintainability but also system capacity.

## **11.7. Modular monolith versus microservice performance**

| Characteristic    | Modular monolith            | Microservices                   |
| ----------------- | --------------------------- | ------------------------------- |
| Communication     | In-process calls            | Network calls or messages       |
| Serialization     | Often unnecessary           | Usually required                |
| Transaction scope | Local transactions possible | Often distributed workflows     |
| Scaling           | Typically whole deployment  | Individual services possible    |
| Memory            | Shared runtime              | Multiple runtimes               |
| Failure isolation | Limited by process boundary | Potentially stronger            |
| Deployment        | Coordinated deployment      | Independent if contracts permit |
| Observability     | Simpler local call chains   | Distributed tracing required    |

Microservices can improve independent scalability while increasing the cost of communication.

The appropriate architecture must be justified using actual workload and operational requirements.

# **12. Correctness, Consistency and Invariants**

## **12.1. Encapsulation and invariant ownership**

Suppose an account module owns:

\\[ AvailableBalance\geq0 \\]

If external modules directly modify its balance, the invariant cannot be reasoned about locally.

A stronger architecture requires:

\\[ \forall w\in Writes(AccountState): w\in AuthorizedAccountOperations \\]

This means all permitted state changes pass through the designated enforcement mechanisms.

In a production database, this may require access controls, controlled procedures, transaction boundaries and restricted write credentials—not just C# access modifiers.

## **12.2. Module contracts**

A module contract should define more than method signatures.

For a ledger posting port:

| Contract dimension | Required specification                               |
| ------------------ | ---------------------------------------------------- |
| Inputs             | Valid accounts, currency, amount, operation identity |
| Preconditions      | Authorization and applicable business eligibility    |
| Successful result  | Defined committed financial effect                   |
| Failure result     | Rejection or explicitly unknown outcome              |
| Atomicity          | Which state changes commit together                  |
| Idempotency        | How duplicate operations are handled                 |
| Concurrency        | Which conflicts are permitted                        |
| Durability         | What a successful acknowledgment guarantees          |
| Observability      | Required audit and correlation information           |
| Evolution          | Compatibility guarantees                             |

A narrow interface with ambiguous semantics is not necessarily a good abstraction.

## **12.3. Cross-module invariants**

Suppose:

```plaintext
Account Module:
    Owns available balance.

Ledger Module:
    Owns journal entries.
```

The required relationship is:

\\[ AccountBalance= OpeningBalance+ NetCommittedLedgerEffects \\]

If these modules update independently, the relationship may be violated.

Architectural alternatives include:

| Alternative              | Correctness strategy                          |
| ------------------------ | --------------------------------------------- |
| Same transaction         | Commit account and journal together           |
| Ledger as authority      | Derive balance from committed entries         |
| Transactional projection | Update projection within ledger transaction   |
| Asynchronous projection  | Define freshness and permitted lag            |
| Reservation model        | Separate spending rights from posted balances |
| Distributed transaction  | Coordinate commit across participants         |

An asynchronous balance projection may be acceptable for display but inappropriate for authoritative withdrawal authorization.

## **12.4. Strong cohesion around invariants**

Consider three responsibilities:

```plaintext
Debit source account
Credit destination account
Record balanced journal
```

These operations share a critical financial invariant.

Splitting them into independently deployed services merely to achieve smaller service sizes can create unnecessary distributed coordination.

A useful architectural principle is:

**Place state and behavior that must preserve the same immediate invariant within a boundary capable of enforcing that invariant.**

This principle is closely related to aggregate design in domain-driven design.

## **12.5. Contract compatibility**

A producer may introduce a new field:

```json
{
  "paymentId": "P001",
  "amountMinor": 30000,
  "currency": "SGD",
  "feeMinor": 500
}
```

This can be backward-compatible if existing consumers tolerate unknown fields and the old fields retain their meanings.

Changing `amountMinor` from the transfer amount to the amount including fees may break semantic compatibility even though its type remains unchanged.

| Compatibility type        | Concern                                                         |
| ------------------------- | --------------------------------------------------------------- |
| Source compatibility      | Existing source code compiles                                   |
| Binary compatibility      | Existing compiled code continues working                        |
| Wire compatibility        | Messages remain parseable                                       |
| Behavioral compatibility  | Existing client expectations remain valid                       |
| Operational compatibility | Timing, availability and resource assumptions remain acceptable |

Representation independence requires the relevant forms of compatibility.

# **13. Failure Scenarios, Reliability and Security**

## **13.1. Coupling-related failure scenarios**

| Failure                         | Coupling mechanism | Consequence                     |
| ------------------------------- | ------------------ | ------------------------------- |
| Risk service unavailable        | Temporal           | Payment request cannot complete |
| Database schema changed         | Schema/content     | Multiple services fail          |
| Shared library breaking release | Version            | Coordinated upgrades required   |
| Shared thread pool saturated    | Resource           | Unrelated operations slow down  |
| Event meaning changed           | Semantic           | Incorrect financial processing  |
| Endpoint address changed        | Spatial            | Connection failure              |
| Circular startup dependencies   | Lifecycle          | Services cannot initialize      |
| Shared mutable configuration    | Common             | Unpredictable behavior          |
| Captive scoped dependency       | Lifetime           | Invalid resource usage          |

## **13.2. Cascading failures**

\#chatgpt-mermaid-\_r_9ev\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9ev\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9ev\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9ev\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9ev\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9ev\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9ev\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9ev\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9ev\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9ev\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ev\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ev\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9ev\_ p{margin:0;}#chatgpt-mermaid-\_r_9ev\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9ev\_ .label text,#chatgpt-mermaid-\_r_9ev\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ .node rect,#chatgpt-mermaid-\_r_9ev\_ .node circle,#chatgpt-mermaid-\_r_9ev\_ .node ellipse,#chatgpt-mermaid-\_r_9ev\_ .node polygon,#chatgpt-mermaid-\_r_9ev\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ .rough-node .label text,#chatgpt-mermaid-\_r_9ev\_ .node .label text,#chatgpt-mermaid-\_r_9ev\_ .image-shape .label,#chatgpt-mermaid-\_r_9ev\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9ev\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ .rough-node .label,#chatgpt-mermaid-\_r_9ev\_ .node .label,#chatgpt-mermaid-\_r_9ev\_ .image-shape .label,#chatgpt-mermaid-\_r_9ev\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9ev\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9ev\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ev\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ev\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9ev\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9ev\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9ev\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9ev\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9ev\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9ev\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ev\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9ev\_ .icon-shape,#chatgpt-mermaid-\_r_9ev\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9ev\_ .icon-shape p,#chatgpt-mermaid-\_r_9ev\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9ev\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9ev\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9ev\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9ev\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9ev\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9ev\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ev\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ev\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9ev\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9ev\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9ev\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9ev\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ .node rect,#chatgpt-mermaid-\_r_9ev\_ .node circle,#chatgpt-mermaid-\_r_9ev\_ .node ellipse,#chatgpt-mermaid-\_r_9ev\_ .node polygon,#chatgpt-mermaid-\_r_9ev\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9ev\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9ev\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9ev\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9ev\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ev\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Risk service becomes slowPayment requests waitConnections and workersaccumulatePayment service saturatesGateway requests time outClients retry

The dependency graph creates a failure-propagation graph.

Architectural mitigations include bounded timeouts, circuit breakers, bulkheads, admission control and safe asynchronous processing.

However, a risk dependency must not be bypassed if successful risk authorization is a required financial precondition.

## **13.3. Resource coupling**

Two logically independent modules can share:

- CPU cores.
- Memory.
- Database connections.
- Thread pools.
- Storage throughput.
- Network bandwidth.

Suppose reporting consumes all database connections required by payment processing.

The modules are logically separate but operationally coupled.

Possible isolation mechanisms include separate connection pools, workload management, resource quotas and separate infrastructure.

## **13.4. Shared database coupling**

Sharing a physical database does not automatically violate modularity.

The critical issue is whether modules independently access and modify each other's internal data structures without explicit ownership rules.

Separate schemas, permissions and controlled contracts can provide logical isolation within one database.

## **13.5. Security and least privilege**

Encapsulation reduces accidental access. Security requires enforceable authorization.

For example:

```csharp
internal sealed class LedgerWriter
{
    // Internal application implementation.
}
```

This does not guarantee that only authorized users can post financial transactions.

Production security requires appropriate identity, authorization, database permissions, network boundaries and audit controls.

Interface segregation can help reduce exposed operations, but it is not a substitute for security enforcement.

## **13.6. Architectural erosion**

Architectural erosion occurs when implementation changes progressively undermine intended boundaries.

Typical progression:

1

**Initial architecture**

Modules communicate through documented contracts.

2

**Convenience shortcut**

A developer accesses another module's internal table.

3

**Repeated exceptions**

More direct references and shared utilities are introduced.

4

**Dependency cycles**

Modules become mutually dependent.

5

**Coordinated changes**

Independent releases and testing become difficult.

6

**Distributed monolith**

Separate deployments exist without meaningful independence.

Preventing erosion requires both technical enforcement and organizational ownership.

Architecture diagrams alone cannot prevent dependency violations.

# **14. Technology Comparison and Implementation Investigation**

## **14.1. Modularity mechanisms across technologies**

| Technology        | Modularity mechanism                    | Boundary strength          |
| ----------------- | --------------------------------------- | -------------------------- |
| C#                | Classes, interfaces, access modifiers   | Language                   |
| .NET              | Assemblies and project references       | Compilation and packaging  |
| Java              | Packages, interfaces, Java modules      | Language and module system |
| Python            | Modules, packages, naming conventions   | Primarily conventional     |
| Rust              | Modules, crates, traits, visibility     | Compiler-enforced          |
| Go                | Packages, interfaces, internal packages | Compiler-enforced          |
| SQL Server        | Schemas, procedures, permissions        | Database                   |
| PostgreSQL        | Schemas, roles, functions               | Database                   |
| Docker            | Containers                              | Runtime isolation          |
| Kubernetes        | Pods, namespaces, network policies      | Infrastructure             |
| gRPC              | Protocol Buffers and service contracts  | Communication              |
| Kafka             | Topics and event contracts              | Messaging                  |
| Azure Service Bus | Queues, topics and subscriptions        | Messaging                  |

Different mechanisms enforce different properties.

A C# interface provides a programming abstraction. A container provides runtime isolation. A database permission provides an authorization boundary.

They are complementary rather than interchangeable.

## **14.2. .NET assembly dependency management**

Consider this project structure:

```plaintext
Banking/
├── Banking.Domain/
│   └── Banking.Domain.csproj
├── Banking.Application/
│   └── Banking.Application.csproj
├── Banking.Infrastructure/
│   └── Banking.Infrastructure.csproj
└── Banking.Api/
    └── Banking.Api.csproj
```

A proposed dependency policy:

\#chatgpt-mermaid-\_r_9gl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9gl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9gl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9gl\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9gl\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9gl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9gl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9gl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9gl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9gl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9gl\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9gl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9gl\_ p{margin:0;}#chatgpt-mermaid-\_r_9gl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9gl\_ .label text,#chatgpt-mermaid-\_r_9gl\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ .node rect,#chatgpt-mermaid-\_r_9gl\_ .node circle,#chatgpt-mermaid-\_r_9gl\_ .node ellipse,#chatgpt-mermaid-\_r_9gl\_ .node polygon,#chatgpt-mermaid-\_r_9gl\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ .rough-node .label text,#chatgpt-mermaid-\_r_9gl\_ .node .label text,#chatgpt-mermaid-\_r_9gl\_ .image-shape .label,#chatgpt-mermaid-\_r_9gl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9gl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ .rough-node .label,#chatgpt-mermaid-\_r_9gl\_ .node .label,#chatgpt-mermaid-\_r_9gl\_ .image-shape .label,#chatgpt-mermaid-\_r_9gl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9gl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9gl\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9gl\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9gl\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9gl\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9gl\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9gl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9gl\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9gl\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9gl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9gl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9gl\_ .icon-shape,#chatgpt-mermaid-\_r_9gl\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9gl\_ .icon-shape p,#chatgpt-mermaid-\_r_9gl\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9gl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9gl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9gl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9gl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9gl\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9gl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9gl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9gl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9gl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9gl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ .node rect,#chatgpt-mermaid-\_r_9gl\_ .node circle,#chatgpt-mermaid-\_r_9gl\_ .node ellipse,#chatgpt-mermaid-\_r_9gl\_ .node polygon,#chatgpt-mermaid-\_r_9gl\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9gl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9gl\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9gl\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9gl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9gl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking.ApiBanking.ApplicationBanking.InfrastructureBanking.Domain

The domain project does not depend on infrastructure.

An application project reference might look like:

```xml
<Project Sdk="Microsoft.NET.Sdk">

  <PropertyGroup>
    <TargetFramework>net10.0</TargetFramework>
    <Nullable>enable</Nullable>
    <ImplicitUsings>enable</ImplicitUsings>
  </PropertyGroup>

  <ItemGroup>
    <ProjectReference
      Include="../Banking.Domain/Banking.Domain.csproj" />
  </ItemGroup>

</Project>
```

Project references make architectural dependencies explicit, although transitive references and shared libraries must also be considered.

## **14.3. .NET interface dispatch internals**

Consider:

```csharp
IFeePolicy policy = new StandardFeePolicy();

decimal fee = policy.Calculate(1000m);
```

The conceptual execution flow is:

Depending on the runtime and optimization conditions, the JIT may:

- Resolve a known concrete implementation.
- Devirtualize the call.
- Inline the target method.
- Use guarded devirtualization.
- Use interface dispatch stubs or related runtime mechanisms.

An interface abstraction does not necessarily produce an expensive indirect call in the final machine code.

## **14.4. Dependency injection container internals**

A DI container conceptually performs the following operations.

```plaintext
Register service descriptors
            ↓
Build service provider
            ↓
Request service type
            ↓
Select applicable registration
            ↓
Construct dependency graph
            ↓
Resolve dependencies recursively
            ↓
Apply lifetime and caching rules
            ↓
Return constructed object
```

For example:

```csharp
services.AddScoped<PaymentService>();
services.AddScoped<ILedgerPort, SqlLedgerAdapter>();
services.AddSingleton<IFeePolicy, StandardFeePolicy>();
```

The container must resolve:

```plaintext
PaymentService
├── ILedgerPort
│   └── SqlLedgerAdapter
└── IFeePolicy
    └── StandardFeePolicy
```

The built-in .NET DI implementation uses internal service call-site representations, lifetime caches and service-provider engines to resolve registered dependencies.

The exact implementation varies by runtime version.

## **14.5. Recommended source-code investigation**

| Repository                                                                                                                                             | Investigation target                                   |
| ------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------ |
| [.NET Runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                               | Interface dispatch, virtual calls, JIT optimization    |
| [.NET Dependency Injection](https://github.com/dotnet/runtime/tree/main/src/libraries/Microsoft.Extensions.DependencyInjection?utm_source=chatgpt.com) | Service descriptors, call sites, scopes and resolution |
| [EF Core](https://github.com/dotnet/efcore?utm_source=chatgpt.com)                                                                                     | Persistence abstractions and dependency registration   |
| [ASP.NET Core](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com)                                                                            | Middleware, composition root and request scopes        |
| [NetArchTest](https://github.com/BenMorris/NetArchTest?utm_source=chatgpt.com)                                                                         | Assembly dependency analysis                           |
| [ArchUnitNET](https://github.com/TNG/ArchUnitNET?utm_source=chatgpt.com)                                                                               | Automated architectural rules                          |
| [Roslyn](https://github.com/dotnet/roslyn?utm_source=chatgpt.com)                                                                                      | Semantic analysis and compiler dependency inspection   |

These are source-investigation targets. No specific repository revision was independently inspected during this lesson.

# **15. Practical C#/.NET Implementations**

All implementations below are standalone teaching examples. They do not extend a cumulative engineering project.

## **15.1. Representation independence: two stack implementations**

Define an abstract stack contract.

```csharp
public interface IStack<T>
{
    int Count { get; }

    void Push(T value);

    T Pop();

    T Peek();
}
```

The contract requires:

\\[ Count\geq0 \\]

After a successful push:

\\[ Count'=Count+1 \\]

After a successful pop:

\\[ Count'=Count-1 \\]

The most recently pushed, unremoved element must be returned first.

### **Array-backed implementation**

```csharp
public sealed class ArrayStack<T> : IStack<T>
{
    private T[] _items = new T[4];

    private int _count;

    public int Count => _count;

    public void Push(T value)
    {
        if (_count == _items.Length)
        {
            Array.Resize(
                ref _items,
                checked(_items.Length * 2));
        }

        _items[_count++] = value;
    }

    public T Pop()
    {
        EnsureNotEmpty();

        int index = --_count;

        T value = _items[index];

        _items[index] = default!;

        return value;
    }

    public T Peek()
    {
        EnsureNotEmpty();

        return _items[_count - 1];
    }

    private void EnsureNotEmpty()
    {
        if (_count == 0)
        {
            throw new InvalidOperationException(
                "Stack is empty.");
        }
    }
}
```

### **Linked-list implementation**

```csharp
public sealed class LinkedStack<T> : IStack<T>
{
    private sealed record Node(
        T Value,
        Node? Next);

    private Node? _head;

    public int Count { get; private set; }

    public void Push(T value)
    {
        int nextCount = checked(Count + 1);

        _head = new Node(value, _head);

        Count = nextCount;
    }

    public T Pop()
    {
        Node node = _head
            ?? throw new InvalidOperationException(
                "Stack is empty.");

        _head = node.Next;

        Count--;

        return node.Value;
    }

    public T Peek()
    {
        Node node = _head
            ?? throw new InvalidOperationException(
                "Stack is empty.");

        return node.Value;
    }
}
```

### **Representation comparison**

| Operation       | Array stack               | Linked stack      |
| --------------- | ------------------------- | ----------------- |
| Push            | Amortized O(1)            | O(1)              |
| Pop             | O(1)                      | O(1)              |
| Peek            | O(1)                      | O(1)              |
| Space           | O(n)                      | O(n)              |
| Memory locality | Generally better          | Generally poorer  |
| Allocation      | Occasional array resizing | One node per push |

Both implementations can satisfy the same functional contract while exhibiting different performance characteristics.

Neither implementation is thread-safe.

## **15.2. Interactive representation independence demonstration**

Array representationLinked representation

Abstract stack — bottom to top

**10**

**20**

**30**

Concrete representation — illustrative capacity 4

PushPopPeek

Count: 3Reset

Switching the representation does not change the abstract stack value.

This is the fundamental idea behind representation independence.

## **15.3. Encapsulated banking account**

```csharp
public enum AccountStatus
{
    Active,
    Frozen,
    Closed
}

public sealed class BankAccount
{
    private long _balanceMinor;

    public Guid Id { get; }

    public string Currency { get; }

    public AccountStatus Status { get; private set; }

    public long BalanceMinor => _balanceMinor;

    public BankAccount(
        Guid id,
        string currency,
        long openingBalanceMinor)
    {
        if (id == Guid.Empty)
            throw new ArgumentException("Invalid ID.");

        if (currency is not ("SGD" or "USD"))
            throw new ArgumentException(
                "Unsupported currency.");

        if (openingBalanceMinor < 0)
            throw new ArgumentOutOfRangeException(
                nameof(openingBalanceMinor));

        Id = id;
        Currency = currency;
        _balanceMinor = openingBalanceMinor;
        Status = AccountStatus.Active;
    }

    public bool TryWithdraw(long amountMinor)
    {
        if (Status != AccountStatus.Active)
            return false;

        if (amountMinor <= 0)
            return false;

        if (amountMinor > _balanceMinor)
            return false;

        _balanceMinor -= amountMinor;

        return true;
    }

    public void Deposit(long amountMinor)
    {
        if (Status != AccountStatus.Active)
            throw new InvalidOperationException(
                "Account is not active.");

        if (amountMinor <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amountMinor));

        _balanceMinor = checked(
            _balanceMinor + amountMinor);
    }

    public void Freeze()
    {
        if (Status != AccountStatus.Active)
            throw new InvalidOperationException(
                "Only active accounts can be frozen.");

        Status = AccountStatus.Frozen;
    }

    public void Close()
    {
        if (Status == AccountStatus.Closed)
            return;

        if (_balanceMinor != 0)
            throw new InvalidOperationException(
                "Account balance must be zero.");

        Status = AccountStatus.Closed;
    }
}
```

The class owns the following simplified invariants:

\\[ BalanceMinor\geq0 \\]

\\[ Status=Closed\Rightarrow BalanceMinor=0 \\]

The public interface exposes permitted operations rather than unrestricted state mutation.

This implementation is intentionally single-threaded and supports only two currencies. Its account policies are illustrative, not universal banking rules.

## **15.4. Strategy pattern and dependency inversion**

Define a focused fee policy contract.

```csharp
public interface IFeePolicy
{
    long CalculateFee(long amountMinor);
}
```

Implement two policies.

```csharp
public sealed class StandardFeePolicy : IFeePolicy
{
    public long CalculateFee(long amountMinor)
    {
        if (amountMinor <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amountMinor));

        decimal fee = amountMinor * 0.01m;

        return checked((long)decimal.Round(
            fee,
            0,
            MidpointRounding.ToEven));
    }
}

public sealed class PremiumFeePolicy : IFeePolicy
{
    public long CalculateFee(long amountMinor)
    {
        if (amountMinor <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amountMinor));

        return 0;
    }
}
```

Create a high-level quotation service.

```csharp
public sealed record TransferQuote(
    long AmountMinor,
    long FeeMinor,
    long TotalDebitMinor);

public sealed class TransferQuotationService
{
    private readonly IFeePolicy _feePolicy;

    public TransferQuotationService(
        IFeePolicy feePolicy)
    {
        _feePolicy = feePolicy
            ?? throw new ArgumentNullException(
                nameof(feePolicy));
    }

    public TransferQuote Quote(long amountMinor)
    {
        if (amountMinor <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amountMinor));

        long fee = _feePolicy.CalculateFee(amountMinor);

        if (fee < 0)
            throw new InvalidOperationException(
                "Fee policy violated its contract.");

        long total = checked(amountMinor + fee);

        return new TransferQuote(
            amountMinor,
            fee,
            total);
    }
}
```

Usage:

```csharp
var standard = new TransferQuotationService(
    new StandardFeePolicy());

var premium = new TransferQuotationService(
    new PremiumFeePolicy());

Console.WriteLine(standard.Quote(100000));

Console.WriteLine(premium.Quote(100000));
```

Expected results:

| Policy   | Amount    | Fee    | Total debit |
| -------- | --------- | ------ | ----------- |
| Standard | SGD 1,000 | SGD 10 | SGD 1,010   |
| Premium  | SGD 1,000 | SGD 0  | SGD 1,000   |

The application service does not need to know how the fee policy calculates its result.

## **15.5. Dependency injection with the .NET container**

Create an independent console laboratory.

```bash
dotnet new console -n DependencyInjectionLab
cd DependencyInjectionLab

dotnet add package Microsoft.Extensions.DependencyInjection
```

Include the fee policy classes from Section 15.4.

```csharp
using Microsoft.Extensions.DependencyInjection;

var services = new ServiceCollection();

services.AddSingleton<IFeePolicy, StandardFeePolicy>();

services.AddTransient<TransferQuotationService>();

using var provider = services.BuildServiceProvider(
    new ServiceProviderOptions
    {
        ValidateScopes = true,
        ValidateOnBuild = true
    });

var service = provider
    .GetRequiredService<TransferQuotationService>();

TransferQuote quote = service.Quote(100000);

Console.WriteLine($"Amount: {quote.AmountMinor}");

Console.WriteLine($"Fee: {quote.FeeMinor}");

Console.WriteLine($"Total: {quote.TotalDebitMinor}");
```

Expected output:

```plaintext
Amount: 100000
Fee: 1000
Total: 101000
```

Changing the registration to:

```csharp
services.AddSingleton<IFeePolicy, PremiumFeePolicy>();
```

changes the selected policy without modifying `TransferQuotationService`.

The composition root controls implementation selection.

## **15.6. Dependency graph analyzer**

This implementation calculates:

- Incoming dependencies.
- Outgoing dependencies.
- Instability.
- Transitive change impact.
- Dependency cycles.
- Dependency-first ordering.

```csharp
public sealed class DependencyGraph
{
    private readonly Dictionary<string, HashSet<string>>
        _dependencies = new(StringComparer.Ordinal);

    public void AddModule(string module)
    {
        _dependencies.TryAdd(
            module,
            new HashSet<string>(StringComparer.Ordinal));
    }

    public void AddDependency(
        string consumer,
        string supplier)
    {
        AddModule(consumer);
        AddModule(supplier);

        _dependencies[consumer].Add(supplier);
    }

    public int AfferentCoupling(string module)
    {
        EnsureExists(module);

        return _dependencies.Values.Count(
            dependencies => dependencies.Contains(module));
    }

    public int EfferentCoupling(string module)
    {
        EnsureExists(module);

        return _dependencies[module].Count;
    }

    public double? Instability(string module)
    {
        int ca = AfferentCoupling(module);
        int ce = EfferentCoupling(module);

        return ca + ce == 0
            ? null
            : (double)ce / (ca + ce);
    }

    public HashSet<string> ChangeImpact(string module)
    {
        EnsureExists(module);

        var reverse = _dependencies.Keys.ToDictionary(
            name => name,
            _ => new List<string>());

        foreach (var (consumer, suppliers)
                 in _dependencies)
        {
            foreach (string supplier in suppliers)
                reverse[supplier].Add(consumer);
        }

        var visited = new HashSet<string>
        {
            module
        };

        var pending = new Queue<string>();

        pending.Enqueue(module);

        while (pending.Count > 0)
        {
            string current = pending.Dequeue();

            foreach (string consumer in reverse[current])
            {
                if (visited.Add(consumer))
                    pending.Enqueue(consumer);
            }
        }

        visited.Remove(module);

        return visited;
    }

    public IReadOnlyList<string> DependencyFirstOrder()
    {
        var remaining = _dependencies.ToDictionary(
            pair => pair.Key,
            pair => pair.Value.Count);

        var consumers = _dependencies.Keys.ToDictionary(
            name => name,
            _ => new List<string>());

        foreach (var (consumer, suppliers)
                 in _dependencies)
        {
            foreach (string supplier in suppliers)
                consumers[supplier].Add(consumer);
        }

        var ready = new Queue<string>(
            remaining
                .Where(pair => pair.Value == 0)
                .Select(pair => pair.Key));

        var result = new List<string>();

        while (ready.Count > 0)
        {
            string module = ready.Dequeue();

            result.Add(module);

            foreach (string consumer in consumers[module])
            {
                remaining[consumer]--;

                if (remaining[consumer] == 0)
                    ready.Enqueue(consumer);
            }
        }

        if (result.Count != _dependencies.Count)
        {
            throw new InvalidOperationException(
                "Dependency cycle detected.");
        }

        return result;
    }

    private void EnsureExists(string module)
    {
        if (!_dependencies.ContainsKey(module))
            throw new KeyNotFoundException(module);
    }
}
```

### **Execution example**

```csharp
var graph = new DependencyGraph();

graph.AddDependency("API", "Payment");
graph.AddDependency("API", "Customer");
graph.AddDependency("Payment", "Ledger");
graph.AddDependency("Payment", "Risk");
graph.AddDependency("Payment", "Account");
graph.AddDependency("Risk", "Customer");
graph.AddDependency("Account", "Ledger");

Console.WriteLine(
    graph.AfferentCoupling("Payment"));

Console.WriteLine(
    graph.EfferentCoupling("Payment"));

Console.WriteLine(
    graph.Instability("Payment"));

Console.WriteLine(
    string.Join(", ",
        graph.ChangeImpact("Ledger").Order()));

Console.WriteLine(
    string.Join(" → ",
        graph.DependencyFirstOrder()));
```

Expected metrics:

```plaintext
1
3
0.75
API, Account, Payment
```

One valid dependency-first ordering is:

```plaintext
Customer → Ledger → Risk → Account → Payment → API
```

Other valid orderings may exist.

## **15.7. Dependency cycle detection algorithm**

The previous implementation uses a variation of Kahn's topological sorting algorithm.

Because our edges point from consumer to supplier, it processes components with no remaining dependencies first.

```plaintext
1. Count each module's outgoing dependencies.
2. Enqueue modules with zero dependencies.
3. Remove one ready module.
4. Decrement the remaining dependency count
   of each consumer.
5. Enqueue consumers whose count becomes zero.
6. Repeat until the queue is empty.
7. If unprocessed modules remain, a cycle exists.
```

Complexity:

\\[ T(V,E)=O(V+E) \\]

\\[ Space(V,E)=O(V+E) \\]

For large architectures, this is significantly more efficient than repeatedly examining every possible pair of components.

For identifying the exact cyclic groups, strongly connected component algorithms such as Tarjan's or Kosaraju's algorithm are appropriate.

Both have linear graph complexity:

\\[ O(V+E) \\]

## **15.8. LCOM analyzer**

```csharp
public static class CohesionAnalyzer
{
    public static int CalculateLcom(
        IReadOnlyList<HashSet<string>> methodFields)
    {
        int disjoint = 0;
        int shared = 0;

        for (int i = 0; i < methodFields.Count; i++)
        {
            for (int j = i + 1;
                 j < methodFields.Count;
                 j++)
            {
                if (methodFields[i]
                    .Overlaps(methodFields[j]))
                {
                    shared++;
                }
                else
                {
                    disjoint++;
                }
            }
        }

        return Math.Max(disjoint - shared, 0);
    }
}
```

Example:

```csharp
var methods = new List<HashSet<string>>
{
    new() { "Balance", "Status" },
    new() { "Status" },
    new() { "Email" },
    new() { "Phone" }
};

Console.WriteLine(
    CohesionAnalyzer.CalculateLcom(methods));
```

Expected output:

```plaintext
4
```

For \\(m\\) methods, the number of comparisons is:

\\[ \frac{m(m-1)}{2} \\]

Assuming each field-set intersection costs at most \\(O(f)\\):

\\[ T(m,f)=O(m^2f) \\]

A production static analyzer would derive method-field relationships from compiler semantic models or intermediate language rather than manually supplied sets.

## **15.9. Breaking a circular dependency**

Suppose the architecture contains:

```plaintext
Payment → Ledger
Ledger → Payment
```

The ledger depends on the payment service to notify it after posting.

One alternative is to expose a committed posting result and let the application orchestrate subsequent work.

**Before**

**After**

Other alternatives include dependency inversion, domain events or extracting a genuinely shared responsibility.

Moving both dependencies into a generic `Common` project without redesigning their responsibilities may merely conceal the original coupling.

# **16. Enterprise Banking Engineering Scenario**

## **16.1. Initial architecture**

Consider a hypothetical bank with a legacy application containing a large `BankingManager` component.

```plaintext
BankingManager
├── Customer onboarding
├── Account management
├── Payment processing
├── Fee calculation
├── Interest calculation
├── Fraud detection
├── Ledger posting
├── Notifications
├── Regulatory reporting
├── SQL access
├── Redis access
└── External payment integration
```

This component has multiple unrelated reasons to change.

It also has dependencies on several infrastructure technologies and external systems.

## **16.2. Proposed domain-oriented decomposition**

\#chatgpt-mermaid-\_r_9lo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9lo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lo\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9lo\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9lo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9lo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9lo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9lo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9lo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9lo\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9lo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9lo\_ p{margin:0;}#chatgpt-mermaid-\_r_9lo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9lo\_ .label text,#chatgpt-mermaid-\_r_9lo\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ .node rect,#chatgpt-mermaid-\_r_9lo\_ .node circle,#chatgpt-mermaid-\_r_9lo\_ .node ellipse,#chatgpt-mermaid-\_r_9lo\_ .node polygon,#chatgpt-mermaid-\_r_9lo\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .rough-node .label text,#chatgpt-mermaid-\_r_9lo\_ .node .label text,#chatgpt-mermaid-\_r_9lo\_ .image-shape .label,#chatgpt-mermaid-\_r_9lo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9lo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .rough-node .label,#chatgpt-mermaid-\_r_9lo\_ .node .label,#chatgpt-mermaid-\_r_9lo\_ .image-shape .label,#chatgpt-mermaid-\_r_9lo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9lo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9lo\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9lo\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9lo\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9lo\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9lo\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9lo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9lo\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9lo\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9lo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9lo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9lo\_ .icon-shape,#chatgpt-mermaid-\_r_9lo\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9lo\_ .icon-shape p,#chatgpt-mermaid-\_r_9lo\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9lo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9lo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9lo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9lo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9lo\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9lo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9lo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9lo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9lo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .node rect,#chatgpt-mermaid-\_r_9lo\_ .node circle,#chatgpt-mermaid-\_r_9lo\_ .node ellipse,#chatgpt-mermaid-\_r_9lo\_ .node polygon,#chatgpt-mermaid-\_r_9lo\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9lo\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9lo\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9lo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9lo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking ChannelsCustomer ModuleAccount ModulePayment ModulePricing and Fee PolicyRisk and AuthorizationLedger Posting ModuleAuthoritative Financial StateTransactional OutboxMessage BrokerNotification ModuleReporting ModuleReconciliation Module

The proposed architecture groups responsibilities by business capability and invariant ownership.

## **16.3. Module responsibility catalog**

| Module         | Owns                                    | Should not own                       |
| -------------- | --------------------------------------- | ------------------------------------ |
| Customer       | Customer identity and profile lifecycle | Ledger posting                       |
| Account        | Account lifecycle and product policies  | Notification delivery                |
| Payment        | Payment initiation and workflow         | Direct ledger table mutation         |
| Pricing        | Fees and pricing rules                  | Payment persistence                  |
| Risk           | Risk decisions and associated evidence  | Financial journal modification       |
| Ledger         | Authoritative financial posting         | Customer messaging                   |
| Notification   | Delivery and communication preferences  | Financial balance decisions          |
| Reporting      | Reporting models and queries            | Operational transaction modification |
| Reconciliation | Comparison and exception management     | Unauthorized balance correction      |

The account and ledger ownership boundary must be refined according to the bank's authoritative balance model.

## **16.4. Cohesion around the ledger invariant**

A ledger posting module may own:

```plaintext
LedgerPosting
├── Validate journal
├── Enforce operation uniqueness
├── Verify account eligibility
├── Apply debit and credit effects
├── Persist journal
├── Update authoritative balances
├── Record committed result
└── Persist outbox event
```

Although this module has several responsibilities at the implementation level, they are cohesive around one business purpose:

**Commit a valid financial posting while preserving all required invariants.**

Splitting every operation into an independent service would increase transaction coupling.

## **16.5. Dependency policy**

A proposed policy matrix:

| Consumer       | Permitted dependency                 | Prohibited dependency             |
| -------------- | ------------------------------------ | --------------------------------- |
| Payment        | Ledger public posting contract       | Ledger internal tables            |
| Reporting      | Published events or read models      | Ledger write repository           |
| Notification   | Payment-posted event                 | Account mutation interface        |
| Domain         | Domain types and policy abstractions | ASP.NET Core controllers          |
| Application    | Domain and outbound ports            | Concrete infrastructure internals |
| Infrastructure | Required application ports           | Unrelated domain mutation paths   |
| API            | Application use cases                | Direct financial table updates    |

This matrix can be translated into automated architecture tests and database access policies.

## **16.6. Change scenario: new fee policy**

The bank introduces a new corporate transfer fee.

### **Tightly coupled architecture**

```plaintext
Change BankingManager
Change PaymentController
Change SQL procedure
Change reporting calculation
Change mobile fee preview
Change reconciliation calculation
```

Several independent implementations may encode the same fee logic.

### **Modular architecture**

```plaintext
Change Pricing Policy
        ↓
Generate authoritative quote
        ↓
Payment consumes quote
        ↓
Ledger posts quoted fee
        ↓
Reporting consumes posted result
```

Consumers do not independently recalculate the fee.

The authoritative fee result becomes part of the financial contract.

This reduces semantic and algorithmic connascence across modules.

## **16.7. Change scenario: notification provider migration**

Suppose the bank replaces its SMS provider.

A well-designed notification boundary isolates:

- Provider credentials.
- Provider-specific request formats.
- Delivery-status mapping.
- Retry behavior.
- Provider error translation.

The payment domain should not require changes unless the actual business communication contract changes.

This is a practical application of information hiding.

## **16.8. Modular monolith or microservices?**

Consider three candidate boundaries.

| Capability     | Potential starting architecture            | Reason                                     |
| -------------- | ------------------------------------------ | ------------------------------------------ |
| Ledger posting | Cohesive transactional module              | Strong financial invariants                |
| Notification   | Independent asynchronous worker or service | Independent workload and failure tolerance |
| Reporting      | Independent read-oriented processing       | Different scalability and access patterns  |

Not every business capability requires the same deployment strategy.

A modular monolith may be a strong starting point for financial transaction processing, while independently deployed workers handle workloads with distinct scaling and operational requirements.

These are proposed architectural choices, not conclusions derived from measured production workloads.

## **16.9. Architecture decision criteria**

Before extracting a module into a microservice, evaluate:

| Criterion         | Engineering question                             |
| ----------------- | ------------------------------------------------ |
| Business cohesion | Does the module represent a coherent capability? |
| Invariants        | Can it preserve its rules independently?         |
| Data ownership    | Does it control its authoritative state?         |
| Change patterns   | Does it evolve independently?                    |
| Scalability       | Does it have distinct resource requirements?     |
| Availability      | Can it tolerate dependency failures?             |
| Deployment        | Can it release without coordinated upgrades?     |
| Security          | Does it require a separate trust boundary?       |
| Team ownership    | Is responsibility clearly assigned?              |
| Operational cost  | Is the additional infrastructure justified?      |

The service boundary should emerge from these requirements rather than from an arbitrary target number of classes or lines of code.

# **17. Practical Laboratories and Controlled Experiments**

## **Laboratory 1 — Representation independence**

**Objective:** Demonstrate equivalent functional behavior using different internal data structures.

Create a console application:

```bash
dotnet new console -n RepresentationLab
cd RepresentationLab
```

Include the stack implementations from Section 15.1.

```csharp
static void Execute(IStack<int> stack)
{
    stack.Push(10);
    stack.Push(20);
    stack.Push(30);

    Console.WriteLine(stack.Peek());

    Console.WriteLine(stack.Pop());

    Console.WriteLine(stack.Count);
}

Execute(new ArrayStack<int>());

Execute(new LinkedStack<int>());
```

Expected output from both implementations:

```plaintext
30
30
2
```

The same client operates against two different representations.

## **Laboratory 2 — Encapsulation and representation exposure**

**Objective:** Observe how returning mutable internal state breaks encapsulation.

```csharp
public sealed class UnsafeJournal
{
    private readonly List<string> _entries = new();

    public List<string> Entries => _entries;

    public void Append(string entry)
    {
        _entries.Add(entry);
    }
}
```

Execute:

```csharp
var journal = new UnsafeJournal();

journal.Append("Debit 100");
journal.Append("Credit 100");

journal.Entries.Clear();

Console.WriteLine(journal.Entries.Count);
```

Expected result:

```plaintext
0
```

Replace the property with:

```csharp
public IReadOnlyList<string> Entries =>
    _entries.ToArray();
```

The original caller can no longer directly clear the internal collection.

The laboratory demonstrates the distinction between private fields and actual representation protection.

## **Laboratory 3 — Dependency inversion and implementation substitution**

Use `TransferQuotationService` with:

```csharp
new StandardFeePolicy()
```

Then:

```csharp
new PremiumFeePolicy()
```

Introduce a third policy:

```csharp
public sealed class FixedFeePolicy : IFeePolicy
{
    public long CalculateFee(long amountMinor)
    {
        if (amountMinor <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amountMinor));

        return 250;
    }
}
```

For a transfer of 100,000 minor units:

| Policy   | FeeMinor | TotalDebitMinor |
| -------- | -------- | --------------- |
| Standard | 1,000    | 101,000         |
| Premium  | 0        | 100,000         |
| Fixed    | 250      | 100,250         |

The high-level quotation service remains unchanged.

## **Laboratory 4 — Dependency injection lifetimes**

Create three service types.

```csharp
public sealed class TransientMarker
{
    public Guid Id { get; } = Guid.NewGuid();
}

public sealed class ScopedMarker
{
    public Guid Id { get; } = Guid.NewGuid();
}

public sealed class SingletonMarker
{
    public Guid Id { get; } = Guid.NewGuid();
}
```

Register them:

```csharp
services.AddTransient<TransientMarker>();
services.AddScoped<ScopedMarker>();
services.AddSingleton<SingletonMarker>();
```

Resolve each service twice inside one scope, then repeat in a second scope.

Expected relationships:

| Lifetime  | Same scope          | Different scopes    |
| --------- | ------------------- | ------------------- |
| Transient | Different instances | Different instances |
| Scoped    | Same instance       | Different instances |
| Singleton | Same instance       | Same instance       |

This demonstrates lifetime-related coupling and ownership.

## **Laboratory 5 — Dependency cycle detection**

Use the graph analyzer from Section 15.6.

```csharp
var graph = new DependencyGraph();

graph.AddDependency("Payment", "Ledger");
graph.AddDependency("Ledger", "Account");
graph.AddDependency("Account", "Payment");

var order = graph.DependencyFirstOrder();
```

Expected result:

```plaintext
InvalidOperationException:
Dependency cycle detected.
```

The graph contains:

\\[ Payment\rightarrow Ledger\rightarrow Account \rightarrow Payment \\]

Refactor the dependency relationships and repeat the experiment.

## **Laboratory 6 — Cohesion measurement**

Compare the following method-field matrices.

### **Before decomposition**

| Method      | Balance | Status | Email | Phone |
| ----------- | ------- | ------ | ----- | ----- |
| Withdraw    | 1       | 1      | 0     | 0     |
| Freeze      | 0       | 1      | 0     | 0     |
| ChangeEmail | 0       | 0      | 1     | 0     |
| ChangePhone | 0       | 0      | 0     | 1     |

\\[ LCOM=4 \\]

### **After decomposition**

Account module:

| Method   | Balance | Status |
| -------- | ------- | ------ |
| Withdraw | 1       | 1      |
| Freeze   | 0       | 1      |

\\[ LCOM=0 \\]

Customer contact module:

| Method      | ContactProfile |
| ----------- | -------------- |
| ChangeEmail | 1              |
| ChangePhone | 1              |

\\[ LCOM=0 \\]

The improved metric is consistent with the proposed decomposition.

However, combining unrelated fields into a single `ContactProfile` object could artificially improve field-based cohesion metrics. Domain reasoning remains necessary.

## **Laboratory 7 — Interface dispatch performance**

Use BenchmarkDotNet rather than relying on a single `Stopwatch` measurement.

```bash
dotnet new console -n DispatchBenchmark
cd DispatchBenchmark

dotnet add package BenchmarkDotNet
```

`Program.cs`:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

BenchmarkRunner.Run<DispatchBenchmarks>();

public interface ICalculator
{
    int Calculate(int value);
}

public sealed class Calculator : ICalculator
{
    public int Calculate(int value)
        => value * 2 + 1;
}

[MemoryDiagnoser]
[DisassemblyDiagnoser]
public class DispatchBenchmarks
{
    private readonly Calculator _concrete = new();

    private readonly ICalculator _interface =
        new Calculator();

    [Params(100, 1000)]
    public int Value { get; set; }

    [Benchmark(Baseline = true)]
    public int ConcreteCall()
        => _concrete.Calculate(Value);

    [Benchmark]
    public int InterfaceCall()
        => _interface.Calculate(Value);
}
```

Run:

```bash
dotnet run -c Release
```

Inspect:

- Mean execution time.
- Measurement error.
- Standard deviation.
- Generated assembly.
- Inlining.
- Devirtualization.
- Memory allocation.

Do not assume the interface call must be slower. The JIT may optimize both calls to equivalent machine code.

This benchmark investigates a particular call site, not the universal cost of abstraction.

## **Laboratory 8 — Change propagation analysis**

Use the dependency graph:

```plaintext
API → Payment
API → Customer
Payment → Ledger
Payment → Risk
Payment → Account
Risk → Customer
Account → Ledger
```

Calculate the potential blast radius of changing Ledger.

Expected affected consumers:

```plaintext
Account
Payment
API
```

The origin-inclusive blast radius is:

\\[ B=\frac{4}{6}\times100\\% \\]

\\[ B=66.67\\% \\]

Now assume the ledger change is entirely internal and preserves all relevant contracts.

The modeled external change impact becomes zero.

The origin-inclusive blast radius becomes:

\\[ B=\frac{1}{6}\times100\\%=16.67\\% \\]

This illustrates why information hiding matters even when the dependency graph itself remains unchanged.

# **18. Software Testing, Regression Testing and Result Analysis**

## **18.1. Contract testing across implementations**

Create an xUnit project:

```bash
dotnet new xunit -n AbstractionTests
cd AbstractionTests
```

Include the stack implementations.

```csharp
using Xunit;

public sealed class StackContractTests
{
    public static IEnumerable<object[]> Implementations()
    {
        yield return new object[]
        {
            new Func<IStack<int>>(
                () => new ArrayStack<int>())
        };

        yield return new object[]
        {
            new Func<IStack<int>>(
                () => new LinkedStack<int>())
        };
    }

    [Theory]
    [MemberData(nameof(Implementations))]
    public void Stack_ObeysLifoContract(
        Func<IStack<int>> factory)
    {
        IStack<int> stack = factory();

        stack.Push(10);
        stack.Push(20);
        stack.Push(30);

        Assert.Equal(3, stack.Count);
        Assert.Equal(30, stack.Peek());
        Assert.Equal(30, stack.Pop());
        Assert.Equal(20, stack.Pop());
        Assert.Equal(10, stack.Pop());
        Assert.Equal(0, stack.Count);

        Assert.Throws<InvalidOperationException>(
            () => stack.Pop());
    }
}
```

A common contract test suite provides evidence that different implementations are behaviorally compatible for the tested cases.

## **18.2. Property-based representation testing**

Generate deterministic operation sequences and compare both stack implementations against a reference model.

```csharp
using Xunit;

public sealed class RepresentationTests
{
    [Fact]
    public void Implementations_MatchReferenceModel()
    {
        var random = new Random(42);

        IStack<int> array = new ArrayStack<int>();

        IStack<int> linked = new LinkedStack<int>();

        var model = new Stack<int>();

        for (int i = 0; i < 10000; i++)
        {
            int operation = random.Next(3);

            if (model.Count == 0 || operation == 0)
            {
                int value = random.Next();

                model.Push(value);
                array.Push(value);
                linked.Push(value);
            }
            else if (operation == 1)
            {
                int expected = model.Pop();

                Assert.Equal(expected, array.Pop());
                Assert.Equal(expected, linked.Pop());
            }
            else
            {
                int expected = model.Peek();

                Assert.Equal(expected, array.Peek());
                Assert.Equal(expected, linked.Peek());
            }

            Assert.Equal(model.Count, array.Count);
            Assert.Equal(model.Count, linked.Count);
        }
    }
}
```

This is deterministic randomized model-based testing.

It exercises 10,000 operations when executed, but it does not constitute a formal proof of all possible executions.

## **18.3. Dependency graph regression tests**

```csharp
using Xunit;

public sealed class DependencyGraphTests
{
    [Fact]
    public void Cycle_IsRejected()
    {
        var graph = new DependencyGraph();

        graph.AddDependency("A", "B");
        graph.AddDependency("B", "C");
        graph.AddDependency("C", "A");

        Assert.Throws<InvalidOperationException>(
            () => graph.DependencyFirstOrder());
    }

    [Fact]
    public void ChangeImpact_IsTransitive()
    {
        var graph = new DependencyGraph();

        graph.AddDependency("API", "Payment");
        graph.AddDependency("Payment", "Ledger");

        var impact = graph.ChangeImpact("Ledger");

        Assert.True(
            impact.SetEquals(
                new[] { "API", "Payment" }));
    }

    [Fact]
    public void CouplingMetrics_AreCorrect()
    {
        var graph = new DependencyGraph();

        graph.AddDependency("API", "Payment");
        graph.AddDependency("Payment", "Ledger");
        graph.AddDependency("Payment", "Risk");

        Assert.Equal(
            1,
            graph.AfferentCoupling("Payment"));

        Assert.Equal(
            2,
            graph.EfferentCoupling("Payment"));

        Assert.Equal(
            2.0 / 3.0,
            graph.Instability("Payment")!.Value,
            8);
    }
}
```

## **18.4. Architecture fitness functions**

An architecture fitness function objectively evaluates an architectural characteristic.

Examples:

| Fitness function                          | Enforcement                        |
| ----------------------------------------- | ---------------------------------- |
| Domain must not depend on infrastructure  | Static dependency test             |
| No circular module dependencies           | Graph analysis                     |
| Public APIs remain compatible             | Contract compatibility test        |
| Payment latency stays within budget       | Performance regression test        |
| No unauthorized cross-module table writes | Database permissions and audit     |
| Financial journals remain balanced        | Invariant and reconciliation tests |
| New services expose required telemetry    | Deployment validation              |

Architecture fitness functions turn architectural intentions into repeatable engineering checks.

## **18.5. Automated architecture testing**

Using NetArchTest:

```bash
dotnet add package NetArchTest.Rules
```

Illustrative architecture test for an application containing separate domain and infrastructure assemblies:

```csharp
using NetArchTest.Rules;
using Xunit;

public sealed class ArchitectureTests
{
    [Fact]
    public void Domain_MustNotDependOnInfrastructure()
    {
        var result = Types
            .InAssembly(
                typeof(Banking.Domain.BankAccount)
                    .Assembly)
            .ShouldNot()
            .HaveDependencyOn(
                "Banking.Infrastructure")
            .GetResult();

        Assert.True(result.IsSuccessful);
    }
}
```

This example requires the corresponding domain assembly and namespace to exist.

Static dependency testing cannot detect every runtime dependency, reflection-based relationship, database dependency or semantic coupling.

## **18.6. Architectural erosion monitoring**

Suppose an architecture is monitored over several releases.

Forbidden dependenciesDependency cycles

07142128R1R2R3R4R5R6

Hypothetical architectural erosion trend, not measured repository data.

The trend is often more informative than a single metric.

A CI pipeline can reject new forbidden dependencies while allowing explicitly documented temporary exceptions for existing technical debt.

## **18.7. Actual execution results**

I executed a Python-based verification of the dependency graph calculations, LCOM calculation and transitive change-impact analysis used in this lesson.

Modules analyzed

# **6**

Directed dependencies

# **7**

Calculated LCOM

# **4**

Ledger's affected consumers

# **3**

Actual dependency metric results:

| Module   | Ca | Ce | I     |
| -------- | -- | -- | ----- |
| API      | 0  | 2  | 1.000 |
| Account  | 1  | 1  | 0.500 |
| Customer | 2  | 0  | 0.000 |
| Ledger   | 2  | 0  | 0.000 |
| Payment  | 1  | 3  | 0.750 |
| Risk     | 1  | 1  | 0.500 |

Actual cohesion calculation:

```plaintext
Disjoint method pairs: 5
Shared method pairs:   1
LCOM:                  4
```

Actual transitive impact result, including the origin:

```plaintext
API
Account
Ledger
Payment
```

The executed results agree with the worked mathematical examples.

## **18.8. Verification status and limitations**

| Experiment                      | Status                 |
| ------------------------------- | ---------------------- |
| Afferent coupling calculation   | Executed               |
| Efferent coupling calculation   | Executed               |
| Instability calculation         | Executed               |
| LCOM calculation                | Executed               |
| Transitive change impact        | Executed               |
| C# stack implementations        | Provided, not executed |
| C# dependency graph analyzer    | Provided, not executed |
| Dependency injection laboratory | Proposed               |
| BenchmarkDotNet experiments     | Proposed               |
| xUnit contract tests            | Provided, not executed |
| Architecture fitness tests      | Provided, not executed |
| Banking architecture            | Conceptual design      |

The .NET SDK was not available in the execution environment. Therefore, no actual C# compilation, runtime benchmark, allocation measurement or xUnit test result is claimed.

# **19. Best Practices, Anti-patterns and Limitations**

## **19.1. Engineering best practices**

| Practice                                             | Benefit                              |
| ---------------------------------------------------- | ------------------------------------ |
| Hide independently changing design decisions         | Localizes modifications              |
| Encapsulate mutable state                            | Protects invariants                  |
| Define behavioral contracts                          | Enables safe substitution            |
| Prefer explicit dependencies                         | Improves reasoning and testing       |
| Keep interfaces focused                              | Reduces unnecessary dependencies     |
| Group behavior around business capabilities          | Improves domain cohesion             |
| Keep strong invariants within enforceable boundaries | Reduces distributed coordination     |
| Avoid unnecessary synchronous dependencies           | Improves resilience                  |
| Use composition roots                                | Centralizes implementation selection |
| Detect dependency cycles automatically               | Prevents structural erosion          |
| Measure architecture trends                          | Reveals accumulating technical debt  |
| Benchmark abstraction overhead                       | Avoids speculative optimization      |
| Document module ownership                            | Improves organizational alignment    |
| Preserve semantic compatibility                      | Enables independent evolution        |

## **19.2. Anti-pattern: God object**

A God object accumulates too much knowledge and responsibility.

```plaintext
BankingManager
    15,000 lines
    120 methods
    45 dependencies
    20 unrelated responsibilities
```

Symptoms include frequent modifications, difficult testing, large constructors and unpredictable regression impact.

The solution is meaningful responsibility decomposition, not simply dividing the source file into smaller files.

## **19.3. Anti-pattern: Big ball of mud**

A big ball of mud lacks meaningful architectural boundaries.

Common symptoms include shared global state, circular dependencies, unrestricted database access and unclear ownership.

## **19.4. Anti-pattern: Distributed monolith**

A distributed monolith has multiple deployment units but retains strong coordinated-release, schema or runtime coupling.

```plaintext
Service A must deploy with B.
Service B requires C's exact version.
Service C directly writes A's tables.
Service A cannot operate without B and C.
```

The system pays distributed-system costs without obtaining meaningful independence.

## **19.5. Anti-pattern: Interface for everything**

```csharp
public interface IStringFormatterFactoryProvider
{
    IStringFormatterFactory GetFactory();
}
```

Unnecessary abstraction layers can increase cognitive load, navigation cost and dependency complexity.

An interface is useful when it provides a meaningful contract, variation point or architectural boundary.

It should not exist solely to satisfy a numerical abstractness target.

## **19.6. Anti-pattern: Leaking persistence abstractions**

```csharp
public interface IRepository<T>
{
    IQueryable<T> Query();
}
```

This may be appropriate for a deliberately query-oriented abstraction, but it is not automatically persistence-independent.

Consumers may depend on provider-specific query translation, tracking behavior, execution timing and supported expressions.

The abstraction must be evaluated according to its actual contract.

## **19.7. Anti-pattern: Shared utility dumping ground**

```plaintext
Common/
├── BankingRules.cs
├── SqlHelpers.cs
├── EmailSender.cs
├── InterestCalculator.cs
├── Authentication.cs
└── PaymentProcessor.cs
```

A shared library with unrelated responsibilities can become the most heavily depended-upon package in the system.

Its high afferent coupling makes changes difficult and may introduce unnecessary version coupling.

Shared code should have coherent ownership and purpose.

## **19.8. Anti-pattern: Hidden service locator dependencies**

```csharp
public sealed class PaymentService
{
    private readonly IServiceProvider _provider;

    public PaymentService(IServiceProvider provider)
    {
        _provider = provider;
    }

    public void Execute()
    {
        var ledger = _provider
            .GetRequiredService<ILedgerPort>();

        // Additional hidden resolutions.
    }
}
```

The constructor does not reveal the service's actual dependencies.

Constructor injection of the required contracts generally makes dependencies easier to inspect and test.

Service-provider access can still be legitimate at composition roots and carefully designed infrastructure boundaries.

## **19.9. Anti-pattern: Optimizing metrics instead of architecture**

A team may attempt to improve:

```plaintext
LCOM → 0
Distance from main sequence → 0
Coupling → minimum
Abstractness → maximum
```

These are not universal optimization objectives.

A module can achieve attractive metric values while remaining difficult to understand, operationally coupled or financially incorrect.

Metrics are diagnostic instruments. They must support engineering judgment rather than replace it.

## **19.10. Architecture decision framework**

\#chatgpt-mermaid-\_r_a19\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a19\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a19\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a19\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a19\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a19\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a19\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a19\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a19\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a19\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a19\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a19\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a19\_ p{margin:0;}#chatgpt-mermaid-\_r_a19\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a19\_ .label text,#chatgpt-mermaid-\_r_a19\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ .node rect,#chatgpt-mermaid-\_r_a19\_ .node circle,#chatgpt-mermaid-\_r_a19\_ .node ellipse,#chatgpt-mermaid-\_r_a19\_ .node polygon,#chatgpt-mermaid-\_r_a19\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ .rough-node .label text,#chatgpt-mermaid-\_r_a19\_ .node .label text,#chatgpt-mermaid-\_r_a19\_ .image-shape .label,#chatgpt-mermaid-\_r_a19\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a19\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ .rough-node .label,#chatgpt-mermaid-\_r_a19\_ .node .label,#chatgpt-mermaid-\_r_a19\_ .image-shape .label,#chatgpt-mermaid-\_r_a19\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a19\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a19\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a19\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a19\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a19\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a19\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a19\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a19\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a19\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a19\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a19\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a19\_ .icon-shape,#chatgpt-mermaid-\_r_a19\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a19\_ .icon-shape p,#chatgpt-mermaid-\_r_a19\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a19\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a19\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a19\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a19\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a19\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a19\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a19\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a19\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a19\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a19\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a19\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a19\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ .node rect,#chatgpt-mermaid-\_r_a19\_ .node circle,#chatgpt-mermaid-\_r_a19\_ .node ellipse,#chatgpt-mermaid-\_r_a19\_ .node polygon,#chatgpt-mermaid-\_r_a19\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a19\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a19\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a19\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a19\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a19\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identify businessresponsibilityIdentify state and invariantsIdentify independentlychanging decisionsDefine cohesive moduleboundaryDefine public behavioralcontractAnalyze dependenciesUnnecessary coupling?Hide details or invertdependencyEvaluate runtime anddeployment needsIndependent deploymentjustified?Keep logical moduleboundaryEvaluate service extractionDefine architecture fitnessfunctionsMeasure and evolvearchitectureYesNoNoYes

## **19.11. Architecture review checklist**

**Modularity architecture review**

0/15

Every module has a coherent business or technical responsibility.

Authoritative state and invariant ownership are explicit.

Mutable internal representations are protected.

Public interfaces specify behavioral guarantees.

Dependencies are explicit and appropriately directed.

Unnecessary compile-time dependencies are eliminated.

Runtime and operational dependencies are documented.

Module dependency cycles are prevented or justified.

Shared database access respects ownership boundaries.

Semantic and version compatibility are maintained.

Synchronous dependencies have justified latency and availability costs.

Service extraction is justified by actual requirements.

Architecture fitness functions enforce important boundaries.

Coupling and cohesion metrics are interpreted in context.

Architectural erosion is monitored across releases.

&#x20;Copy architecture checklist

This checklist is intended for engineering design reviews, not knowledge assessment.

# **20. Summary, Further Reading and Next Lesson**

## **20.1. Consolidated engineering knowledge**

| Concept                     | Fundamental understanding                                          |
| --------------------------- | ------------------------------------------------------------------ |
| Abstraction                 | Exposes essential behavior at an appropriate level                 |
| Encapsulation               | Controls access to state and behavior                              |
| Information hiding          | Conceals implementation decisions likely to change                 |
| Representation independence | Permits implementation substitution under a contract               |
| Interface                   | Defines an interaction surface                                     |
| Behavioral contract         | Defines obligations and guarantees                                 |
| Modularity                  | Organizes software into meaningful boundaries                      |
| Separation of concerns      | Isolates distinct responsibilities                                 |
| Dependency inversion        | Directs dependencies toward appropriate abstractions               |
| Dependency injection        | Supplies dependencies externally                                   |
| Coupling                    | Describes interdependence between components                       |
| Cohesion                    | Describes relatedness of internal responsibilities                 |
| Temporal coupling           | Requires timing, sequencing or simultaneous availability           |
| Spatial coupling            | Depends on location or topology                                    |
| Semantic coupling           | Depends on shared interpretation                                   |
| Connascence                 | Describes elements that must change together                       |
| Dependency graph            | Represents structural dependencies mathematically                  |
| Afferent coupling           | Incoming dependencies                                              |
| Efferent coupling           | Outgoing dependencies                                              |
| Instability                 | Relative outgoing dependency proportion                            |
| Abstractness                | Proportion of abstract types                                       |
| LCOM                        | Field-based lack-of-cohesion indicator                             |
| Architectural erosion       | Progressive degradation of intended boundaries                     |
| Fitness function            | Repeatable evaluation of architectural properties                  |
| Modular monolith            | Logical modules within a shared deployment                         |
| Microservices               | Independently deployable service boundaries when properly designed |

## **20.2. Master mathematical formula reference**

| Concept                         | Formula                                 |
| ------------------------------- | --------------------------------------- |
| Abstraction function            | \\(\alpha:C\rightarrow A\\)             |
| Representation correctness      | \\(\alpha(f_C(c,x))=f_A(\alpha(c),x)\\) |
| Dependency graph                | \\(G=(V,E)\\)                           |
| Maximum directed dependencies   | \\(n(n-1)\\)                            |
| Maximum undirected dependencies | \\(n(n-1)/2\\)                          |
| Dependency density              | \\(\|E\|/[n(n-1)]\\)                    |
| Afferent coupling               | \\(C_a=\deg^{-}(v)\\)                   |
| Efferent coupling               | \\(C_e=\deg^{+}(v)\\)                   |
| Instability                     | \\(I=C_e/(C_a+C_e)\\)                   |
| Abstractness                    | \\(A=N_a/N_c\\)                         |
| Main sequence                   | \\(A+I=1\\)                             |
| Normalized distance             | \\(D=\|A+I-1\|\\)                       |
| Euclidean distance              | \\(D\_\perp=\|A+I-1\|/\sqrt2\\)         |
| CK LCOM                         | \\(\max(P-Q,0)\\)                       |
| Method pairs                    | \\(m(m-1)/2\\)                          |
| Change impact                   | \\(\\{u:u\leadsto v\\}\\)               |
| Origin-inclusive blast radius   | \\((1+\|Impact(v)\|)/\|V\|\\)           |
| Graph traversal complexity      | \\(O(V+E)\\)                            |
| Sequential latency              | \\(\sum T_i\\)                          |
| Ideal parallel latency          | \\(\max(T_i)\\)                         |
| Independent serial availability | \\(\prod A_i\\)                         |
| Independent path propagation    | \\(p^k\\)                               |

## **20.3. Fundamental architecture principles**

**Abstraction should hide complexity, not important guarantees.**

Clients should understand relevant correctness, performance and failure semantics without depending on internal implementation.

**Encapsulation protects the ability to reason about correctness locally.**

Unrestricted access to mutable state undermines invariant ownership.

**Cohesion should follow meaningful responsibilities and business invariants.**

A module can contain many operations and still be highly cohesive.

**Dependencies cannot be eliminated completely.**

Necessary dependencies should be explicit, controlled and supported by stable contracts.

**Logical modularity does not require distributed deployment.**

Introducing a network boundary changes performance, consistency and reliability characteristics.

**Architecture metrics support judgment rather than replace it.**

Business correctness and actual change patterns are more important than artificially ideal metric values.

## **20.4. Recommended textbook references**

| Book                                                            | Author                          | Relevant topics                               |
| --------------------------------------------------------------- | ------------------------------- | --------------------------------------------- |
| A Philosophy of Software Design                                 | John Ousterhout                 | Complexity, deep modules, information hiding  |
| Clean Architecture                                              | Robert C. Martin                | Dependency direction, component principles    |
| Agile Software Development: Principles, Patterns, and Practices | Robert C. Martin                | SOLID and package metrics                     |
| Object-Oriented Software Construction                           | Bertrand Meyer                  | Abstraction, encapsulation, contracts         |
| Design Patterns                                                 | Gamma, Helm, Johnson, Vlissides | Composition and reusable abstractions         |
| Refactoring                                                     | Martin Fowler                   | Dependency and responsibility restructuring   |
| Domain-Driven Design                                            | Eric Evans                      | Domain models and bounded contexts            |
| Learning Domain-Driven Design                                   | Vlad Khononov                   | Business boundaries and coupling              |
| Fundamentals of Software Architecture                           | Mark Richards and Neal Ford     | Modularity and architectural characteristics  |
| Software Architecture: The Hard Parts                           | Neal Ford and collaborators     | Architectural coupling and decomposition      |
| Building Microservices                                          | Sam Newman                      | Service boundaries and independent deployment |
| Team Topologies                                                 | Matthew Skelton and Manuel Pais | Organizational coupling and cognitive load    |
| Software Architecture in Practice                               | Bass, Clements and Kazman       | Architectural tactics and quality attributes  |
| Building Maintainable Software                                  | Joost Visser and collaborators  | Maintainability and structural quality        |
| What Every Programmer Should Know About Object-Oriented Design  | Meilir Page-Jones               | Connascence and object-oriented design        |

## **20.5. Foundational research papers**

| Paper                                                                 | Authors                           | Contribution                                      |
| --------------------------------------------------------------------- | --------------------------------- | ------------------------------------------------- |
| On the Criteria To Be Used in Decomposing Systems into Modules (1972) | David Parnas                      | Information hiding and modular decomposition      |
| Programming with Abstract Data Types (1974)                           | Barbara Liskov and Stephen Zilles | Data abstraction                                  |
| Structured Design (1974)                                              | Stevens, Myers and Constantine    | Coupling and cohesion                             |
| A Metrics Suite for Object Oriented Design (1994)                     | Chidamber and Kemerer             | Object-oriented software metrics                  |
| A Behavioral Notion of Subtyping (1994)                               | Barbara Liskov and Jeannette Wing | Behavioral substitution                           |
| Object-Oriented Programming: An Objective Sense of Style (1988)       | Lieberherr, Holland and Riel      | Law of Demeter                                    |
| No Silver Bullet (1987)                                               | Frederick Brooks                  | Essential and accidental complexity               |
| Design Rules, Volume 1: The Power of Modularity (2000)                | Baldwin and Clark                 | Economic and structural foundations of modularity |

## **20.6. Technical references**

| Resource                                                                                                                                                       | Relevant material                              |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------- |
| [Microsoft — Dependency injection](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection?utm_source=chatgpt.com)                       | DI fundamentals and lifetimes                  |
| [Microsoft — Dependency injection guidelines](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection-guidelines?utm_source=chatgpt.com) | Lifetime and design guidance                   |
| [Microsoft — Access modifiers](https://learn.microsoft.com/en-us/dotnet/csharp/programming-guide/classes-and-structs/access-modifiers?utm_source=chatgpt.com)  | Encapsulation mechanisms                       |
| [Microsoft — Interfaces](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/interfaces?utm_source=chatgpt.com)                                 | Behavioral abstractions                        |
| [Microsoft — .NET architecture guides](https://learn.microsoft.com/en-us/dotnet/architecture/?utm_source=chatgpt.com)                                          | Application and service architecture           |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                         | Controlled .NET performance experiments        |
| [NetArchTest](https://github.com/BenMorris/NetArchTest?utm_source=chatgpt.com)                                                                                 | Architecture dependency testing                |
| [ArchUnitNET](https://github.com/TNG/ArchUnitNET?utm_source=chatgpt.com)                                                                                       | Architectural fitness rules                    |
| [Connascence](https://connascence.io/?utm_source=chatgpt.com)                                                                                                  | Connascence classifications                    |
| [Martin Fowler](https://martinfowler.com/?utm_source=chatgpt.com)                                                                                              | Refactoring and architectural patterns         |
| [Microservices.io](https://microservices.io/?utm_source=chatgpt.com)                                                                                           | Service decomposition and integration patterns |
| [C4 Model](https://c4model.com/?utm_source=chatgpt.com)                                                                                                        | Architectural abstraction and visualization    |
| [Azure Architecture Center](https://learn.microsoft.com/en-us/azure/architecture/?utm_source=chatgpt.com)                                                      | Enterprise architectural guidance              |

The references are supplied for further study. Their latest revisions, editions and source implementations were not independently audited during this lesson.

## **20.7. Learning progression**

Phase 01 — System Design and Engineering Fundamentals

# **8 / 10 lessons**

**80%**

001 — Introduction to Systems and System Design

002 — Systems Thinking, Components, Interfaces and Boundaries

003 — Functional Requirements and Business Requirements

004 — Non-Functional Requirements and Quality Attributes

005 — Client-Server Architecture and Request-Response Models

006 — State, Statelessness, Sessions and Persistence

007 — Correctness, Invariants and Contracts

008 — Abstraction, Encapsulation, Coupling and Cohesion

009 — High-Level Design, Low-Level Design and Architecture Diagrams

010 — Engineering Trade-offs, Constraints and System Design Methodology

Progress represents curriculum delivery, not independently verified mastery.

## **20.8. Next lesson**

### **Lesson 009 — High-Level Design, Low-Level Design and Architecture Diagrams**

Lesson 008 established how to organize software into cohesive components with controlled dependencies.

Lesson 009 will establish how to transform business requirements into architectural representations, communicate designs to different stakeholders, and progressively refine high-level system architecture into implementable software components.

We will connect business architecture, logical architecture, physical architecture, deployment architecture, data architecture and detailed software design.

**Prompt for the next lesson:**

Start Lesson 009 — High-Level Design, Low-Level Design and Architecture Diagrams.\
\
Follow our System Design Engineering Master Roadmap and established 20-section learning standard.\
\
Teach me in full technical detail, including High-Level Design (HLD), Low-Level Design (LLD), architecture versus detailed design, abstraction levels, conceptual architecture, logical architecture, physical architecture, business architecture, application architecture, data architecture, infrastructure architecture, deployment architecture, architecture viewpoints and views, ISO/IEC/IEEE 42010 fundamentals, the 4+1 architectural view model, C4 model, system context diagrams, container diagrams, component diagrams, code diagrams, UML class diagrams, object diagrams, sequence diagrams, communication diagrams, activity diagrams, state machine diagrams, component diagrams, package diagrams, deployment diagrams, entity-relationship diagrams, data flow diagrams, data lineage diagrams, network topology diagrams, trust boundary diagrams, timing diagrams, dependency graphs, architecture decision records, interface specifications, API contracts, database design, concurrency design, transaction boundaries, failure-path modeling, architectural traceability, progressive design refinement, design consistency, architecture documentation, Mermaid, PlantUML, Structurizr, mathematical models, standalone C#/.NET implementations, enterprise banking scenarios and practical laboratories.\
\
Include a complete worked banking transfer design progressing from business requirements through system context, HLD, component architecture, interaction flows, data modeling, LLD, implementation and verification. Distinguish conceptual architecture from actual implementation results.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 009&#x20;
