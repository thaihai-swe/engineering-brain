# **Lesson 007 — Correctness, Invariants and Contracts (Preconditions and Postconditions)**

# **1. Engineering Motivation and Lesson Context**

A system can be highly scalable, extremely fast, continuously available, and still be fundamentally incorrect.

Consider a banking platform with the following characteristics:

| Engineering characteristic       | Result       |
| -------------------------------- | ------------ |
| Throughput                       | 100,000 TPS  |
| P99 latency                      | 20 ms        |
| Availability                     | 99.999%      |
| Infrastructure                   | Multi-region |
| Horizontal scalability           | Excellent    |
| Duplicate financial transactions | Possible     |
| Incorrect account balances       | Possible     |
| Unauthorized withdrawals         | Possible     |

Despite its impressive performance, this system is unacceptable for financial operations.

**Correctness is the foundation upon which performance, scalability, reliability and security must be built.**

In Lesson 006, we studied how systems represent, maintain, modify and recover state. In this lesson, we study how to ensure that those state modifications are valid.

The fundamental progression is:

## **1.1. What is system correctness?**

System correctness is the property that a system behaves according to its specification under the assumptions and operating conditions defined by that specification.

A correct system must consider more than the successful execution path.

| Situation              | Correct behavior                             |
| ---------------------- | -------------------------------------------- |
| Valid input            | Produce the specified result                 |
| Invalid input          | Reject or handle according to contract       |
| Concurrent requests    | Preserve required consistency                |
| Duplicate requests     | Avoid prohibited duplicate effects           |
| Partial failure        | Preserve safety guarantees                   |
| Process crash          | Recover according to durability requirements |
| Unauthorized operation | Prevent the prohibited action                |
| Resource exhaustion    | Fail in a controlled manner                  |

A system that works correctly only when nothing goes wrong is not necessarily a correct production system.

## **1.2. Correctness versus other engineering properties**

| Property        | Fundamental question                                   |
| --------------- | ------------------------------------------------------ |
| Correctness     | Does the system do the right thing?                    |
| Performance     | How quickly does it do it?                             |
| Scalability     | Can it handle increasing workloads?                    |
| Reliability     | Can it continue providing correct service?             |
| Availability    | Is the required service accessible?                    |
| Durability      | Does committed information survive specified failures? |
| Security        | Are prohibited actions prevented?                      |
| Maintainability | Can the system be modified safely?                     |

These properties interact, but they are not interchangeable.

For example, an available payment service that posts incorrect amounts violates correctness. A payment service that temporarily rejects requests during an unsafe failover may preserve correctness while sacrificing availability.

## **1.3. Correctness at different architectural levels**

| Level              | Example                                                 |
| ------------------ | ------------------------------------------------------- |
| Function           | Addition returns the correct sum                        |
| Object             | Account balance respects its constraints                |
| Component          | Payment processor enforces valid transitions            |
| API                | Response conforms to the published contract             |
| Database           | Committed transactions preserve constraints             |
| Concurrent system  | Simultaneous withdrawals cannot overspend               |
| Distributed system | Retries cannot duplicate committed payments             |
| Enterprise system  | Ledger, settlement and reconciliation remain consistent |

Correctness must be designed across all these levels.

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisite knowledge**

This lesson builds upon the first six lessons of our System Design Engineering Master Roadmap.

| Lesson | Required foundation                                |
| ------ | -------------------------------------------------- |
| 001    | Systems and system design                          |
| 002    | Components, interfaces and boundaries              |
| 003    | Functional and business requirements               |
| 004    | Non-functional requirements and quality attributes |
| 005    | Client-server architecture and communication       |
| 006    | State, sessions, persistence and state transitions |

The mathematics introduced here also establishes foundations for later lessons on database transactions, distributed consistency, consensus and formal verification.

## **2.2. Learning objectives**

By the end of this lesson, you should understand the mechanisms behind the following engineering capabilities.

| Domain                  | Capability                                                |
| ----------------------- | --------------------------------------------------------- |
| Formal reasoning        | Express correctness using mathematical predicates         |
| Contracts               | Specify preconditions, postconditions and invariants      |
| State modeling          | Define legal states and valid transitions                 |
| Algorithm correctness   | Distinguish partial and total correctness                 |
| Concurrency             | Identify race conditions and atomicity requirements       |
| Distributed correctness | Reason about retries and uncertain outcomes               |
| Financial correctness   | Preserve conservation and accounting invariants           |
| Implementation          | Enforce contracts using C# and SQL                        |
| Verification            | Apply property-based and model-based testing              |
| Architecture            | Place correctness enforcement at authoritative boundaries |

# **3. Terminology and Foundational Concepts**

## **3.1. Core terminology**

| Term             | Definition                                                                                     |
| ---------------- | ---------------------------------------------------------------------------------------------- |
| Specification    | Description of required behavior                                                               |
| Predicate        | Boolean-valued expression over variables or state                                              |
| Contract         | Explicit obligations and guarantees between components                                         |
| Precondition     | Condition required before an operation                                                         |
| Postcondition    | Condition guaranteed after a specified operation outcome                                       |
| Invariant        | Condition preserved across designated valid states                                             |
| Assertion        | Statement that a condition must hold at a program point                                        |
| State transition | Transformation from one system state to another                                                |
| Safety           | A prohibited behavior never occurs                                                             |
| Liveness         | A required progress condition eventually occurs                                                |
| Atomicity        | An operation has an indivisible effect at a specified boundary                                 |
| Idempotency      | Repeating an operation does not create additional specified effects                            |
| Determinism      | Equivalent inputs and state produce equivalent results                                         |
| Linearizability  | Concurrent operations appear to take effect at individual points respecting real-time ordering |
| Verification     | Establishing that implementation satisfies specification                                       |
| Validation       | Establishing that specification and system meet actual needs                                   |

## **3.2. Verification versus validation**

Suppose a bank specifies that a customer may withdraw up to SGD 10,000 per day.

The implementation correctly enforces this limit.

However, the actual business requirement was SGD 5,000.

The implementation may satisfy its specification while the specification itself is wrong.

### **Verification**

Are we building the system correctly?

### **Validation**

Are we building the correct system?

Both are required for successful system engineering.

## **3.3. Error, fault and failure**

These concepts are useful when investigating correctness violations.

| Concept | Example                                       |
| ------- | --------------------------------------------- |
| Fault   | Incorrect withdrawal implementation           |
| Error   | Internal account balance becomes negative     |
| Failure | Customer observes an invalid financial result |

A fault may exist without immediately causing an observable failure.

```plaintext
Software fault
      ↓
Activation under particular conditions
      ↓
Incorrect internal state
      ↓
Propagation across system boundaries
      ↓
Observable service failure
```

Testing attempts to expose faults before they cause production failures.

## **3.4. Functional correctness**

Consider:

```csharp
public static decimal CalculateFee(decimal amount)
{
    return amount * 0.01m;
}
```

Suppose the business specification is:

\\[ Fee(a)=\max(1,0.01a) \\]

For a transfer of SGD 20:

\\[ Fee(20)=\max(1,0.20)=1 \\]

The implementation returns SGD 0.20.

The code compiles, executes and terminates successfully, but it is functionally incorrect.

A successful execution is not proof of correctness.

# **4. Conceptual Mental Models**

## **4.1. Valid and invalid state spaces**

Every stateful system has a set of possible states.

Some states satisfy the specification. Others violate it.

For an account without overdraft permission:

\\[ ValidStates=\\{b\in\mathbb{Z}\mid b\geq0\\} \\]

A withdrawal must not move the account from a valid state into a negative-balance state.

The implementation must enforce this even when multiple requests execute concurrently.

## **4.2. Contracts as component boundaries**

A contract defines what one component requires and what it promises.

For a withdrawal operation:

```plaintext
Withdraw(account, amount)

Requires:
    amount > 0
    account is active
    sufficient available funds

Ensures on success:
    balance decreases by amount
    withdrawal is recorded
    accounting invariants are preserved
```

A public API must still validate untrusted inputs. It cannot simply assume external callers satisfy its preconditions.

## **4.3. The correctness envelope**

Correctness depends on explicitly stated assumptions.

For example, a local C# lock may guarantee correct concurrent access when:

- All relevant threads belong to the same process.
- Every access uses the same lock.
- No external process modifies the state.
- The operation completes within the assumed failure model.

Deploying the same code to ten application servers invalidates the single-process assumption.

The guarantee does not automatically extend across the network.

## **4.4. Local correctness does not imply global correctness**

Consider three services:

```plaintext
Payment Service
      ↓
Account Service
      ↓
Ledger Service
```

Each service may satisfy its individual implementation contract while the overall workflow violates a business invariant.

For example:

```plaintext
Account Service: Debit succeeded.
Payment Service: Request timed out.
Payment Service: Retried operation.
Account Service: Second debit succeeded.
```

Both debit operations may be locally correct.

The global workflow is incorrect because the same intended payment produced two financial effects.

System design therefore requires both component-level and end-to-end correctness specifications.

# **5. Mathematical Foundations and Formal Definitions**

## **5.1. Propositional logic**

A proposition is a statement that is either true or false.

For a banking operation, define:

\\[ P=\text{Customer is authenticated} \\]

\\[ Q=\text{Customer owns the account} \\]

\\[ R=\text{Account is active} \\]

\\[ S=\text{Sufficient funds exist} \\]

A simplified authorization predicate is:

\\[ Authorized=P\land Q\land R\land S \\]

All required conditions must hold.

### **Logical operators**

| Operator                 | Name        | Meaning            |
| ------------------------ | ----------- | ------------------ |
| \\(\neg P\\)             | Negation    | Not P              |
| \\(P\land Q\\)           | Conjunction | P and Q            |
| \\(P\lor Q\\)            | Disjunction | P or Q             |
| \\(P\Rightarrow Q\\)     | Implication | If P, then Q       |
| \\(P\Leftrightarrow Q\\) | Equivalence | P if and only if Q |

### **Truth table**

| P     | Q     | P ∧ Q | P ∨ Q | P ⇒ Q |
| ----- | ----- | ----- | ----- | ----- |
| False | False | False | False | True  |
| False | True  | False | True  | True  |
| True  | False | False | True  | False |
| True  | True  | True  | True  | True  |

Implication is especially important for correctness.

\\[ TransferPosted\Rightarrow LedgerCommitted \\]

This means every posted transfer must have a corresponding committed ledger transaction.

It does not necessarily mean that every committed ledger transaction represents a transfer.

## **5.2. Interactive authorization predicate**

### **Bank withdrawal authorization model**

Authenticated customer

Account ownership verified

Account is active

Sufficient available funds

Required transaction authorization

All modeled preconditions are satisfied.

This simplified predicate is not a complete production banking authorization policy.

## **5.3. Predicate logic**

A predicate is a logical expression whose truth depends on one or more variables.

For example:

\\[ P(b):b\geq0 \\]

For a balance of 500:

\\[ P(500)=True \\]

For a balance of negative 100:

\\[ P(-100)=False \\]

### **Universal quantification**

The universal quantifier means that a property holds for every element in a specified domain.

\\[ \forall a\in Accounts:\ Balance(a)\geq0 \\]

This specification applies to a domain of accounts where negative balances are prohibited.

### **Existential quantification**

The existential quantifier means that at least one matching element exists.

\\[ \exists t\in Transactions:\ Id(t)=x \\]

For a posted payment:

\\[ \forall p\in PostedPayments: \exists l\in LedgerTransactions: Reference(l)=Id(p) \\]

This guarantees existence, but not uniqueness.

To require exactly one corresponding ledger transaction:

\\[ \forall p\in PostedPayments: \exists!l\in LedgerTransactions: Reference(l)=Id(p) \\]

The uniqueness requirement is fundamental for preventing duplicate posting.

## **5.4. Formal state transition model**

Let:

- \\(S\\) be the current state.
- \\(I\\) be an input.
- \\(S'\\) be the resulting state.
- \\(O\\) be an observable output.

An operation can be modeled as:

\\[ F:S\times I\rightarrow S'\times O \\]

For a successful withdrawal:

\\[ F(b,a)=(b-a,Success) \\]

Subject to:

\\[ a>0\land b\geq a \\]

For a rejected withdrawal:

\\[ F(b,a)=(b,Rejected) \\]

The rejection leaves the financial balance unchanged.

A complete specification must define both success and failure behavior.

## **5.5. Preconditions**

A precondition defines when an operation is permitted or when its specified guarantee applies.

For a transfer of amount \\(x\\) from account \\(A\\) to account \\(B\\):

\\[ P(A,B,x)= (x>0)\land (A\neq B)\land (Balance(A)\geq x) \\]

Additional business preconditions may include:

- Compatible currencies.
- Active account status.
- Customer authorization.
- Daily transaction limits.
- Required risk approval.

Preconditions must be evaluated at the appropriate consistency boundary.

Checking available funds ten seconds before committing a withdrawal does not guarantee that the funds remain available at commit time.

## **5.6. Postconditions**

A postcondition describes what must be true after a specified operation outcome.

For a successful withdrawal:

\\[ Balance'=Balance-Amount \\]

For a rejected withdrawal:

\\[ Balance'=Balance \\]

The prime symbol represents the state after the operation.

Postconditions can describe:

| Category        | Example                                      |
| --------------- | -------------------------------------------- |
| Return value    | Returns a valid transaction identifier       |
| State change    | Balance decreases by the requested amount    |
| External effect | A committed ledger entry exists              |
| Error behavior  | Invalid input produces a specified rejection |
| Preservation    | Unrelated accounts remain unchanged          |

## **5.7. Frame conditions**

A frame condition specifies which parts of the state an operation may modify.

For a transfer between accounts \\(A\\) and \\(B\\):

\\[ \forall c\notin\\{A,B\\}: Balance'(c)=Balance(c) \\]

Without a frame condition, an implementation might satisfy the expected balance changes for \\(A\\) and \\(B\\) while incorrectly modifying a third account.

Frame conditions prevent unintended side effects.

## **5.8. Invariants**

An invariant is a predicate preserved across the states where the specification requires it to hold.

Let:

\\[ Inv(S)=\text{State S is valid} \\]

The initial state must satisfy:

\\[ Init(S)\Rightarrow Inv(S) \\]

Every permitted transition must preserve the invariant:

\\[ Inv(S)\land Next(S,S') \Rightarrow Inv(S') \\]

By mathematical induction, if the initial state is valid and every permitted transition preserves validity, every reachable state is valid.

### **Inductive proof structure**

Base case:

\\[ Inv(S_0) \\]

Inductive assumption:

\\[ Inv(S_k) \\]

Inductive step:

\\[ Inv(S_k)\land Next(S_k,S\_{k+1}) \Rightarrow Inv(S\_{k+1}) \\]

Conclusion:

\\[ \forall n\geq0:Inv(S_n) \\]

This is one of the most important reasoning techniques in distributed system design.

## **5.9. Types of invariants**

| Type                     | Example                                                   |
| ------------------------ | --------------------------------------------------------- |
| Object invariant         | Account balance cannot violate its overdraft policy       |
| Data structure invariant | Binary search tree ordering is preserved                  |
| Database invariant       | Primary keys remain unique                                |
| Business invariant       | A posted payment has exactly one ledger transaction       |
| Security invariant       | Unauthorized callers cannot commit protected actions      |
| State machine invariant  | Rejected payments cannot transition directly to settled   |
| Distributed invariant    | At most one valid owner for a fenced exclusive resource   |
| Accounting invariant     | Total debits equal total credits per journal and currency |

Not every invariant must hold at every internal instruction.

A database transaction may temporarily contain an incomplete journal while constructing its entries. The accounting invariant must hold at the required externally visible or committed boundary.

The boundary is part of the specification.

## **5.10. Hoare logic**

Hoare logic provides a formal framework for reasoning about program correctness.

A Hoare triple is written as:

\\[ \\{P\\}\ C\ \\{Q\\} \\]

Where:

- \\(P\\) is the precondition.
- \\(C\\) is a command or program.
- \\(Q\\) is the postcondition.

For example:

\\[ \\{b\geq a\land a>0\\} \\]

\\[ b:=b-a \\]

\\[ \\{b\geq0\\} \\]

The triple states that if the precondition holds and the command terminates normally, the postcondition holds.

### **Assignment rule**

For an assignment:

\\[ x:=E \\]

The standard assignment axiom is:

\\[ \\{Q[E/x]\\}\ x:=E\ \\{Q\\} \\]

Here, \\(Q[E/x]\\) means substituting expression \\(E\\) for \\(x\\) in the desired postcondition.

Example:

```plaintext
x := x + 5
```

Desired postcondition:

\\[ x\geq10 \\]

Substitute:

\\[ x+5\geq10 \\]

Therefore:

\\[ x\geq5 \\]

This gives the weakest precondition for this simple assignment.

### **Sequential composition**

If:

\\[ \\{P\\}\ C_1\ \\{R\\} \\]

And:

\\[ \\{R\\}\ C_2\ \\{Q\\} \\]

Then:

\\[ \\{P\\}\ C_1;C_2\ \\{Q\\} \\]

This enables modular reasoning about workflows.

However, concurrent interference and external failures require additional reasoning beyond ordinary sequential Hoare logic.

## **5.11. Weakest preconditions**

The weakest precondition describes the least restrictive starting condition sufficient to guarantee a desired postcondition and termination under the standard total-correctness interpretation.

Consider:

```plaintext
balance := balance - amount
```

Desired postcondition:

\\[ balance\geq0 \\]

Then:

\\[ wp(balance:=balance-amount,\ balance\geq0) \\]

\\[ =balance-amount\geq0 \\]

\\[ =balance\geq amount \\]

The business requirement that the amount must be positive is a separate constraint.

Weakest preconditions derive requirements from desired results instead of relying entirely on intuition.

## **5.12. Partial correctness versus total correctness**

**Partial correctness:** If the program terminates normally, the result satisfies its specification.

**Total correctness:** The program terminates under the stated assumptions and produces a result satisfying its specification.

\\[ TotalCorrectness= PartialCorrectness\land Termination \\]

Consider:

```csharp
while (true)
{
}
```

It never returns an incorrect result, but it never returns a correct result either.

Under ordinary partial-correctness semantics, a postcondition about normal termination can hold vacuously.

The program is not totally correct.

## **5.13. Loop invariants and termination**

Consider calculating the sum of integers from 1 to \\(n\\).

```csharp
long sum = 0;
long i = 1;

while (i <= n)
{
    sum += i;
    i++;
}
```

Assume \\(n\geq0\\) and arithmetic does not overflow.

A loop invariant is:

\\[ sum=\frac{(i-1)i}{2} \\]

At initialization:

\\[ i=1,\quad sum=0 \\]

The invariant holds.

After one iteration:

\\[ sum'=sum+i \\]

\\[ =\frac{(i-1)i}{2}+i \\]

\\[ =\frac{i(i+1)}{2} \\]

Since \\(i'=i+1\\), the invariant remains true.

At termination:

\\[ i=n+1 \\]

Therefore:

\\[ sum=\frac{n(n+1)}{2} \\]

A termination variant is:

\\[ V=n-i+1 \\]

While the loop guard holds, \\(V\\) is positive and decreases by one per iteration.

This proves termination under the assumptions.

The same reasoning pattern applies to bounded retry loops, queue processing, recovery algorithms and workflow execution.

## **5.14. Safety and liveness**

Safety means that something prohibited never happens.

Liveness means that something required eventually happens.

In temporal logic, common notation includes:

| Operator         | Meaning                   |
| ---------------- | ------------------------- |
| \\(\Box P\\)     | P always holds            |
| \\(\Diamond P\\) | P eventually holds        |
| \\(\bigcirc P\\) | P holds in the next state |

A safety property:

\\[ \Box(Balance\geq0) \\]

A payment progress property:

\\[ \Box(Accepted(p)\Rightarrow \Diamond Terminal(p)) \\]

The latter states that every accepted payment eventually reaches a terminal state.

Possible terminal states include:

- Completed.
- Rejected.
- Cancelled according to policy.
- Another explicitly defined final outcome.

Liveness generally requires environmental assumptions such as eventual network recovery, available resources and fair scheduling.

A permanent network partition can prevent progress even when safety remains intact.

A system that rejects every payment may preserve some financial safety properties but fails its required service functionality and progress guarantees.

# **6. Internal Architecture and Correctness Enforcement**

## **6.1. Design by Contract**

Design by Contract (DbC), popularized by Bertrand Meyer, treats software components as parties to explicit agreements.

The three fundamental elements are:

| Element          | Responsibility                                        |
| ---------------- | ----------------------------------------------------- |
| Preconditions    | What must hold before invocation                      |
| Postconditions   | What the operation guarantees                         |
| Class invariants | What must remain true at designated object boundaries |

Consider an account abstraction.

```plaintext
Account
    State:
        AccountId
        Balance
        Status

    Invariant:
        Balance >= 0

    Withdraw(amount):
        Requires:
            amount > 0
            Status == Active
            Balance >= amount

        Ensures:
            Balance == old(Balance) - amount
```

The expression `old(Balance)` refers to the balance before the operation.

## **6.2. Contract enforcement lifecycle**

Postcondition and invariant checks should occur before committing irreversible effects whenever possible.

Detecting an invalid financial transaction after it has been committed is not equivalent to preventing it.

## **6.3. Contracts and encapsulation**

Consider the following implementation:

```csharp
public class Account
{
    public decimal Balance { get; set; }
}
```

Any caller can perform:

```csharp
account.Balance = -1000000m;
```

The object does not protect its invariant.

A better abstraction:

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

    public void Withdraw(decimal amount)
    {
        if (amount <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amount));

        if (amount > Balance)
            throw new InvalidOperationException(
                "Insufficient funds.");

        Balance -= amount;
    }
}
```

The object controls its state transitions.

However, this implementation is not thread-safe. Two concurrent withdrawals could still violate the invariant.

Encapsulation reduces the number of paths that can modify state. It does not automatically provide concurrency control.

## **6.4. Contracts and behavioral subtyping**

The Liskov Substitution Principle is closely related to Design by Contract.

A subtype should be usable wherever its base type is expected without violating the base type's behavioral contract.

If a base operation has precondition \\(P_B\\) and postcondition \\(Q_B\\), a compatible subtype should satisfy:

\\[ P_B\Rightarrow P_S \\]

\\[ Q_S\Rightarrow Q_B \\]

In other words:

- A subtype should not strengthen inherited preconditions.
- A subtype should not weaken inherited postconditions.
- It must preserve relevant inherited invariants.

Suppose a general payment processor promises to accept any valid payment between SGD 1 and SGD 10,000.

A subtype that unexpectedly rejects all payments below SGD 100 strengthens the precondition and may break existing callers.

We will revisit behavioral subtyping when studying object-oriented design and architecture patterns.

## **6.5. Correctness enforcement layers**

Different layers protect different properties.

| Layer          | Example guarantee                       | Limitation                                          |
| -------------- | --------------------------------------- | --------------------------------------------------- |
| Client         | Invalid amount is highlighted           | Can be bypassed                                     |
| API            | Request matches schema                  | Does not establish sufficient funds                 |
| Domain         | Transfer satisfies business policy      | Concurrent changes may invalidate assumptions       |
| Transaction    | Related modifications commit atomically | Scope may be limited to one database                |
| Database       | Unique keys and row constraints         | Cannot automatically enforce every distributed rule |
| Reconciliation | Detects discrepancies                   | Usually detects rather than prevents                |

The strongest enforcement should exist at the authoritative state boundary.

## **6.6. State ownership and invariant ownership**

A critical architectural question is:

> Which component is responsible for ensuring this invariant remains true?

| Invariant                                      | Proposed owner                          |
| ---------------------------------------------- | --------------------------------------- |
| Customer identity is valid                     | Identity authority                      |
| Account balance respects its policy            | Account or ledger authority             |
| Payment is posted at most once                 | Payment and ledger transaction boundary |
| Journal debits equal credits                   | Ledger authority                        |
| Transaction authorization is not reused        | Transaction authorization authority     |
| Inventory never falls below permitted quantity | Inventory authority                     |

If multiple independent services can modify the same authoritative state without coordination, invariant enforcement becomes difficult.

This is a major reason for explicit data ownership and carefully defined service boundaries.

# **7. Detailed Algorithms and Execution Flows**

## **7.1. Finite state machines**

A finite state machine can be represented as:

\\[ M=(Q,\Sigma,\delta,q_0,F) \\]

Where:

| Symbol       | Meaning                                               |
| ------------ | ----------------------------------------------------- |
| \\(Q\\)      | Finite set of states                                  |
| \\(\Sigma\\) | Set of input events                                   |
| \\(\delta\\) | Transition function                                   |
| \\(q_0\\)    | Initial state                                         |
| \\(F\\)      | Accepting or terminal states, as defined by the model |

For a simplified payment lifecycle:

\\[ Q=\\{Created,Validated,Authorized,Posted,Settled,Rejected\\} \\]

A transition is valid only when permitted by the current state and applicable guard conditions.

\#chatgpt-mermaid-\_r_8a0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8a0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8a0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8a0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8a0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8a0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8a0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8a0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8a0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8a0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8a0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8a0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8a0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8a0\_ p{margin:0;}#chatgpt-mermaid-\_r_8a0\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8a0\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_8a0\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_8a0\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8a0\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_8a0\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_8a0\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_8a0\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_8a0\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8a0\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_8a0\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_8a0\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_8a0\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8a0\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8a0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8a0\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_8a0\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8a0\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8a0\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_8a0\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_8a0\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8a0\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8a0\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8a0\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8a0\_ .cluster-label,#chatgpt-mermaid-\_r_8a0\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8a0\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8a0\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8a0\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_8a0\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_8a0\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_8a0\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_8a0\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_8a0\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8a0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8a0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8a0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8a0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CreatedValidatedRejectedAuthorizedPostedSettledValidation succeedsValidation failsAuthorization succeedsAuthorization failsLedger commit succeedsDefinitive rejection beforepostingSettlement confirmed

This simplified lifecycle deliberately excludes cancellation after posting. A reversal would be represented as a separate compensating financial operation.

## **7.2. Transition tables**

| Current state | Event     | Guard                        | Next state         |
| ------------- | --------- | ---------------------------- | ------------------ |
| Created       | Validate  | Valid request                | Validated          |
| Created       | Reject    | Invalid request              | Rejected           |
| Validated     | Authorize | Authorization granted        | Authorized         |
| Validated     | Reject    | Authorization denied         | Rejected           |
| Authorized    | Post      | Ledger transaction committed | Posted             |
| Posted        | Settle    | Settlement confirmed         | Settled            |
| Rejected      | Post      | Never permitted              | Invalid transition |
| Settled       | Authorize | Never permitted              | Invalid transition |

Transition tables make illegal transitions explicit.

## **7.3. Interactive payment state machine**

Current payment state

# **Created**

Available transitions

ValidateReject

Attempt posting without confirmed ledger commitTransition history

Created

&#x20;Reset model

This model demonstrates state-transition rules. In a real system, an event claiming that a ledger transaction committed must be verified against the appropriate authoritative evidence.

## **7.4. Guarded transition algorithm**

```plaintext
Transition(entity, event):

    current = LoadAuthoritativeState(entity)

    rule = FindTransition(current.state, event)

    If rule does not exist:
        Reject invalid transition

    If guard conditions do not hold:
        Reject operation

    candidate = ApplyTransition(current, event)

    If candidate violates required invariants:
        Abort operation

    Commit candidate atomically
        only if current version remains valid

    Return committed result
```

The final version check prevents a transition from being committed against an obsolete state.

## **7.5. Optimistic concurrency control**

Suppose a payment is stored as:

```json
{
  "paymentId": "PAY-1001",
  "state": "Authorized",
  "version": 7
}
```

Two workers read version 7.

Worker A attempts to post the payment.

Worker B attempts to reject it.

The update condition is:

\\[ Version\_{current}=Version\_{expected} \\]

Only one conflicting transition should successfully update version 7.

```sql
UPDATE Payment
SET Status = @NextStatus,
    Version = Version + 1
WHERE PaymentId = @PaymentId
  AND Status = @ExpectedStatus
  AND Version = @ExpectedVersion;
```

The caller must inspect the affected-row count.

| Rows affected | Meaning                                                   |
| ------------- | --------------------------------------------------------- |
| 1             | Guarded update succeeded                                  |
| 0             | State missing or changed; transition must be reconsidered |

A failed optimistic update should not automatically retry the same transition without re-evaluating its guards.

## **7.6. Atomicity**

Atomicity means that a specified operation has an indivisible effect at its defined boundary.

Different atomicity scopes exist.

| Scope                | Mechanism                                             |
| -------------------- | ----------------------------------------------------- |
| CPU operation        | Atomic instruction                                    |
| Process memory       | `Interlocked`, locks                                  |
| Database row         | Atomic guarded update                                 |
| Database transaction | Transaction manager                                   |
| Redis node           | Atomic command or script                              |
| Multiple services    | Coordination protocol or explicitly designed workflow |

An atomic CPU instruction cannot guarantee that a multi-service payment workflow is atomic.

## **7.7. Race conditions**

Consider an account with SGD 100.

Two customers' requests each attempt to withdraw SGD 80 from the same account.

The final balance is non-negative, yet the system has permitted SGD 160 of withdrawals from SGD 100 of available funds.

This demonstrates that a single non-negative balance constraint is insufficient to establish financial correctness.

The system must also preserve the relationship between successful withdrawals and actual balance changes.

## **7.8. Idempotency**

An operation \\(f\\) is mathematically idempotent when:

\\[ f(f(x))=f(x) \\]

Example:

```plaintext
Set account status to Frozen.
```

Repeating the assignment leaves the status frozen.

A withdrawal is not inherently idempotent:

\\[ Withdraw(Withdraw(b,a),a)=b-2a \\]

A payment API can provide idempotent business effects using an operation identity.

Let:

\\[ Execute(S,k,p) \\]

represent execution against state \\(S\\), with idempotency key \\(k\\) and payload \\(p\\).

After the first successful execution, repeating the same scoped key and equivalent payload should not produce an additional payment.

A typical implementation requires:

```plaintext
Idempotency record:
    Caller scope
    Operation type
    Idempotency key
    Request fingerprint
    Execution status
    Committed result
    Retention deadline
```

The same key with a different payload should produce a contract-defined conflict rather than silently executing a different payment.

## **7.9. Idempotency algorithm**

```plaintext
ExecutePayment(scope, key, payload):

    fingerprint = CanonicalFingerprint(payload)

    Begin transaction

    existing = FindRecord(scope, key)

    If existing exists:

        If fingerprint differs:
            Reject conflicting key reuse

        If operation completed:
            Return recorded result

        Otherwise:
            Follow defined in-progress policy

    Otherwise:
        Reserve unique operation identity

    Validate authoritative business state

    Apply financial changes

    Record ledger transaction

    Store committed operation result

    Commit transaction

    Return result
```

A database uniqueness constraint must protect the operation identity against concurrent reservation attempts.

A preliminary `SELECT` alone does not provide this guarantee.

## **7.10. Bounded retries and termination**

Retries introduce both safety and liveness concerns.

An unbounded retry loop may:

- Never terminate.
- Overload a failing dependency.
- Repeat a non-idempotent effect.
- Prevent other work from progressing.

For a maximum of \\(N\\) attempts, a termination variant is:

\\[ V=N-AttemptsCompleted \\]

It decreases after each completed attempt.

Total termination additionally requires each attempt to have a bounded execution time or effective cancellation behavior.

# **8. Internal Architecture Diagrams**

## **8.1. Correctness boundary for a financial operation**

\#chatgpt-mermaid-\_r_8b3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8b3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8b3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8b3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8b3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8b3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8b3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8b3\_ p{margin:0;}#chatgpt-mermaid-\_r_8b3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8b3\_ .label text,#chatgpt-mermaid-\_r_8b3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ .node rect,#chatgpt-mermaid-\_r_8b3\_ .node circle,#chatgpt-mermaid-\_r_8b3\_ .node ellipse,#chatgpt-mermaid-\_r_8b3\_ .node polygon,#chatgpt-mermaid-\_r_8b3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ .rough-node .label text,#chatgpt-mermaid-\_r_8b3\_ .node .label text,#chatgpt-mermaid-\_r_8b3\_ .image-shape .label,#chatgpt-mermaid-\_r_8b3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8b3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ .rough-node .label,#chatgpt-mermaid-\_r_8b3\_ .node .label,#chatgpt-mermaid-\_r_8b3\_ .image-shape .label,#chatgpt-mermaid-\_r_8b3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8b3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8b3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_8b3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8b3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_8b3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8b3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8b3\_ .icon-shape,#chatgpt-mermaid-\_r_8b3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8b3\_ .icon-shape p,#chatgpt-mermaid-\_r_8b3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_8b3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8b3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8b3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8b3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8b3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8b3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8b3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8b3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8b3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ .node rect,#chatgpt-mermaid-\_r_8b3\_ .node circle,#chatgpt-mermaid-\_r_8b3\_ .node ellipse,#chatgpt-mermaid-\_r_8b3\_ .node polygon,#chatgpt-mermaid-\_r_8b3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8b3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8b3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8b3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8b3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transactional DatabaseAuthoritative TransactionBoundaryIdempotency RecordAccount StateBalanced Ledger JournalOutbox EventCustomerAPI BoundaryAuthentication and InputValidationPayment Domain ServiceOutbox RelayMessage BrokerNotification ConsumerReconciliation

The proposed architecture places the critical financial effects inside one database transaction.

Notification delivery happens asynchronously after the financial commit.

A notification failure must not cause a second debit.

## **8.2. Incorrect check-then-act architecture**

Account DatabasePayment Worker BPayment Worker AAccount DatabasePayment Worker BPayment Worker A#chatgpt-mermaid-\_r_8b4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8b4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b4\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b4\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8b4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8b4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8b4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8b4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8b4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8b4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b4\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8b4\_ p{margin:0;}#chatgpt-mermaid-\_r_8b4\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_8b4\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b4\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b4\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b4\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b4\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_8b4\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b4\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b4\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b4\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b4\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b4\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b4\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b4\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_8b4\_ .labelText,#chatgpt-mermaid-\_r_8b4\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b4\_ .loopText,#chatgpt-mermaid-\_r_8b4\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b4\_ .sectionTitle,#chatgpt-mermaid-\_r_8b4\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b4\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_8b4\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b4\_ .noteText,#chatgpt-mermaid-\_r_8b4\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_8b4\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b4\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b4\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b4\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_8b4\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_8b4\_ .actor-man circle,#chatgpt-mermaid-\_r_8b4\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_8b4\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b4\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8b4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8b4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8b4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8b4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8b4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read balance100Read balance100Check 100 >= 80Check 100 >= 80Set balance to 20Set balance to 20SuccessSuccess

The precondition was checked outside the protected modification boundary.

This is a time-of-check-to-time-of-use (TOCTOU) race.

## **8.3. Correct guarded-update architecture**

Account DatabasePayment Worker BPayment Worker AAccount DatabasePayment Worker BPayment Worker A#chatgpt-mermaid-\_r_8b5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8b5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8b5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8b5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8b5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8b5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8b5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8b5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8b5\_ p{margin:0;}#chatgpt-mermaid-\_r_8b5\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_8b5\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b5\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b5\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b5\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b5\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_8b5\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b5\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b5\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b5\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b5\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b5\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b5\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b5\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_8b5\_ .labelText,#chatgpt-mermaid-\_r_8b5\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b5\_ .loopText,#chatgpt-mermaid-\_r_8b5\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b5\_ .sectionTitle,#chatgpt-mermaid-\_r_8b5\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b5\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_8b5\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b5\_ .noteText,#chatgpt-mermaid-\_r_8b5\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_8b5\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b5\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b5\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b5\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_8b5\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_8b5\_ .actor-man circle,#chatgpt-mermaid-\_r_8b5\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_8b5\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8b5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8b5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8b5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8b5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8b5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Only one withdrawal succeedsDebit 80 where balance >= 80Atomically check and update1 row affectedDebit 80 where balance >= 80Reevaluate current balance0 rows affected

The guarded update combines validation and modification at the authoritative storage boundary.

A complete payment transaction must also commit the associated ledger records and operation identity.

## **8.4. Idempotent retry after an uncertain outcome**

DatabasePayment ServiceClientDatabasePayment ServiceClient#chatgpt-mermaid-\_r_8b6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8b6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8b6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8b6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8b6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8b6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8b6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8b6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8b6\_ p{margin:0;}#chatgpt-mermaid-\_r_8b6\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_8b6\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b6\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b6\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b6\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b6\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_8b6\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b6\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b6\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b6\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b6\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b6\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8b6\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b6\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_8b6\_ .labelText,#chatgpt-mermaid-\_r_8b6\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b6\_ .loopText,#chatgpt-mermaid-\_r_8b6\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b6\_ .sectionTitle,#chatgpt-mermaid-\_r_8b6\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8b6\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_8b6\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b6\_ .noteText,#chatgpt-mermaid-\_r_8b6\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_8b6\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b6\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b6\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8b6\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_8b6\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_8b6\_ .actor-man circle,#chatgpt-mermaid-\_r_8b6\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_8b6\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8b6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8b6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8b6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8b6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8b6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Response is lostNo second financial postingTransfer with key K1Begin transactionRecord K1 and financial effectsCommitCommit successfulRetry same transfer with K1Lookup scoped key K1Existing committed resultReturn original result

A timeout does not prove that an operation failed.

The client may be uncertain while the database has already committed successfully.

## **8.5. Cross-service invariant enforcement**

\#chatgpt-mermaid-\_r_8b7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8b7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8b7\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8b7\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8b7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8b7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8b7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8b7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8b7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b7\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8b7\_ p{margin:0;}#chatgpt-mermaid-\_r_8b7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8b7\_ .label text,#chatgpt-mermaid-\_r_8b7\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ .node rect,#chatgpt-mermaid-\_r_8b7\_ .node circle,#chatgpt-mermaid-\_r_8b7\_ .node ellipse,#chatgpt-mermaid-\_r_8b7\_ .node polygon,#chatgpt-mermaid-\_r_8b7\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ .rough-node .label text,#chatgpt-mermaid-\_r_8b7\_ .node .label text,#chatgpt-mermaid-\_r_8b7\_ .image-shape .label,#chatgpt-mermaid-\_r_8b7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8b7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ .rough-node .label,#chatgpt-mermaid-\_r_8b7\_ .node .label,#chatgpt-mermaid-\_r_8b7\_ .image-shape .label,#chatgpt-mermaid-\_r_8b7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8b7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8b7\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b7\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b7\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_8b7\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8b7\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b7\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_8b7\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8b7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8b7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8b7\_ .icon-shape,#chatgpt-mermaid-\_r_8b7\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8b7\_ .icon-shape p,#chatgpt-mermaid-\_r_8b7\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_8b7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8b7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8b7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8b7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8b7\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8b7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8b7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8b7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8b7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8b7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8b7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8b7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8b7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8b7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8b7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ .node rect,#chatgpt-mermaid-\_r_8b7\_ .node circle,#chatgpt-mermaid-\_r_8b7\_ .node ellipse,#chatgpt-mermaid-\_r_8b7\_ .node polygon,#chatgpt-mermaid-\_r_8b7\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8b7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8b7\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8b7\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8b7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8b7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Order ServiceInventory ReservationPayment AuthorizationOrder ConfirmationInventory StatePayment StateOrder StateDurable Workflow State

When an invariant spans independent services, a single local database transaction may no longer be sufficient.

Architectural alternatives include:

- Moving related authoritative state into one transactional boundary.
- Distributed transactions.
- Reservation and escrow mechanisms.
- Durable workflows with compensating actions.
- Coordination using leases and fencing where appropriate.

A saga does not provide the same isolation or rollback semantics as a traditional ACID transaction.

# **9. Worked Mathematical Examples**

## **9.1. Financial conservation invariant**

Consider two accounts in the same currency.

\\[ A=1000 \\]

\\[ B=500 \\]

Transfer SGD 300 from \\(A\\) to \\(B\\).

\\[ A'=A-x \\]

\\[ B'=B+x \\]

Therefore:

\\[ A'=700 \\]

\\[ B'=800 \\]

Total before:

\\[ A+B=1500 \\]

Total after:

\\[ A'+B'=1500 \\]

General proof:

\\[ A'+B'=(A-x)+(B+x) \\]

\\[ =A+B \\]

Thus, the transfer preserves the total balance in this simplified closed, same-currency, zero-fee model.

## **9.2. Interactive financial invariant model**

Source balance

**SGD 1,000**

Destination balance

**SGD 500**

Transfer amount

**SGD 300**

Atomic transferDebit-only failure

Total before

# **SGD 1,500**

Total after

# **SGD 1,500**

Conservation invariant preserved.

The debit-only mode deliberately models an incorrect partial commit.

## **9.3. Double-entry accounting invariants**

Double-entry accounting records financial transactions using debit and credit entries.

For each balanced journal within a currency:

\\[ \boxed{\sum Debits=\sum Credits} \\]

Debit and credit do not universally mean subtraction and addition.

Their effect depends on the account classification.

| Account classification | Debit    | Credit   |
| ---------------------- | -------- | -------- |
| Asset                  | Increase | Decrease |
| Liability              | Decrease | Increase |
| Equity                 | Decrease | Increase |
| Revenue                | Decrease | Increase |
| Expense                | Increase | Decrease |

The fundamental accounting equation is:

\\[ Assets=Liabilities+Equity \\]

Revenue and expenses affect equity through accounting results.

Transaction

Owner invests cash in the businessBuy equipment with cashBuy supplies on accountPay accounts payable with cash

Give feedback

The illustration demonstrates ordinary double-entry mechanics. Banking ledgers apply the same balancing principle with a more specialized chart of accounts.

## **9.4. Bank customer deposit example**

A customer deposits SGD 1,000 in cash.

From the bank's accounting perspective:

| Account           | Classification | Debit     | Credit    |
| ----------------- | -------------- | --------- | --------- |
| Cash              | Asset          | 1,000     | 0         |
| Customer deposits | Liability      | 0         | 1,000     |
| **Total**         |                | **1,000** | **1,000** |

The bank's assets increase by SGD 1,000.

The bank's liability to the customer also increases by SGD 1,000.

The accounting equation remains balanced.

## **9.5. Internal bank transfer**

Customer A transfers SGD 300 to Customer B.

Both deposit accounts represent liabilities of the bank.

| Account                      | Debit   | Credit  |
| ---------------------------- | ------- | ------- |
| Customer A deposit liability | 300     | 0       |
| Customer B deposit liability | 0       | 300     |
| **Total**                    | **300** | **300** |

The bank owes SGD 300 less to A and SGD 300 more to B.

Total customer deposit liabilities remain unchanged.

## **9.6. Transfer with a fee**

Suppose Customer A transfers SGD 300 and pays a SGD 5 fee.

| Account                      | Debit   | Credit  |
| ---------------------------- | ------- | ------- |
| Customer A deposit liability | 305     | 0       |
| Customer B deposit liability | 0       | 300     |
| Fee revenue                  | 0       | 5       |
| **Total**                    | **305** | **305** |

The sum of customer balances decreases by SGD 5.

This does not violate accounting correctness because the fee is recorded in the appropriate revenue account.

The correct invariant must reflect the entire accounting boundary.

## **9.7. Multi-currency accounting**

Consider a transfer involving SGD and USD.

It is meaningless to directly calculate:

\\[ 1000\ SGD+750\ USD \\]

Without a valuation basis.

A multi-currency ledger typically requires explicitly modeled:

- Currency-specific amounts.
- Exchange rates.
- FX clearing or position accounts.
- Rounding rules.
- Valuation adjustments.
- Fees.
- Applicable reporting currency.

One useful invariant is:

\\[ \forall c\in Currencies: \sum Debits_c=\sum Credits_c \\]

This applies when the ledger design balances each currency using the necessary FX-related accounts.

## **9.8. A balanced ledger is not necessarily a correct ledger**

Consider two identical journals for one intended payment.

| Journal | Debits | Credits | Balanced? |
| ------- | ------ | ------- | --------- |
| J001    | 300    | 300     | Yes       |
| J002    | 300    | 300     | Yes       |

The ledger is balanced.

However, the customer has been charged twice.

Financial correctness requires multiple independent invariants:

\\[ Correctness= Balance \land Uniqueness \land Authorization \land ValidAmount \land ValidAccounts \land ValidTransition \\]

Double-entry balancing alone cannot detect every financial error.

## **9.9. Floating-point arithmetic and monetary correctness**

Binary floating-point cannot exactly represent many decimal fractions.

For example, in C#:

```csharp
double a = 0.1;
double b = 0.2;

Console.WriteLine(a + b == 0.3);
// False
```

Using decimal arithmetic:

```csharp
decimal a = 0.1m;
decimal b = 0.2m;

Console.WriteLine(a + b == 0.3m);
// True
```

Common monetary representations include:

| Representation              | Advantages                                                  | Limitations                                           |
| --------------------------- | ----------------------------------------------------------- | ----------------------------------------------------- |
| `double`                    | Fast numerical computation                                  | Binary representation error                           |
| `decimal`                   | Base-10 arithmetic suitable for many financial calculations | Finite precision and explicit rounding still required |
| Integer minor units         | Exact arithmetic within range                               | Currency scale and overflow must be handled           |
| Arbitrary precision decimal | Flexible precision                                          | Additional computational and storage cost             |

For SGD:

```plaintext
SGD 10.25 = 1025 cents
```

A currency-aware integer representation can avoid fractional arithmetic for ordinary postings.

Interest, tax and FX calculations may still require higher precision followed by explicitly specified rounding.

# **10. Architectural Alternatives and Trade-offs**

## **10.1. Where should correctness be enforced?**

| Mechanism               | Scope                    | Strength                           | Limitation                              |
| ----------------------- | ------------------------ | ---------------------------------- | --------------------------------------- |
| Input validation        | API request              | Rejects malformed input            | Cannot prevent concurrent state changes |
| Domain contracts        | Business object          | Expressive business rules          | May not coordinate multiple processes   |
| Process lock            | Local memory             | Serializes protected operations    | Process-local only                      |
| Atomic SQL update       | Database operation       | Protects guarded modification      | Limited to statement scope              |
| Database transaction    | Related persistent state | Atomic commit and rollback         | Contention and isolation trade-offs     |
| Optimistic concurrency  | Versioned state          | Detects conflicts                  | Retry cost                              |
| Serializable isolation  | Database transactions    | Strong transactional isolation     | Blocking or serialization failures      |
| Distributed transaction | Multiple participants    | Coordinated commit                 | Coordination and availability costs     |
| Saga                    | Distributed workflow     | Explicit progress and compensation | Intermediate states remain visible      |
| Reconciliation          | Cross-system state       | Detects discrepancies              | Usually not immediate prevention        |

## **10.2. Pessimistic versus optimistic concurrency**

### **Pessimistic approach**

Acquire the relevant protection before reading and modifying state.

```plaintext
Acquire lock
Read authoritative state
Validate preconditions
Apply changes
Commit
Release lock
```

Advantages include predictable exclusion and avoiding some wasted conflicting work.

Disadvantages include lock contention, deadlocks and increased waiting time.

### **Optimistic approach**

Read state without holding an exclusive lock throughout the operation.

```plaintext
Read state and version
Calculate proposed modification
Attempt guarded commit
Detect conflict
Reload or reject
```

Advantages include good concurrency under low conflict rates.

Disadvantages include wasted computation, retry amplification and possible starvation under sustained contention.

| Workload                                     | Often suitable starting point                              |
| -------------------------------------------- | ---------------------------------------------------------- |
| Read-heavy, rare conflicting updates         | Optimistic concurrency                                     |
| Highly contended account or inventory record | Atomic updates or short pessimistic transactions           |
| Long-running business workflow               | Durable workflow with versioned transitions                |
| Distributed exclusive resource ownership     | Coordination with fencing and explicit failure assumptions |

## **10.3. Strong consistency versus eventual consistency**

Different business invariants require different consistency models.

| Data                            | Typical requirement                                |
| ------------------------------- | -------------------------------------------------- |
| Authoritative available balance | Strong enough to prevent prohibited spending       |
| Payment posting identity        | Uniqueness at commit                               |
| Account freeze state            | Explicit security-sensitive consistency policy     |
| Dashboard analytics             | Eventual consistency may be acceptable             |
| Notification count              | Eventual consistency may be acceptable             |
| Search index                    | Usually reconstructable and asynchronously updated |

Eventual consistency is not inherently incorrect.

It is incorrect when it violates the specification of the operation using it.

## **10.4. ACID transactions versus sagas**

**ACID transaction**

All specified effects commit together or abort.

**Saga workflow**

Individual steps commit and may require compensation.

Compensation is a new business action, not necessarily a restoration of the exact previous world state.

For example, refunding a payment does not erase the fact that the original payment occurred.

# **11. Performance, Scalability and Capacity Modeling**

Correctness mechanisms have performance costs. These costs must be understood rather than removed indiscriminately.

## **11.1. Lock contention and serialization**

Suppose all withdrawals against a particular account require an exclusive critical section.

Average critical-section duration:

\\[ T_c=2ms \\]

The theoretical upper bound for that serialized resource is:

\\[ X\_{max}\leq\frac{1}{T_c} \\]

\\[ X\_{max}\leq500\ operations/s \\]

Adding more application instances cannot exceed this bound without changing the underlying serialization mechanism or reducing its duration.

## **11.2. Interactive contention model**

Serialized service time

**2.0 ms**

Incoming operations

**350 ops/s**

Service capacity

# **500 ops/s**

Utilization

# **70.0%**

Estimated mean time in system, M/M/1 model

# **6.67 ms**

Illustrative single-server queue with Poisson arrivals, exponential service times and no admission control. Actual database lock behavior requires measurement.

Under an M/M/1 model:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ W=\frac{1}{\mu-\lambda} \\]

As utilization approaches 100%, mean queueing delay increases sharply.

This is why long database transactions can become severe scalability bottlenecks.

## **11.3. Optimistic concurrency retry amplification**

Suppose the probability of a conflict on each attempt is \\(p\\).

Under a simplified independent-attempt model:

\\[ E[Attempts]=\frac{1}{1-p} \\]

| Conflict probability | Expected attempts |
| -------------------- | ----------------- |
| 0%                   | 1.00              |
| 10%                  | 1.11              |
| 25%                  | 1.33              |
| 50%                  | 2.00              |
| 75%                  | 4.00              |
| 90%                  | 10.00             |

0369120%10%25%50%75%90%

For 10,000 intended operations per second and a 50% independent conflict probability:

\\[ AttemptRate=10,000\times2=20,000 \\]

In practice, retries can themselves increase contention, so conflict probabilities are not necessarily independent or constant.

## **11.4. Idempotency storage capacity**

Suppose a payment service processes:

- 1,000 unique operations per second.
- Idempotency retention: 24 hours.
- Estimated record size: 512 bytes.

Retained records:

\\[ N=1000\times86400=86,400,000 \\]

Estimated raw storage:

\\[ M=86,400,000\times512 \\]

\\[ M\approx41.2\ GiB \\]

This excludes indexes, replication, transaction logs, page overhead and backup storage.

Idempotency is a correctness feature with measurable capacity costs.

The retention period must cover the supported retry horizon. After an idempotency record expires, a repeated request may no longer be recognized unless another durable business identity prevents duplicate posting.

## **11.5. Amdahl's Law and correctness-critical serialization**

Suppose 10% of a workload must remain serialized.

The theoretical speedup with \\(N\\) parallel workers is:

\\[ Speedup(N)=\frac{1}{s+(1-s)/N} \\]

Where \\(s=0.1\\).

| Workers  | Theoretical speedup |
| -------- | ------------------- |
| 1        | 1.00×               |
| 2        | 1.82×               |
| 4        | 3.08×               |
| 8        | 4.71×               |
| 16       | 6.40×               |
| 64       | 8.77×               |
| Infinite | 10.00×              |

Correctness-critical serialization may constrain scalability.

The appropriate optimization is often to partition independent state, shorten critical sections or redesign coordination—not to eliminate necessary synchronization.

# **12. Concurrent Correctness, Consistency and Invariants**

## **12.1. Concurrent histories**

A concurrent history records operation invocations and responses.

Consider:

```plaintext
t1: Invoke Withdraw(A, 80)
t2: Invoke Withdraw(B, 80)
t3: Return Success(A)
t4: Return Rejected(B)
```

Starting balance:

```plaintext
100
```

This history can correspond to the sequential execution:

```plaintext
Withdraw(A, 80) → Success
Withdraw(B, 80) → Rejected
```

The final balance is 20.

The existence of overlapping operations does not automatically imply incorrect behavior.

## **12.2. Linearizability**

Linearizability requires each completed operation to appear to take effect at a single point between its invocation and response, while respecting real-time precedence.

The linearization point is a conceptual point of effect. It may correspond to an atomic instruction, a protected modification or a transaction commit, depending on the implementation.

## **12.3. Serializability versus linearizability**

| Property               | Primary scope         | Guarantee                                                           |
| ---------------------- | --------------------- | ------------------------------------------------------------------- |
| Serializability        | Transactions          | Equivalent to some serial transaction execution                     |
| Linearizability        | Concurrent operations | Equivalent to sequential operations respecting real-time precedence |
| Strict serializability | Transactions          | Serializability plus real-time ordering                             |
| Snapshot isolation     | Transactions          | Consistent snapshot reads and defined write-conflict behavior       |

Serializable isolation and linearizability are related but not identical.

Snapshot isolation can permit certain anomalies, such as write skew, even when individual rows are protected against lost updates.

## **12.4. Write skew**

Consider a shared daily withdrawal limit of SGD 1,000 across two accounts.

Initial daily withdrawals:

```plaintext
Account A: 400
Account B: 400
Total:     800
```

Two transactions each attempt to withdraw another SGD 150.

Each reads the same snapshot:

\\[ 800+150=950\leq1000 \\]

Each modifies a different account row.

If both commit:

\\[ 800+150+150=1100 \\]

The global invariant is violated even though no individual row suffered a lost update.

Possible solutions include:

- Serializable transactions with appropriate retry handling.
- A shared authoritative limit record updated atomically.
- Explicit locking of the common invariant owner.
- Reservation or escrow mechanisms.

## **12.5. Interactive concurrent withdrawal simulator**

Opening balance

**100**

Withdrawal A

**80**

Withdrawal B

**80**

Unsafe interleavingAtomic execution

| Request A                    | Success |
| ---------------------------- | ------- |
| Request B                    | Success |
| Total successful withdrawals | 160     |
| Expected remaining balance   | -60     |
| Actual stored balance        | 20      |

Correctness violation detected.

Successful withdrawals and the recorded balance are inconsistent, or permitted funds have been exceeded.Unsafe mode models both requests reading the original balance before either writes, with B writing last when successful.

## **12.6. Invariant confluence**

An important advanced concept is invariant confluence.

Informally, independently valid updates can execute without coordination if merging their results always preserves the required invariant.

Consider two replicas independently accepting withdrawals from a balance of 100.

Each accepts a withdrawal of 80.

Each local state is valid:

\\[ 100-80=20 \\]

Merging both financial effects produces:

\\[ 100-80-80=-60 \\]

The merged state is invalid.

The unconstrained withdrawal operation is not invariant-confluent for this non-negative balance invariant under the described merge model.

Coordination or a mechanism such as preallocated spending rights is necessary.

This concept helps explain when distributed systems can safely avoid synchronous coordination.

## **12.7. Escrow-based invariants**

Suppose total available funds are 100.

Allocate spending rights:

\\[ R_A=60,\quad R_B=40 \\]

The invariant is:

\\[ R_A+R_B\leq100 \\]

Replica A may spend up to 60 locally.

Replica B may spend up to 40 locally.

As long as spending rights are consumed correctly and their transfers are coordinated, independent local operations cannot exceed the total available amount.

Escrow approaches can reduce coordination frequency while preserving bounded-resource invariants.

They introduce complexity in rights allocation, transfer, recovery and rebalancing.

# **13. Failure Scenarios, Reliability and Security**

## **13.1. Failure-mode analysis**

| Failure                    | Correctness risk                          | Required mechanism                             |
| -------------------------- | ----------------------------------------- | ---------------------------------------------- |
| Duplicate HTTP request     | Duplicate payment                         | Durable idempotency                            |
| Concurrent withdrawal      | Overspending                              | Atomic guarded transaction                     |
| Application crash          | Partial business effect                   | Transactional commit or durable workflow       |
| Response lost after commit | Unknown outcome                           | Operation lookup and safe retry                |
| Database failover          | Lost acknowledged operation               | Appropriate durability and recovery guarantees |
| Stale replica read         | Invalid authorization or balance decision | Authoritative validation                       |
| Duplicate broker delivery  | Repeated consumer effect                  | Inbox or consumer deduplication                |
| Out-of-order event         | Invalid state transition                  | Version and transition guards                  |
| Split brain                | Conflicting ownership                     | Consensus or fencing                           |
| Integer overflow           | Invalid monetary value                    | Checked arithmetic and range constraints       |
| Invalid currency           | Meaningless amount aggregation            | Currency-aware contracts                       |
| Schema evolution           | Misinterpreted state                      | Compatible versioned contracts                 |

## **13.2. Crash during a transfer**

Consider the following unsafe sequence:

```plaintext
1. Debit source account.
2. Commit debit.
3. Application crashes.
4. Credit never executes.
```

The system has preserved neither atomicity nor financial conservation.

A local database transaction should instead behave as follows:

```plaintext
BEGIN TRANSACTION

    Debit source account
    Credit destination account
    Insert balanced ledger journal
    Store operation identity

COMMIT
```

If the transaction aborts before commit, none of its specified transactional effects should become committed.

If it commits successfully, the complete effect becomes committed according to the database's durability guarantees.

## **13.3. Unknown transaction outcome**

A client timeout can correspond to several different realities.

\#chatgpt-mermaid-\_r_8f1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8f1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8f1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8f1\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8f1\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8f1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8f1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8f1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8f1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8f1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f1\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8f1\_ p{margin:0;}#chatgpt-mermaid-\_r_8f1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8f1\_ .label text,#chatgpt-mermaid-\_r_8f1\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ .node rect,#chatgpt-mermaid-\_r_8f1\_ .node circle,#chatgpt-mermaid-\_r_8f1\_ .node ellipse,#chatgpt-mermaid-\_r_8f1\_ .node polygon,#chatgpt-mermaid-\_r_8f1\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ .rough-node .label text,#chatgpt-mermaid-\_r_8f1\_ .node .label text,#chatgpt-mermaid-\_r_8f1\_ .image-shape .label,#chatgpt-mermaid-\_r_8f1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8f1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ .rough-node .label,#chatgpt-mermaid-\_r_8f1\_ .node .label,#chatgpt-mermaid-\_r_8f1\_ .image-shape .label,#chatgpt-mermaid-\_r_8f1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8f1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8f1\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f1\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f1\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_8f1\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8f1\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8f1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8f1\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_8f1\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8f1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8f1\_ .icon-shape,#chatgpt-mermaid-\_r_8f1\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8f1\_ .icon-shape p,#chatgpt-mermaid-\_r_8f1\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_8f1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8f1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8f1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8f1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8f1\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8f1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8f1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8f1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8f1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8f1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8f1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8f1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8f1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8f1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ .node rect,#chatgpt-mermaid-\_r_8f1\_ .node circle,#chatgpt-mermaid-\_r_8f1\_ .node ellipse,#chatgpt-mermaid-\_r_8f1\_ .node polygon,#chatgpt-mermaid-\_r_8f1\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8f1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8f1\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8f1\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8f1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client observes timeoutActual server outcomeRequest never arrivedTransaction abortedTransaction still runningTransaction committedResolve using durableoperation identityRetry safely or return knownresult

A timeout is an observation, not a business state.

A payment service should not automatically transition a payment to `Rejected` simply because an external response was not received.

An explicit unknown or pending-confirmation state may be necessary.

## **13.4. Transactional outbox**

Suppose the payment database and message broker are independent systems.

Unsafe implementation:

```plaintext
Commit payment database
Publish PaymentPosted event
```

If the process crashes between the two operations, the payment commits but the event may never be published.

A transactional outbox stores the event alongside the business changes.

BrokerOutbox RelayDatabasePayment ServiceBrokerOutbox RelayDatabasePayment Service#chatgpt-mermaid-\_r_8f6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8f6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8f6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8f6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8f6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8f6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8f6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8f6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8f6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8f6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8f6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8f6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8f6\_ p{margin:0;}#chatgpt-mermaid-\_r_8f6\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_8f6\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f6\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f6\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8f6\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8f6\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_8f6\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8f6\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8f6\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8f6\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8f6\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8f6\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_8f6\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8f6\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_8f6\_ .labelText,#chatgpt-mermaid-\_r_8f6\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8f6\_ .loopText,#chatgpt-mermaid-\_r_8f6\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8f6\_ .sectionTitle,#chatgpt-mermaid-\_r_8f6\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_8f6\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_8f6\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8f6\_ .noteText,#chatgpt-mermaid-\_r_8f6\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_8f6\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8f6\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8f6\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_8f6\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_8f6\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_8f6\_ .actor-man circle,#chatgpt-mermaid-\_r_8f6\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_8f6\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8f6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8f6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8f6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8f6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8f6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8f6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin transactionInsert payment and ledgerInsert outbox eventCommit transactionCommittedRead unpublished eventsPublish eventAcknowledgedMark event published

The relay can still publish an event more than once if it crashes after publication but before recording completion.

Consumers therefore need their own idempotency or deduplication guarantees.

## **13.5. Exactly-once effects versus exactly-once delivery**

These concepts must be separated.

| Concept                      | Meaning                                                                    |
| ---------------------------- | -------------------------------------------------------------------------- |
| At-most-once delivery        | A message is delivered zero or one time                                    |
| At-least-once delivery       | A message is delivered one or more times under stated progress assumptions |
| Exactly-once delivery        | A message is delivered precisely once within a specified model             |
| Exactly-once business effect | One intended operation produces one committed business effect              |

A payment system may achieve exactly-once business effects within its defined operation scope while using at-least-once message delivery.

This generally requires durable operation identities and atomic effect recording.

## **13.6. Defensive programming**

Defensive programming anticipates invalid inputs, unexpected state and violated assumptions.

```csharp
if (amount <= 0)
    throw new ArgumentOutOfRangeException(
        nameof(amount));

if (sourceAccountId == destinationAccountId)
    throw new ArgumentException(
        "Source and destination must differ.");
```

Defensive programming should not conceal internal invariant violations.

An invalid customer request and an impossible internal ledger state are different failure categories.

## **13.7. Contract violation classification**

| Violation                    | Example                                | Typical response                         |
| ---------------------------- | -------------------------------------- | ---------------------------------------- |
| Invalid input                | Negative transfer amount               | 400 or contract-defined validation error |
| Missing authentication       | No valid credential                    | 401                                      |
| Authorization failure        | Customer lacks account access          | 403 or policy-defined response           |
| Business rejection           | Insufficient funds                     | Contract-defined business rejection      |
| State conflict               | Obsolete payment version               | 409 or applicable conflict response      |
| Idempotency conflict         | Same key, different payload            | 409                                      |
| Failed HTTP precondition     | `If-Match` does not match              | 412                                      |
| Internal invariant violation | Unbalanced journal                     | Abort, alert and investigate             |
| Dependency unavailable       | Authoritative state cannot be verified | 503 where appropriate                    |

A production API should not expose sensitive internal implementation details through error messages.

## **13.8. Assertions versus production guards**

Consider:

```csharp
Debug.Assert(balance >= 0);
```

A debug assertion can help detect programming mistakes during development.

However, `Debug.Assert` calls are normally omitted when the `DEBUG` compilation symbol is absent.

Critical business invariants require enforcement that remains active in production.

```csharp
if (candidateBalance < 0)
{
    throw new InvalidOperationException(
        "Account invariant violated.");
}
```

Prefer validating candidate state before applying it, or perform the operation inside a rollback-capable transaction.

## **13.9. Security invariants**

A security invariant may be expressed as:

\\[ \Box(CommittedPayment(p)\Rightarrow Authorized(p)) \\]

The authorization must be valid at the boundary specified by the business contract.

For example, a payment accepted before session expiration may or may not be permitted to commit afterward. That policy must be defined explicitly, as discussed in Lesson 006.

Other security invariants include:

| Property                  | Required behavior                                             |
| ------------------------- | ------------------------------------------------------------- |
| Tenant isolation          | A tenant cannot access another tenant's protected state       |
| Transaction authorization | Approval is bound to the intended payment                     |
| Token lifecycle           | Revoked credentials cannot be reused beyond policy guarantees |
| Privilege enforcement     | Protected transitions require the correct permission          |
| Audit integrity           | Unauthorized actors cannot silently rewrite audit history     |

Correctness and security frequently overlap.

# **14. Technology Comparison and Implementation Investigation**

## **14.1. Correctness mechanisms across technologies**

| Technology   | Relevant mechanisms                                        | Important limitation                                                               |
| ------------ | ---------------------------------------------------------- | ---------------------------------------------------------------------------------- |
| C#/.NET      | Types, exceptions, locks, `Interlocked`, immutable records | Process-local synchronization                                                      |
| SQL Server   | Transactions, constraints, locks, row versions, isolation  | Cross-service effects require additional design                                    |
| PostgreSQL   | MVCC, constraints, transactions, serializable isolation    | Serialization failures require retry handling                                      |
| MySQL InnoDB | Transactions, row locks, MVCC, unique indexes              | Isolation behavior depends on configuration and access pattern                     |
| Redis        | Atomic commands, Lua scripts, transactions                 | Failover and durability guarantees require separate consideration                  |
| Kafka        | Partition ordering, producer idempotence, transactions     | External database effects are outside Kafka's transaction scope unless coordinated |
| EF Core      | Change tracking, transactions, concurrency tokens          | Does not automatically enforce all domain invariants                               |
| TLA+         | State-transition specifications and temporal properties    | Requires an accurate abstraction of the system                                     |
| Alloy        | Relational modeling and bounded analysis                   | Bounded analysis is not unrestricted proof                                         |
| Dafny        | Contracts, invariants and deductive verification           | Requires formal annotations and suitable modeling                                  |
| FsCheck      | Property-based testing for .NET                            | Tests sampled inputs rather than proving all cases                                 |

## **14.2. SQL constraints as executable invariants**

Relational databases provide several mechanisms for declarative correctness.

| Constraint    | Example                                 |
| ------------- | --------------------------------------- |
| `NOT NULL`    | Payment amount must exist               |
| `CHECK`       | Amount must be positive                 |
| `PRIMARY KEY` | Entity identity is unique               |
| `UNIQUE`      | Operation identity cannot be duplicated |
| `FOREIGN KEY` | Referenced account must exist           |

Example:

```sql
CREATE TABLE Payment
(
    PaymentId BIGINT NOT NULL PRIMARY KEY,

    SourceAccountId BIGINT NOT NULL,

    DestinationAccountId BIGINT NOT NULL,

    AmountMinor BIGINT NOT NULL,

    Currency CHAR(3) NOT NULL,

    Status VARCHAR(20) NOT NULL,

    Version BIGINT NOT NULL DEFAULT 0,

    CONSTRAINT CK_Payment_Amount
        CHECK (AmountMinor > 0),

    CONSTRAINT CK_Payment_DifferentAccounts
        CHECK (SourceAccountId <> DestinationAccountId),

    CONSTRAINT CK_Payment_Status
        CHECK
        (
            Status IN
            (
                'Created',
                'Validated',
                'Authorized',
                'Posted',
                'Settled',
                'Rejected'
            )
        )
);
```

The status constraint prevents unknown status values.

It does not prevent an illegal transition from `Created` directly to `Settled`.

State validity and transition validity are different properties.

## **14.3. Cross-row invariants**

A row-level check can enforce:

```sql
CHECK (AmountMinor > 0)
```

But a balanced journal requires aggregation across multiple rows.

\\[ \sum Debits=\sum Credits \\]

An ordinary row-level `CHECK` constraint is not sufficient for this cross-row invariant.

Possible approaches include:

- Controlled posting procedures.
- Transactional validation before marking a journal as posted.
- Appropriate database triggers.
- Deferred constraints where supported.
- Data models that structurally represent paired entries.
- Restricting direct modification of posted ledger data.

The architecture must prevent alternative write paths from bypassing the chosen enforcement mechanism.

## **14.4. Redis atomicity investigation**

Consider:

```redis
GET account:1001
SET account:1001 20
```

These are two separate commands.

Another client can modify the value between them.

Redis supports atomic individual commands such as:

```redis
INCRBY counter:1001 1
```

For more complex guarded modifications, Lua scripts can execute multiple operations without interleaving from other clients on the executing node.

However:

- Script atomicity does not imply rollback of all prior script writes after a runtime error.
- Atomic execution does not imply synchronous durable replication.
- Multi-key operations in Redis Cluster have placement constraints.
- Failover can change which state is authoritative.

Redis should not be treated as a universal substitute for a transactional banking ledger.

## **14.5. Source-code investigation guide**

For deeper engineering study, investigate these implementation areas.

| Project      | Relevant source areas                                                    |
| ------------ | ------------------------------------------------------------------------ |
| .NET Runtime | `Interlocked`, `Monitor`, synchronization primitives                     |
| EF Core      | Concurrency detection, update pipelines and transaction management       |
| PostgreSQL   | Transaction processing, lock management and predicate locking            |
| Redis        | Command execution, scripting and transaction implementation              |
| Kafka        | Producer sequence numbers, transaction coordination and consumer offsets |
| TLA+ tools   | State exploration and invariant checking                                 |

Useful repositories:

[.NET Runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com) · [EF Core](https://github.com/dotnet/efcore?utm_source=chatgpt.com) · [PostgreSQL](https://github.com/postgres/postgres?utm_source=chatgpt.com) · [Redis](https://github.com/redis/redis?utm_source=chatgpt.com) · [Kafka](https://github.com/apache/kafka?utm_source=chatgpt.com) · [TLA+](https://github.com/tlaplus/tlaplus?utm_source=chatgpt.com)

These are recommended source-investigation targets, not claims that a particular source-code revision has been audited in this lesson.

# **15. Practical C#/.NET Implementations**

All examples in this section are standalone teaching implementations. They are not components of a cumulative engineering project.

## **15.1. Monetary value object**

Use a value object to make currency and monetary arithmetic explicit.

```csharp
public readonly record struct Money
{
    public long MinorUnits { get; }
    public string Currency { get; }

    public Money(long minorUnits, string currency)
    {
        if (string.IsNullOrWhiteSpace(currency) ||
            currency.Length != 3)
        {
            throw new ArgumentException(
                "Invalid currency code.",
                nameof(currency));
        }

        MinorUnits = minorUnits;
        Currency = currency.ToUpperInvariant();
    }

    public Money Add(Money other)
    {
        EnsureSameCurrency(other);

        return new Money(
            checked(MinorUnits + other.MinorUnits),
            Currency);
    }

    public Money Subtract(Money other)
    {
        EnsureSameCurrency(other);

        return new Money(
            checked(MinorUnits - other.MinorUnits),
            Currency);
    }

    private void EnsureSameCurrency(Money other)
    {
        if (Currency != other.Currency)
        {
            throw new InvalidOperationException(
                "Currency mismatch.");
        }
    }
}
```

Example:

```csharp
var a = new Money(10000, "SGD");
var b = new Money(2500, "SGD");

Money result = a.Subtract(b);

Console.WriteLine(result.MinorUnits);
// Expected: 7500
```

This implementation protects against incompatible currency arithmetic and integer overflow.

It does not validate currency codes against a complete ISO 4217 registry. Also, because it is a struct, its default value can bypass the constructor. Production code must address that possibility or choose a different representation.

## **15.2. Contract-based withdrawal function**

A pure function is particularly useful for reasoning about correctness.

```csharp
public static class Withdrawal
{
    public static long Execute(
        long balance,
        long amount)
    {
        // Entry invariant
        if (balance < 0)
        {
            throw new InvalidOperationException(
                "Invalid initial balance.");
        }

        // Preconditions
        if (amount <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(amount));
        }

        if (amount > balance)
        {
            throw new InvalidOperationException(
                "Insufficient funds.");
        }

        long result = checked(balance - amount);

        // Exit invariant
        if (result < 0)
        {
            throw new InvalidOperationException(
                "Negative balance invariant violated.");
        }

        return result;
    }
}
```

Formal contract:

\\[ P(b,a)=b\geq0\land a>0\land a\leq b \\]

\\[ Q(b,a,r)=r=b-a\land r\geq0 \\]

Because the function does not mutate external state, its local reasoning is straightforward.

Concurrency problems arise when callers separately read shared state, calculate a result and write it back.

## **15.3. Immutable transfer state**

```csharp
public sealed record TransferResult(
    long SourceBalance,
    long DestinationBalance);

public static class TransferCalculator
{
    public static TransferResult Transfer(
        long source,
        long destination,
        long amount)
    {
        if (source < 0 || destination < 0)
            throw new ArgumentException(
                "Invalid opening balance.");

        if (amount <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amount));

        if (source < amount)
            throw new InvalidOperationException(
                "Insufficient funds.");

        long newSource =
            checked(source - amount);

        long newDestination =
            checked(destination + amount);

        decimal before =
            (decimal)source + destination;

        decimal after =
            (decimal)newSource + newDestination;

        if (before != after)
            throw new InvalidOperationException(
                "Conservation invariant violated.");

        return new TransferResult(
            newSource,
            newDestination);
    }
}
```

Example:

```csharp
var result = TransferCalculator.Transfer(
    source: 100000,
    destination: 50000,
    amount: 30000);

Console.WriteLine(result.SourceBalance);
// 70000

Console.WriteLine(result.DestinationBalance);
// 80000
```

The function calculates candidate state without mutating the original balances.

Persisting those balances atomically is a separate responsibility.

## **15.4. Unsafe concurrent account implementation**

```csharp
public sealed class UnsafeAccount
{
    public long Balance { get; private set; }

    public UnsafeAccount(long balance)
    {
        Balance = balance;
    }

    public bool TryWithdraw(long amount)
    {
        if (amount <= 0)
            return false;

        long current = Balance;

        if (current < amount)
            return false;

        Balance = current - amount;

        return true;
    }
}
```

The race window exists between reading `Balance` and writing the calculated value.

```plaintext
Read → Validate → Calculate → Write
```

Even if individual reads and writes are atomic on the target platform, the complete sequence is not atomic.

## **15.5. Lock-based account implementation**

```csharp
public sealed class LockedAccount
{
    private readonly object _gate = new();

    private long _balance;

    public LockedAccount(long openingBalance)
    {
        if (openingBalance < 0)
            throw new ArgumentOutOfRangeException(
                nameof(openingBalance));

        _balance = openingBalance;
    }

    public long Balance
    {
        get
        {
            lock (_gate)
            {
                return _balance;
            }
        }
    }

    public bool TryWithdraw(long amount)
    {
        if (amount <= 0)
            return false;

        lock (_gate)
        {
            if (_balance < amount)
                return false;

            long candidate =
                checked(_balance - amount);

            if (candidate < 0)
                throw new InvalidOperationException(
                    "Invariant violation.");

            _balance = candidate;

            return true;
        }
    }
}
```

The critical section includes both the precondition check and state modification.

This protects the modeled account when all relevant accesses use the same object and synchronization mechanism.

It does not protect independent copies of that account in other application processes.

## **15.6. Compare-and-swap implementation**

Compare-and-swap (CAS) is an atomic primitive that conditionally replaces a value.

Conceptually:

```plaintext
CAS(location, expected, replacement)

    If location == expected:
        location = replacement
        Return success

    Otherwise:
        Return failure
```

C# implementation:

```csharp
using System.Threading;

public sealed class AtomicAccount
{
    private long _balance;

    public AtomicAccount(long openingBalance)
    {
        if (openingBalance < 0)
            throw new ArgumentOutOfRangeException(
                nameof(openingBalance));

        _balance = openingBalance;
    }

    public long Balance =>
        Interlocked.Read(ref _balance);

    public bool TryWithdraw(long amount)
    {
        if (amount <= 0)
            return false;

        while (true)
        {
            long observed =
                Interlocked.Read(ref _balance);

            if (observed < amount)
                return false;

            long candidate =
                checked(observed - amount);

            long previous =
                Interlocked.CompareExchange(
                    ref _balance,
                    candidate,
                    observed);

            if (previous == observed)
                return true;

            // Another operation changed the balance.
            // Retry using the new observed state.
        }
    }
}
```

This is suitable for demonstrating a single atomic balance variable.

It does not atomically update a second account, insert a ledger record or persist an idempotency key.

The retry loop also does not guarantee that every individual caller completes within a bounded number of attempts under contention.

## **15.7. State machine implementation**

```csharp
public enum PaymentStatus
{
    Created,
    Validated,
    Authorized,
    Posted,
    Settled,
    Rejected
}

public enum PaymentEvent
{
    Validate,
    Authorize,
    LedgerCommitted,
    SettlementConfirmed,
    DefinitiveRejection
}

public static class PaymentStateMachine
{
    public static PaymentStatus Transition(
        PaymentStatus current,
        PaymentEvent paymentEvent)
    {
        return (current, paymentEvent) switch
        {
            (PaymentStatus.Created,
             PaymentEvent.Validate)
                => PaymentStatus.Validated,

            (PaymentStatus.Validated,
             PaymentEvent.Authorize)
                => PaymentStatus.Authorized,

            (PaymentStatus.Authorized,
             PaymentEvent.LedgerCommitted)
                => PaymentStatus.Posted,

            (PaymentStatus.Posted,
             PaymentEvent.SettlementConfirmed)
                => PaymentStatus.Settled,

            (PaymentStatus.Created,
             PaymentEvent.DefinitiveRejection)
                => PaymentStatus.Rejected,

            (PaymentStatus.Validated,
             PaymentEvent.DefinitiveRejection)
                => PaymentStatus.Rejected,

            (PaymentStatus.Authorized,
             PaymentEvent.DefinitiveRejection)
                => PaymentStatus.Rejected,

            _ => throw new InvalidOperationException(
                $"Invalid transition: " +
                $"{current} + {paymentEvent}")
        };
    }
}
```

Example:

```csharp
var status = PaymentStatus.Created;

status = PaymentStateMachine.Transition(
    status,
    PaymentEvent.Validate);

status = PaymentStateMachine.Transition(
    status,
    PaymentEvent.Authorize);

Console.WriteLine(status);
// Authorized
```

An invalid transition:

```csharp
PaymentStateMachine.Transition(
    PaymentStatus.Created,
    PaymentEvent.SettlementConfirmed);
```

Expected result:

```plaintext
InvalidOperationException
```

The event names represent already-verified facts. An untrusted client must not be able to declare `LedgerCommitted` and thereby cause an authoritative payment transition.

## **15.8. Balanced ledger journal implementation**

```csharp
public enum EntrySide
{
    Debit,
    Credit
}

public sealed record LedgerEntry(
    string AccountId,
    string Currency,
    EntrySide Side,
    long AmountMinor);

public static class JournalValidator
{
    public static void Validate(
        IReadOnlyCollection<LedgerEntry> entries)
    {
        ArgumentNullException.ThrowIfNull(entries);

        if (entries.Count < 2)
            throw new ArgumentException(
                "A journal requires multiple entries.");

        foreach (var entry in entries)
        {
            if (entry.AmountMinor <= 0)
                throw new ArgumentException(
                    "Entry amount must be positive.");

            if (string.IsNullOrWhiteSpace(
                entry.AccountId))
                throw new ArgumentException(
                    "Account is required.");

            if (string.IsNullOrWhiteSpace(
                entry.Currency))
                throw new ArgumentException(
                    "Currency is required.");

            if (!Enum.IsDefined(entry.Side))
                throw new ArgumentException(
                    "Invalid entry side.");
        }

        foreach (var group in
                 entries.GroupBy(e => e.Currency))
        {
            decimal debits = group
                .Where(e => e.Side == EntrySide.Debit)
                .Sum(e => (decimal)e.AmountMinor);

            decimal credits = group
                .Where(e => e.Side == EntrySide.Credit)
                .Sum(e => (decimal)e.AmountMinor);

            if (debits != credits)
            {
                throw new InvalidOperationException(
                    $"Unbalanced journal: {group.Key}");
            }
        }
    }
}
```

Example:

```csharp
LedgerEntry[] journal =
[
    new(
        "CUSTOMER-A",
        "SGD",
        EntrySide.Debit,
        30500),

    new(
        "CUSTOMER-B",
        "SGD",
        EntrySide.Credit,
        30000),

    new(
        "FEE-REVENUE",
        "SGD",
        EntrySide.Credit,
        500)
];

JournalValidator.Validate(journal);
```

Expected result: validation succeeds.

This validator establishes a balancing property. It does not establish account ownership, posting uniqueness, account existence or the correctness of the chosen accounting classifications.

## **15.9. SQL Server guarded withdrawal**

Create a simplified account table.

```sql
CREATE TABLE dbo.Account
(
    AccountId BIGINT NOT NULL PRIMARY KEY,

    BalanceMinor BIGINT NOT NULL,

    Currency CHAR(3) NOT NULL,

    Status VARCHAR(20) NOT NULL,

    CONSTRAINT CK_Account_Balance
        CHECK (BalanceMinor >= 0)
);
```

Use an atomic guarded update:

```sql
UPDATE dbo.Account
SET BalanceMinor = BalanceMinor - @AmountMinor
WHERE AccountId = @AccountId
  AND @AmountMinor > 0
  AND BalanceMinor >= @AmountMinor
  AND Status = 'Active';
```

Unlike a separate read followed by an unconditional write, the condition is part of the database modification.

Inspect the result immediately:

```sql
IF @@ROWCOUNT <> 1
BEGIN
    THROW 50001,
        'Withdrawal preconditions not satisfied.',
        1;
END;
```

The row-count check is essential.

An update that affects zero rows is not a successful withdrawal.

## **15.10. SQL Server atomic transfer**

The following procedure demonstrates transaction atomicity for a simplified two-account balance transfer.

```sql
CREATE OR ALTER PROCEDURE dbo.TransferFunds
    @SourceAccountId BIGINT,
    @DestinationAccountId BIGINT,
    @AmountMinor BIGINT,
    @Currency CHAR(3)
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;

    IF @AmountMinor <= 0
       OR @AmountMinor IS NULL
    BEGIN
        THROW 50001, 'Invalid amount.', 1;
    END;

    IF @SourceAccountId IS NULL
       OR @DestinationAccountId IS NULL
       OR @SourceAccountId = @DestinationAccountId
    BEGIN
        THROW 50002, 'Invalid accounts.', 1;
    END;

    BEGIN TRY
        BEGIN TRANSACTION;

        UPDATE dbo.Account
        SET BalanceMinor =
            BalanceMinor - @AmountMinor
        WHERE AccountId = @SourceAccountId
          AND Currency = @Currency
          AND Status = 'Active'
          AND BalanceMinor >= @AmountMinor;

        IF @@ROWCOUNT <> 1
        BEGIN
            THROW 50003,
                'Source account rejected transfer.',
                1;
        END;

        UPDATE dbo.Account
        SET BalanceMinor =
            BalanceMinor + @AmountMinor
        WHERE AccountId = @DestinationAccountId
          AND Currency = @Currency
          AND Status = 'Active';

        IF @@ROWCOUNT <> 1
        BEGIN
            THROW 50004,
                'Destination account rejected transfer.',
                1;
        END;

        COMMIT TRANSACTION;
    END TRY
    BEGIN CATCH
        IF XACT_STATE() <> 0
            ROLLBACK TRANSACTION;

        THROW;
    END CATCH;
END;
```

The procedure demonstrates:

- Positive-amount validation.
- Source and destination separation.
- Currency compatibility.
- Atomic guarded debit.
- Atomic credit.
- Rollback when either modification fails.
- Database-level balance constraints.

Important limitations:

- It does not implement authentication or account ownership.
- It does not create double-entry ledger records.
- It does not provide idempotency.
- Opposite-direction concurrent transfers may deadlock.
- It assumes the procedure owns its transaction boundary.
- Production implementations must define nested transaction behavior, deadlock handling and lock acquisition strategy.

It is a transactional teaching example, not a complete banking posting procedure.

## **15.11. Durable idempotency schema**

```sql
CREATE TABLE dbo.PaymentOperation
(
    CallerId BIGINT NOT NULL,

    OperationType VARCHAR(50) NOT NULL,

    IdempotencyKey VARCHAR(100)
        COLLATE Latin1_General_100_BIN2 NOT NULL,

    RequestHash BINARY(32) NOT NULL,

    Status VARCHAR(20) NOT NULL,

    PaymentId UNIQUEIDENTIFIER NULL,

    ResponseBody NVARCHAR(MAX) NULL,

    CreatedAt DATETIME2 NOT NULL,

    CONSTRAINT PK_PaymentOperation
        PRIMARY KEY
        (
            CallerId,
            OperationType,
            IdempotencyKey
        ),

    CONSTRAINT CK_PaymentOperation_Status
        CHECK
        (
            Status IN
            (
                'Pending',
                'Completed',
                'Rejected'
            )
        )
);
```

The primary key is the authoritative uniqueness mechanism.

A typical local transaction would reserve the key, perform the financial operation and record its result atomically.

If two requests attempt to reserve the same key concurrently, one may receive a uniqueness conflict. That caller must resolve the existing operation using the appropriate transaction and error-handling policy.

The request hash should be derived from a canonical representation of the relevant semantic payload, not arbitrary JSON formatting.

## **15.12. EF Core optimistic concurrency**

A simplified SQL Server entity:

```csharp
using System.ComponentModel.DataAnnotations;

public sealed class PaymentEntity
{
    public Guid Id { get; set; }

    public PaymentStatus Status { get; set; }

    [Timestamp]
    public byte[] RowVersion { get; set; } = [];
}
```

Update example:

```csharp
using Microsoft.EntityFrameworkCore;

public static async Task AdvancePaymentAsync(
    DbContext db,
    Guid paymentId,
    PaymentEvent paymentEvent,
    CancellationToken cancellationToken)
{
    var payment = await db
        .Set<PaymentEntity>()
        .SingleAsync(
            p => p.Id == paymentId,
            cancellationToken);

    payment.Status =
        PaymentStateMachine.Transition(
            payment.Status,
            paymentEvent);

    try
    {
        await db.SaveChangesAsync(
            cancellationToken);
    }
    catch (DbUpdateConcurrencyException)
    {
        throw new InvalidOperationException(
            "Payment state changed concurrently.");
    }
}
```

With the appropriate SQL Server mapping, EF Core includes the original row version in the update predicate.

A concurrency conflict indicates that the original assumptions may no longer be valid.

The caller should reload authoritative state and re-evaluate the operation rather than blindly forcing the previous modification.

# **16. Enterprise Banking Engineering Scenario**

## **16.1. Business requirements**

Design the correctness architecture for a real-time internal banking transfer platform.

Illustrative workload:

| Requirement                   | Target                          |
| ----------------------------- | ------------------------------- |
| Customer population           | 10 million                      |
| Peak transfer requests        | 5,000 TPS                       |
| Supported currencies          | Multiple                        |
| Duplicate committed payments  | Prohibited                      |
| Unbalanced committed journals | Prohibited                      |
| Unauthorized postings         | Prohibited                      |
| Financial durability          | Defined by agreed failure model |
| Reconciliation                | Continuous and periodic         |
| Auditability                  | Complete operation history      |

The workload figures are hypothetical architecture inputs.

The actual durability, regulatory and security requirements must be established with the bank's responsible stakeholders.

## **16.2. Proposed architecture**

\#chatgpt-mermaid-\_r_8ki\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8ki\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ki\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ki\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8ki\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8ki\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8ki\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8ki\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8ki\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8ki\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8ki\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8ki\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8ki\_ p{margin:0;}#chatgpt-mermaid-\_r_8ki\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8ki\_ .label text,#chatgpt-mermaid-\_r_8ki\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ .node rect,#chatgpt-mermaid-\_r_8ki\_ .node circle,#chatgpt-mermaid-\_r_8ki\_ .node ellipse,#chatgpt-mermaid-\_r_8ki\_ .node polygon,#chatgpt-mermaid-\_r_8ki\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ .rough-node .label text,#chatgpt-mermaid-\_r_8ki\_ .node .label text,#chatgpt-mermaid-\_r_8ki\_ .image-shape .label,#chatgpt-mermaid-\_r_8ki\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8ki\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ .rough-node .label,#chatgpt-mermaid-\_r_8ki\_ .node .label,#chatgpt-mermaid-\_r_8ki\_ .image-shape .label,#chatgpt-mermaid-\_r_8ki\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8ki\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8ki\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8ki\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8ki\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_8ki\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8ki\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8ki\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8ki\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_8ki\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8ki\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8ki\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8ki\_ .icon-shape,#chatgpt-mermaid-\_r_8ki\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8ki\_ .icon-shape p,#chatgpt-mermaid-\_r_8ki\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_8ki\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8ki\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8ki\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8ki\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8ki\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8ki\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ki\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ki\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8ki\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8ki\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8ki\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8ki\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ .node rect,#chatgpt-mermaid-\_r_8ki\_ .node circle,#chatgpt-mermaid-\_r_8ki\_ .node ellipse,#chatgpt-mermaid-\_r_8ki\_ .node polygon,#chatgpt-mermaid-\_r_8ki\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8ki\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8ki\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8ki\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8ki\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8ki\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authoritative Transaction BoundaryLedger Posting ServiceOperation IdentityAccount StateJournal EntriesPosting ResultTransactional OutboxCustomer ChannelsAPI GatewayIdentity and AuthorizationPayment OrchestratorFraud and Risk EngineMessage BrokerNotification ServiceRead Model ServiceAccount ProjectionsReconciliation EngineException Management

The ledger posting service owns the critical financial commit.

The payment orchestrator coordinates the broader workflow but does not independently overwrite authoritative balances.

## **16.3. Enterprise invariant catalog**

| ID     | Invariant                                                  | Enforcement boundary         |
| ------ | ---------------------------------------------------------- | ---------------------------- |
| INV-01 | Monetary amounts use valid currency and precision          | Domain and ledger            |
| INV-02 | Posting amounts are positive                               | Domain and database          |
| INV-03 | Posted journals balance by currency                        | Ledger transaction           |
| INV-04 | One intended payment cannot post twice                     | Unique operation identity    |
| INV-05 | Prohibited overdrafts cannot occur                         | Authoritative account update |
| INV-06 | Payment transitions follow the lifecycle                   | Versioned state machine      |
| INV-07 | Posting requires valid transaction authorization           | Payment and ledger boundary  |
| INV-08 | Committed journal history cannot be silently overwritten   | Ledger access policy         |
| INV-09 | A completed posting has a durable result                   | Ledger transaction           |
| INV-10 | Financial projections reconcile with authoritative entries | Reconciliation               |
| INV-11 | Reversal references the original transaction               | Ledger domain                |
| INV-12 | Cross-tenant account access is prohibited                  | Authorization boundary       |

An invariant catalog should be maintained as an architectural artifact and linked to implementation mechanisms, tests and production monitoring.

## **16.4. Formal transfer specification**

Let:

- \\(A\\): source account.
- \\(B\\): destination account.
- \\(x\\): amount.
- \\(f\\): fee.
- \\(k\\): operation identity.
- \\(L\\): authoritative ledger.
- \\(S\\): complete relevant system state.

### **Preconditions**

\\[ x>0 \\]

\\[ f\geq0 \\]

\\[ A\neq B \\]

\\[ Currency(A)=Currency(B) \\]

\\[ Available(A)\geq x+f \\]

\\[ Authorized(k,A,B,x,f) \\]

### **Successful postconditions**

\\[ Balance'(A)=Balance(A)-x-f \\]

\\[ Balance'(B)=Balance(B)+x \\]

A balanced journal exists for operation \\(k\\).

\\[ \exists!j\in L':OperationId(j)=k \\]

For the fee-inclusive journal:

\\[ Debit_A=Credit_B+Credit\_{Fee} \\]

### **Frame conditions**

Unrelated customer balances remain unchanged.

Other state, such as audit records, fee accounts, payment status and outbox records, may change only according to the specification.

### **Rejected operation**

If the operation is definitively rejected before posting:

\\[ Balance'(A)=Balance(A) \\]

\\[ Balance'(B)=Balance(B) \\]

No committed financial journal is created for that rejected operation.

A rejection record or audit event may still be persisted.

## **16.5. Transaction authorization binding**

Suppose a customer approves a transfer of SGD 500 to Account B.

The approval must not be reusable for a transfer of SGD 5,000 to Account C.

A transaction authorization record can bind:

```plaintext
AuthorizationId
CustomerId
SourceAccountId
DestinationAccountId
Amount
Currency
Fee
Expiration
OperationIdentity
AuthorizationStatus
```

The commit boundary must verify the binding and enforce the defined consumption policy.

This is stronger than merely checking that the customer has an active authentication session.

## **16.6. Ledger reversal**

Suppose an incorrect transfer of SGD 300 was posted.

Original journal:

| Account              | Debit | Credit |
| -------------------- | ----- | ------ |
| Customer A liability | 300   | 0      |
| Customer B liability | 0     | 300    |

A full reversal may produce:

| Account              | Debit | Credit |
| -------------------- | ----- | ------ |
| Customer B liability | 300   | 0      |
| Customer A liability | 0     | 300    |

Both journals remain part of the accounting history.

The reversal is a new financial operation with its own identity, authorization and business rules.

A reversal may be rejected or require a specialized recovery workflow if the destination funds are no longer available.

## **16.7. Reconciliation architecture**

Reconciliation independently compares related representations of financial state.

\#chatgpt-mermaid-\_r_8kn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8kn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8kn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8kn\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8kn\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8kn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8kn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8kn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8kn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8kn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8kn\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8kn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8kn\_ p{margin:0;}#chatgpt-mermaid-\_r_8kn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8kn\_ .label text,#chatgpt-mermaid-\_r_8kn\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ .node rect,#chatgpt-mermaid-\_r_8kn\_ .node circle,#chatgpt-mermaid-\_r_8kn\_ .node ellipse,#chatgpt-mermaid-\_r_8kn\_ .node polygon,#chatgpt-mermaid-\_r_8kn\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ .rough-node .label text,#chatgpt-mermaid-\_r_8kn\_ .node .label text,#chatgpt-mermaid-\_r_8kn\_ .image-shape .label,#chatgpt-mermaid-\_r_8kn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8kn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ .rough-node .label,#chatgpt-mermaid-\_r_8kn\_ .node .label,#chatgpt-mermaid-\_r_8kn\_ .image-shape .label,#chatgpt-mermaid-\_r_8kn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8kn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8kn\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8kn\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8kn\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_8kn\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8kn\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8kn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8kn\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_8kn\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8kn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8kn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8kn\_ .icon-shape,#chatgpt-mermaid-\_r_8kn\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8kn\_ .icon-shape p,#chatgpt-mermaid-\_r_8kn\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_8kn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8kn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8kn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8kn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8kn\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8kn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8kn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8kn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8kn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8kn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8kn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8kn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8kn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8kn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ .node rect,#chatgpt-mermaid-\_r_8kn\_ .node circle,#chatgpt-mermaid-\_r_8kn\_ .node ellipse,#chatgpt-mermaid-\_r_8kn\_ .node polygon,#chatgpt-mermaid-\_r_8kn\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8kn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8kn\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8kn\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8kn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8kn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authoritative LedgerReconciliation EngineAccount Balance ProjectionPayment Status RecordsSettlement RecordsConsistent?Record successfulreconciliationCreate exceptionInvestigate and resolveAuthorized correctiveoperationYesNo

Example checks:

\\[ ProjectedBalance(a)=ReconstructedBalance(a) \\]

\\[ PostedPaymentCount= MatchingUniqueLedgerOperationCount \\]

\\[ SettlementExpected-SettlementActual= OutstandingDifference \\]

Comparisons must use compatible cutoff times, currencies and completeness assumptions.

Otherwise, normal processing lag may be mistaken for financial inconsistency.

## **16.8. Production correctness indicators**

Traditional operational metrics are not sufficient.

| Metric                           | Interpretation                               |
| -------------------------------- | -------------------------------------------- |
| Unbalanced committed journals    | Critical accounting violation                |
| Duplicate financial postings     | Critical uniqueness violation                |
| Unauthorized postings            | Critical security violation                  |
| Reconciliation discrepancies     | Potential cross-system inconsistency         |
| Invalid state transitions        | Programming, concurrency or workflow problem |
| Idempotency payload conflicts    | Client misuse or unexpected retry behavior   |
| Optimistic concurrency conflicts | Contention and retry pressure                |
| Unknown payment outcomes         | Unresolved operational state                 |
| Outbox backlog age               | Event publication progress                   |
| Pending payment age              | Workflow liveness                            |

A target of zero correctness violations is not itself proof that no violations occurred. Monitoring must have adequate coverage and trustworthy data sources.

# **17. Practical Laboratories and Controlled Experiments**

The following laboratories use synthetic financial data and independent local examples.

## **Laboratory 1 — Explore contract violations**

**Objective:** Understand preconditions, postconditions and invariant preservation.

Create a console project:

```bash
dotnet new console -n ContractLab
cd ContractLab
```

Include `Withdrawal` from Section 15.2.

```csharp
Console.WriteLine(
    Withdrawal.Execute(100, 30));
```

Expected result:

```plaintext
70
```

Run separate cases using the following inputs.

| Balance | Amount | Expected outcome      |
| ------- | ------ | --------------------- |
| 100     | 30     | 70                    |
| 100     | 100    | 0                     |
| 100     | 101    | Insufficient funds    |
| 100     | 0      | Invalid amount        |
| 100     | −10    | Invalid amount        |
| −100    | 10     | Invalid initial state |

This demonstrates that both invalid operation inputs and invalid starting states require explicit handling.

## **Laboratory 2 — Deterministic lost-update reproduction**

**Objective:** Reproduce a race condition without relying on random thread scheduling.

```csharp
long balance = 100;

using var barrier = new Barrier(2);

bool Withdraw()
{
    long observed = balance;

    if (observed < 80)
        return false;

    // Both workers must finish reading
    // before either worker writes.
    barrier.SignalAndWait();

    balance = observed - 80;

    return true;
}

Task<bool> a = Task.Run(Withdraw);
Task<bool> b = Task.Run(Withdraw);

bool[] results = await Task.WhenAll(a, b);

Console.WriteLine(
    $"Successful withdrawals: " +
    $"{results.Count(x => x)}");

Console.WriteLine(
    $"Final balance: {balance}");
```

Expected:

```plaintext
Successful withdrawals: 2
Final balance: 20
```

The barrier deliberately creates the problematic interleaving.

Expected financial balance based on successful withdrawals:

\\[ 100-2(80)=-60 \\]

The recorded balance of 20 is inconsistent with the successful effects.

## **Laboratory 3 — Correct concurrent withdrawals**

**Objective:** Compare unsafe and synchronized implementations.

Use `LockedAccount` from Section 15.5.

```csharp
var account = new LockedAccount(100);

Task<bool> a = Task.Run(
    () => account.TryWithdraw(80));

Task<bool> b = Task.Run(
    () => account.TryWithdraw(80));

bool[] results = await Task.WhenAll(a, b);

Console.WriteLine(
    $"Successful withdrawals: " +
    $"{results.Count(x => x)}");

Console.WriteLine(
    $"Final balance: {account.Balance}");
```

Expected:

```plaintext
Successful withdrawals: 1
Final balance: 20
```

Repeat using `AtomicAccount` from Section 15.6.

Both correct implementations should preserve the modeled financial invariants.

Their throughput, CPU usage and contention behavior may differ.

## **Laboratory 4 — SQL transaction rollback**

**Objective:** Demonstrate atomic rollback after a partial modification.

Create the account table from Section 15.9.

```sql
INSERT INTO dbo.Account
(
    AccountId,
    BalanceMinor,
    Currency,
    Status
)
VALUES
    (1, 100000, 'SGD', 'Active'),
    (2, 50000, 'SGD', 'Active');
```

Execute:

```sql
BEGIN TRY
    BEGIN TRANSACTION;

    UPDATE dbo.Account
    SET BalanceMinor = BalanceMinor - 30000
    WHERE AccountId = 1;

    THROW 50010,
        'Simulated failure before credit.',
        1;

    UPDATE dbo.Account
    SET BalanceMinor = BalanceMinor + 30000
    WHERE AccountId = 2;

    COMMIT TRANSACTION;
END TRY
BEGIN CATCH
    IF XACT_STATE() <> 0
        ROLLBACK TRANSACTION;
END CATCH;

SELECT *
FROM dbo.Account
ORDER BY AccountId;
```

Expected balances:

| Account | BalanceMinor |
| ------- | ------------ |
| 1       | 100000       |
| 2       | 50000        |

The debit was not independently committed.

This demonstrates rollback behavior for the modeled transaction, not crash durability under every database configuration.

## **Laboratory 5 — Concurrent guarded SQL updates**

**Objective:** Observe authoritative concurrency enforcement.

Set a test account's balance to 100 minor units.

In two separate database sessions, execute:

```sql
UPDATE dbo.Account
SET BalanceMinor = BalanceMinor - 80
WHERE AccountId = 1
  AND BalanceMinor >= 80;

SELECT @@ROWCOUNT AS AffectedRows;
```

Expected combined outcome:

| Observation        | Expected |
| ------------------ | -------- |
| Successful updates | 1        |
| Rejected updates   | 1        |
| Final balance      | 20       |

Depending on transaction isolation, surrounding workload and configuration, blocking or other concurrency outcomes may need to be handled.

## **Laboratory 6 — Ledger journal validation**

Use `JournalValidator` from Section 15.8.

Construct three journals.

| Journal | Debit total | Credit total | Expected |
| ------- | ----------- | ------------ | -------- |
| A       | 300         | 300          | Valid    |
| B       | 300         | 299          | Rejected |
| C       | 305         | 300 + 5      | Valid    |

Then create a journal with SGD debit entries and USD credit entries without the required currency-specific balancing entries.

Expected: rejection.

The purpose is to demonstrate that accounting invariants must be checked within the correct currency boundary.

## **Laboratory 7 — Idempotency uniqueness**

Create `PaymentOperation` from Section 15.11.

Attempt to insert the same caller, operation type and idempotency key twice.

```sql
DECLARE @Hash BINARY(32) =
    HASHBYTES('SHA2_256', 'synthetic-request');

INSERT INTO dbo.PaymentOperation
(
    CallerId,
    OperationType,
    IdempotencyKey,
    RequestHash,
    Status,
    CreatedAt
)
VALUES
(
    1001,
    'Transfer',
    'request-001',
    @Hash,
    'Pending',
    SYSUTCDATETIME()
);
```

Repeat the same insert.

Expected: a primary-key uniqueness violation.

The database protects the operation identity even if multiple application workers attempt insertion.

The application must still implement correct conflict resolution and atomic financial effect recording.

## **Laboratory 8 — State machine exploration**

Use the `PaymentStateMachine` implementation.

Explore the following sequences.

| Sequence                                  | Expected result       |
| ----------------------------------------- | --------------------- |
| Created → Validated → Authorized → Posted | Valid                 |
| Created → Rejected                        | Valid                 |
| Created → Posted                          | Invalid               |
| Posted → Rejected                         | Invalid in this model |
| Settled → Authorized                      | Invalid               |
| Rejected → Posted                         | Invalid               |

The experiment demonstrates the difference between a valid status value and a valid transition.

## **Laboratory 9 — Formal model with TLA+**

TLA+ allows a system to be described using states, actions and properties.

The following is a small transfer model.

```plaintext
---------------- MODULE Transfer ----------------
EXTENDS Naturals

VARIABLES a, b

vars == <<a, b>>

Init ==
    /\ a = 100
    /\ b = 50

Transfer(x) ==
    /\ x \in 1..a
    /\ a' = a - x
    /\ b' = b + x

Next ==
    \E x \in 1..100 : Transfer(x)

Spec ==
    Init /\ [][Next]_vars

NonNegative ==
    /\ a >= 0
    /\ b >= 0

Conservation ==
    a + b = 150

=================================================
```

TLC configuration:

```plaintext
SPECIFICATION Spec

INVARIANTS
    NonNegative
    Conservation
```

The model starts with a total of 150 and permits transfers from A to B.

The expected result is that the specified invariants hold throughout its reachable state space.

To introduce an incorrect transition, replace:

```plaintext
/\ b' = b + x
```

With:

```plaintext
/\ b' = b
```

The conservation invariant should then fail.

This is a finite, simplified formal model. It does not represent real database isolation, concurrent clients, fees, retries or distributed failures.

# **18. Software Testing, Property-Based Testing and Verification**

## **18.1. Testing versus formal verification**

| Technique                 | Primary purpose                                           |
| ------------------------- | --------------------------------------------------------- |
| Unit testing              | Verify selected component behaviors                       |
| Integration testing       | Verify interactions with actual dependencies              |
| Property-based testing    | Check general properties over generated inputs            |
| Model-based testing       | Compare implementation behavior against an abstract model |
| Model checking            | Explore reachable states of a formal model                |
| Deductive verification    | Prove properties using logical reasoning                  |
| Fault injection           | Investigate behavior under controlled failures            |
| Production reconciliation | Detect inconsistencies in operational data                |

Passing tests increases confidence.

It does not generally prove that every possible execution is correct.

## **18.2. Unit tests with xUnit**

Create a standalone test project:

```bash
dotnet new xunit -n CorrectnessTests
cd CorrectnessTests
```

Include the relevant classes from Section 15.

```csharp
using Xunit;

public sealed class WithdrawalTests
{
    [Theory]
    [InlineData(100, 30, 70)]
    [InlineData(100, 100, 0)]
    [InlineData(1000, 1, 999)]
    public void ValidWithdrawal_PreservesContract(
        long balance,
        long amount,
        long expected)
    {
        long actual =
            Withdrawal.Execute(balance, amount);

        Assert.Equal(expected, actual);
        Assert.True(actual >= 0);
    }

    [Fact]
    public void ExcessWithdrawal_IsRejected()
    {
        Assert.Throws<InvalidOperationException>(
            () => Withdrawal.Execute(100, 101));
    }

    [Fact]
    public void NegativeAmount_IsRejected()
    {
        Assert.Throws<ArgumentOutOfRangeException>(
            () => Withdrawal.Execute(100, -10));
    }

    [Fact]
    public void InvalidInitialState_IsRejected()
    {
        Assert.Throws<InvalidOperationException>(
            () => Withdrawal.Execute(-100, 10));
    }
}
```

## **18.3. Testing conservation**

```csharp
public sealed class TransferTests
{
    [Theory]
    [InlineData(1000, 500, 300)]
    [InlineData(100, 0, 100)]
    [InlineData(1, 1, 1)]
    public void Transfer_PreservesTotalBalance(
        long source,
        long destination,
        long amount)
    {
        var result =
            TransferCalculator.Transfer(
                source,
                destination,
                amount);

        Assert.Equal(
            source + destination,
            result.SourceBalance +
            result.DestinationBalance);

        Assert.True(result.SourceBalance >= 0);
        Assert.True(result.DestinationBalance >= 0);
    }
}
```

The tests use small values for which the assertion arithmetic cannot overflow.

Boundary-value testing should separately exercise the full supported numerical range.

## **18.4. Property-based testing**

Traditional example-based testing specifies particular inputs.

```plaintext
Transfer(1000, 500, 300)
```

Property-based testing specifies general relationships.

\\[ \forall a,b,x: Valid(a,b,x) \Rightarrow Transfer(a,b,x).Total=a+b \\]

Useful banking properties include:

| Property               | Expected behavior                                            |
| ---------------------- | ------------------------------------------------------------ |
| Conservation           | Closed transfer preserves total                              |
| Non-negativity         | Successful withdrawal respects balance policy                |
| Idempotency            | Repeated operation identity does not repeat effect           |
| Rejection preservation | Rejected operation leaves financial state unchanged          |
| Journal balancing      | Debits equal credits per currency                            |
| Transition validity    | Every accepted transition belongs to the transition relation |
| Frame condition        | Unrelated balances remain unchanged                          |

## **18.5. FsCheck property-based test**

Install FsCheck's xUnit integration:

```bash
dotnet add package FsCheck.Xunit
```

Example using the `Property` attribute:

```csharp
using FsCheck.Xunit;

public sealed class TransferProperties
{
    [Property(MaxTest = 10000)]
    public bool TransferPreservesConservation(
        int sourceSeed,
        int destinationSeed,
        int amountSeed)
    {
        long source =
            Math.Abs((long)sourceSeed) + 1;

        long destination =
            Math.Abs((long)destinationSeed);

        long amount =
            Math.Abs((long)amountSeed)
            % source + 1;

        var result =
            TransferCalculator.Transfer(
                source,
                destination,
                amount);

        return
            result.SourceBalance >= 0 &&
            result.DestinationBalance >= 0 &&
            result.SourceBalance +
            result.DestinationBalance ==
            source + destination;
    }
}
```

The seed transformation constructs valid transfer inputs.

Casting to `long` before `Math.Abs` avoids the `int.MinValue` absolute-value overflow case.

This property does not cover invalid inputs or the entire `long` range. Additional generators and boundary tests are needed.

## **18.6. Model-based testing**

Model-based testing uses a simpler reference model to predict expected behavior.

\#chatgpt-mermaid-\_r_8oa\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8oa\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8oa\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8oa\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8oa\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8oa\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8oa\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8oa\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8oa\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8oa\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8oa\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8oa\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8oa\_ p{margin:0;}#chatgpt-mermaid-\_r_8oa\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8oa\_ .label text,#chatgpt-mermaid-\_r_8oa\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ .node rect,#chatgpt-mermaid-\_r_8oa\_ .node circle,#chatgpt-mermaid-\_r_8oa\_ .node ellipse,#chatgpt-mermaid-\_r_8oa\_ .node polygon,#chatgpt-mermaid-\_r_8oa\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ .rough-node .label text,#chatgpt-mermaid-\_r_8oa\_ .node .label text,#chatgpt-mermaid-\_r_8oa\_ .image-shape .label,#chatgpt-mermaid-\_r_8oa\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8oa\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ .rough-node .label,#chatgpt-mermaid-\_r_8oa\_ .node .label,#chatgpt-mermaid-\_r_8oa\_ .image-shape .label,#chatgpt-mermaid-\_r_8oa\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8oa\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8oa\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8oa\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8oa\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_8oa\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8oa\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8oa\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8oa\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_8oa\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8oa\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8oa\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8oa\_ .icon-shape,#chatgpt-mermaid-\_r_8oa\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8oa\_ .icon-shape p,#chatgpt-mermaid-\_r_8oa\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_8oa\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8oa\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8oa\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8oa\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8oa\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8oa\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8oa\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8oa\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8oa\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8oa\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8oa\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8oa\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ .node rect,#chatgpt-mermaid-\_r_8oa\_ .node circle,#chatgpt-mermaid-\_r_8oa\_ .node ellipse,#chatgpt-mermaid-\_r_8oa\_ .node polygon,#chatgpt-mermaid-\_r_8oa\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8oa\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8oa\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8oa\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8oa\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8oa\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Generate commandsequenceReference ModelSystem Under TestExpected result and stateActual result and stateEquivalent?ContinueRecord counterexampleYesNo

Example generated commands:

```plaintext
Deposit(100)
Withdraw(30)
Withdraw(90)
Deposit(50)
Withdraw(20)
```

The reference model maintains an abstract balance.

The implementation under test may use locks, SQL transactions or a remote API.

After each command, compare:

- Acceptance or rejection.
- Observable balance.
- Operation identity.
- Expected state transition.
- Required invariants.

For concurrent systems, the reference model may need to compare observed histories against permitted sequential executions rather than simply compare one fixed order.

## **18.7. Concurrency stress testing**

```csharp
using Xunit;

public sealed class ConcurrentAccountTests
{
    [Fact]
    public async Task Withdrawals_PreserveBalance()
    {
        const int openingBalance = 1000;
        const int amount = 10;
        const int attempts = 200;

        var account =
            new LockedAccount(openingBalance);

        Task<bool>[] tasks =
            Enumerable.Range(0, attempts)
                .Select(_ => Task.Run(
                    () => account.TryWithdraw(amount)))
                .ToArray();

        bool[] results =
            await Task.WhenAll(tasks);

        int successes =
            results.Count(x => x);

        Assert.Equal(100, successes);

        Assert.Equal(
            openingBalance - successes * amount,
            account.Balance);

        Assert.Equal(0L, account.Balance);
    }
}
```

Expected:

```plaintext
100 successful withdrawals
100 rejected withdrawals
Final balance = 0
```

A stress test exercises some schedules. It does not exhaustively explore every possible interleaving.

## **18.8. Model checking and state-space explosion**

A model checker explores the reachable states of a formal model.

If a system contains \\(n\\) independent Boolean variables, the theoretical number of combinations is:

\\[ |S|=2^n \\]

| Variables | Possible combinations |
| --------- | --------------------- |
| 5         | 32                    |
| 10        | 1,024                 |
| 20        | 1,048,576             |
| 30        | 1,073,741,824         |
| 40        | 1,099,511,627,776     |

0153045510203040

The chart uses the base-2 logarithm of state count to show exponential growth without compressing smaller values into an unreadable scale.

Model-checking techniques can reduce exploration costs using abstraction, symmetry reduction and other optimizations.

A successful model check establishes properties of the specified model under its explored assumptions—not automatically of every production implementation.

## **18.9. Regression and fault-injection matrix**

| Test                                | Required result                       |
| ----------------------------------- | ------------------------------------- |
| Duplicate payment request           | One committed financial effect        |
| Same key, different payload         | Contract-defined conflict             |
| Crash before database commit        | No partial committed transfer         |
| Crash after commit, before response | Existing operation result recoverable |
| Concurrent insufficient funds       | No prohibited overspending            |
| Invalid payment transition          | Rejected                              |
| Unbalanced journal                  | Cannot be posted                      |
| Cross-currency arithmetic           | Rejected or explicitly converted      |
| Arithmetic overflow                 | Controlled rejection                  |
| Unauthorized account access         | No financial effect                   |
| Duplicate outbox event              | No duplicate consumer effect          |
| Out-of-order state event            | No prohibited state regression        |
| Stale replica read                  | Cannot bypass authoritative guards    |
| Reconciliation discrepancy          | Exception detected and recorded       |

## **18.10. Actual execution results**

I executed a standalone Python model to verify the mathematical transfer invariants, explore the finite state space and reproduce the lost-update counterexample.

Valid transfer cases verified

# **4,410**

Reachable model states

# **101**

State transitions explored

# **5,050**

Invariant violations in valid model

# **0**

### **Actual verification code**

```python
from itertools import product

verified = 0

for a, b in product(range(21), repeat=2):
    for x in range(1, a + 1):

        new_a = a - x
        new_b = b + x

        assert new_a >= 0
        assert new_b >= 0
        assert new_a + new_b == a + b

        verified += 1

print("Valid transfer cases:", verified)
```

### **Exhaustive state exploration**

```python
seen = {(100, 50)}
pending = list(seen)

transitions = 0

while pending:

    a, b = pending.pop()

    assert a >= 0
    assert b >= 0
    assert a + b == 150

    for amount in range(1, a + 1):

        next_state = (
            a - amount,
            b + amount
        )

        transitions += 1

        if next_state not in seen:
            seen.add(next_state)
            pending.append(next_state)

print("Reachable states:", len(seen))
print("Transitions:", transitions)
```

Actual output:

```plaintext
Valid transfer cases: 4410
Reachable states: 101
Transitions: 5050
Lost-update counterexample reproduced
```

## **18.11. Mathematical verification of the state count**

The initial state is:

\\[ (A,B)=(100,50) \\]

The modeled transfer operation only moves funds from A to B.

Consequently, the reachable states are:

\\[ (100,50),(99,51),\ldots,(0,150) \\]

The number of reachable states is:

\\[ N=101 \\]

For a state with source balance \\(a\\), there are \\(a\\) possible positive transfer amounts.

The total number of non-stuttering transitions is therefore:

\\[ T=\sum\_{a=0}^{100}a \\]

\\[ T=\frac{100(101)}{2}=5050 \\]

The actual exploration results agree with the mathematical model.

## **18.12. Verification status and limitations**

| Implementation or experiment       | Status                           |
| ---------------------------------- | -------------------------------- |
| Mathematical transfer properties   | Executed                         |
| Bounded exhaustive transfer inputs | 4,410 cases verified             |
| Finite-state exploration           | 101 states verified              |
| Transfer transition exploration    | 5,050 transitions verified       |
| Lost-update counterexample         | Reproduced mathematically        |
| C# implementations                 | Provided, not executed           |
| xUnit tests                        | Provided, not executed           |
| FsCheck tests                      | Provided, not executed           |
| SQL Server laboratories            | Proposed, not executed           |
| TLA+ specification                 | Provided, not executed using TLC |
| Production banking architecture    | Conceptual design                |

The execution environment did not contain the .NET SDK. The Python experiments verify the simplified mathematical model, not the actual C# concurrency implementation, SQL Server transaction behavior or distributed banking architecture.

# **19. Engineering Best Practices, Anti-patterns and Limitations**

## **19.1. Best practices**

| Practice                                       | Engineering benefit                     |
| ---------------------------------------------- | --------------------------------------- |
| Define correctness before implementation       | Establishes measurable behavior         |
| Express business rules as invariants           | Makes prohibited states explicit        |
| Specify success and failure postconditions     | Prevents ambiguous outcomes             |
| Define frame conditions                        | Prevents unintended state modifications |
| Encapsulate mutable state                      | Reduces uncontrolled write paths        |
| Prefer immutable value objects                 | Simplifies local reasoning              |
| Enforce invariants at authoritative boundaries | Protects against concurrent callers     |
| Use database constraints                       | Prevents invalid persisted data         |
| Use checked monetary arithmetic                | Detects overflow                        |
| Make operation identities durable              | Enables safe retries                    |
| Model workflows as state machines              | Prevents illegal transitions            |
| Define failure assumptions                     | Clarifies guarantee boundaries          |
| Test properties, not only examples             | Improves input-space coverage           |
| Perform controlled fault injection             | Exposes failure-path defects            |
| Reconcile authoritative financial state        | Detects unexpected divergence           |

## **19.2. Anti-pattern: Check-then-act outside a transaction**

```csharp
var account = await repository.GetAsync(id);

if (account.Balance >= amount)
{
    account.Balance -= amount;

    await repository.SaveAsync(account);
}
```

The precondition may become false between the read and the write.

A safer design uses an atomic guarded update, an appropriate transaction isolation mechanism or a version-based concurrency check.

## **19.3. Anti-pattern: Assuming HTTP success means business correctness**

```http
HTTP/1.1 200 OK
```

A successful HTTP response does not establish that:

- The financial transaction was correctly posted.
- The correct customer was charged.
- The ledger balances.
- The operation was not duplicated.
- The committed result is durable.

Transport-level success and business-level correctness are separate properties.

## **19.4. Anti-pattern: Blind retries**

```csharp
while (true)
{
    try
    {
        await paymentService.TransferAsync(request);
        break;
    }
    catch
    {
        // Retry every failure.
    }
}
```

Problems include:

- Duplicate financial effects.
- Unbounded execution.
- Retry storms.
- Concealed programming errors.
- Repeated permanent failures.

A correct retry policy distinguishes transient failures, permanent rejections, concurrency conflicts and unknown outcomes. It also requires appropriate operation identities and execution deadlines.

## **19.5. Anti-pattern: Treating a distributed lock as sufficient**

```plaintext
Acquire distributed lock
Modify financial state
Release distributed lock
```

A lease can expire while its original owner is paused.

A second worker may acquire ownership while the first worker later resumes.

Without an authoritative mechanism such as fencing tokens, the original worker may still perform an obsolete write.

Distributed coordination must be integrated with the protected resource's correctness mechanism.

## **19.6. Anti-pattern: Assuming a balanced ledger proves financial correctness**

A journal can balance while containing:

- Incorrect account identifiers.
- Incorrect amounts.
- Duplicate postings.
- Unauthorized transactions.
- Incorrect accounting classifications.
- Incorrect currency treatment.

Accounting balance is necessary for a conventional double-entry journal, but it is not sufficient for overall financial correctness.

## **19.7. Anti-pattern: Silently correcting invalid financial state**

```sql
UPDATE Account
SET BalanceMinor = 0
WHERE BalanceMinor < 0;
```

This may conceal a serious accounting or concurrency defect and destroy evidence needed for investigation.

Corrective financial actions should follow controlled reconciliation, authorization and auditable posting procedures.

## **19.8. Anti-pattern: Treating eventual consistency as a universal solution**

```plaintext
Accept every withdrawal locally.
Synchronize balances later.
```

If replicas can independently spend the same funds, later synchronization cannot guarantee that prohibited overspending never occurred.

Eventual consistency is appropriate only when the required invariants tolerate the intermediate behavior or another mechanism protects the constrained resource.

## **19.9. Anti-pattern: Equating test coverage with correctness**

```plaintext
Code coverage: 100%
```

This does not imply:

```plaintext
Correctness: 100%
```

Coverage measures which implementation elements were exercised.

It does not establish that:

- Assertions were adequate.
- All relevant input combinations were explored.
- All concurrent schedules were tested.
- The specification was correct.
- Distributed failure scenarios were covered.

## **19.10. Anti-pattern: Confusing compensation with rollback**

A refund does not erase the original payment.

A compensating transaction may introduce new fees, delays, audit events, external effects and business obligations.

A saga must define which compensations are possible and which operations are irreversible.

## **19.11. Correctness engineering decision framework**

\#chatgpt-mermaid-\_r_8r0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8r0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_8r0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8r0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8r0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8r0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8r0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8r0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8r0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8r0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8r0\_ p{margin:0;}#chatgpt-mermaid-\_r_8r0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8r0\_ .label text,#chatgpt-mermaid-\_r_8r0\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ .node rect,#chatgpt-mermaid-\_r_8r0\_ .node circle,#chatgpt-mermaid-\_r_8r0\_ .node ellipse,#chatgpt-mermaid-\_r_8r0\_ .node polygon,#chatgpt-mermaid-\_r_8r0\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ .rough-node .label text,#chatgpt-mermaid-\_r_8r0\_ .node .label text,#chatgpt-mermaid-\_r_8r0\_ .image-shape .label,#chatgpt-mermaid-\_r_8r0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8r0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ .rough-node .label,#chatgpt-mermaid-\_r_8r0\_ .node .label,#chatgpt-mermaid-\_r_8r0\_ .image-shape .label,#chatgpt-mermaid-\_r_8r0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8r0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8r0\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8r0\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8r0\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_8r0\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8r0\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8r0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8r0\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_8r0\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8r0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_8r0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8r0\_ .icon-shape,#chatgpt-mermaid-\_r_8r0\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_8r0\_ .icon-shape p,#chatgpt-mermaid-\_r_8r0\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_8r0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8r0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_8r0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8r0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8r0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8r0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8r0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8r0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8r0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8r0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8r0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_8r0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8r0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8r0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ .node rect,#chatgpt-mermaid-\_r_8r0\_ .node circle,#chatgpt-mermaid-\_r_8r0\_ .node ellipse,#chatgpt-mermaid-\_r_8r0\_ .node polygon,#chatgpt-mermaid-\_r_8r0\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8r0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8r0\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8r0\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8r0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_8r0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identify businessrequirementDefine formal propertyIdentify authoritative stateDefine valid states andtransitionsCan concurrent operationsviolate property?Choose concurrency controlUse simpler localenforcementDoes invariant span multiplesystems?Design coordination orinvariant-preservingworkflowEnforce within localtransactionSpecify failure and recoverysemanticsDefine idempotency andretry behaviorVerify through proofs,models and testsMonitor and reconcile inproductionYesNoYesNo

## **19.12. Architecture review checklist**

Use this checklist when reviewing a proposed system design.

**Correctness architecture review**

0/14

Business invariants are explicitly documented.

Authoritative state ownership is defined.

Preconditions and postconditions are specified.

Failure and rejection semantics are documented.

Valid and invalid state transitions are identified.

Concurrency control protects the required invariants.

Transaction boundaries are explicitly defined.

Duplicate requests cannot create prohibited effects.

Unknown transaction outcomes can be resolved.

Monetary precision and currency rules are defined.

Security-sensitive checks occur at the required boundary.

Recovery preserves committed business state.

Reconciliation detects cross-system discrepancies.

Verification assumptions and limitations are documented.

&#x20;Copy architecture checklist

This is an engineering review checklist, not a knowledge assessment.

# **20. Summary, References and Next Lesson**

## **20.1. Consolidated engineering knowledge**

| Concept                 | Fundamental understanding                                                |
| ----------------------- | ------------------------------------------------------------------------ |
| Functional correctness  | Implementation satisfies its functional specification                    |
| Formal specification    | Precise mathematical description of required behavior                    |
| Predicate               | Boolean-valued expression over state or inputs                           |
| Precondition            | Required condition before an operation                                   |
| Postcondition           | Guaranteed condition after a specified outcome                           |
| Frame condition         | Restricts which state may change                                         |
| Invariant               | Property preserved across designated valid states                        |
| Design by Contract      | Explicit component obligations and guarantees                            |
| Hoare logic             | Formal reasoning about program commands                                  |
| Weakest precondition    | Least restrictive condition sufficient for the specified guarantee       |
| Partial correctness     | Correct result if execution terminates normally                          |
| Total correctness       | Partial correctness plus termination                                     |
| Safety                  | Prohibited behavior never occurs                                         |
| Liveness                | Required progress eventually occurs                                      |
| Finite state machine    | Explicit states and transition rules                                     |
| Race condition          | Incorrect behavior caused by execution timing or ordering                |
| Atomicity               | Indivisible effect within a defined boundary                             |
| Linearizability         | Concurrent operations respect an equivalent real-time sequential history |
| Serializability         | Transactions behave equivalently to a serial execution                   |
| Idempotency             | Repeated operation does not repeat the specified effect                  |
| Conservation            | Defined quantities remain preserved across valid transitions             |
| Double-entry accounting | Debit and credit entries balance                                         |
| Invariant confluence    | Independent valid changes can merge without violating invariants         |
| Property-based testing  | Tests general properties using generated inputs                          |
| Model-based testing     | Compares implementation behavior with an abstract reference model        |
| Model checking          | Explores a formal model's reachable states                               |

## **20.2. Master formula reference**

| Concept                  | Mathematical representation                      |
| ------------------------ | ------------------------------------------------ |
| State transition         | \\(S'=F(S,I)\\)                                  |
| Initial invariant        | \\(Init(S)\Rightarrow Inv(S)\\)                  |
| Invariant preservation   | \\(Inv(S)\land Next(S,S')\Rightarrow Inv(S')\\)  |
| Hoare triple             | \\(\\{P\\}C\\{Q\\}\\)                            |
| Total correctness        | \\(PartialCorrectness\land Termination\\)        |
| Safety                   | \\(\Box Inv\\)                                   |
| Eventual progress        | \\(\Box(Accepted\Rightarrow\Diamond Terminal)\\) |
| Idempotency              | \\(f(f(x))=f(x)\\)                               |
| Optimistic concurrency   | \\(V\_{current}=V\_{expected}\\)                 |
| Withdrawal guard         | \\(b\geq a\land a>0\\)                           |
| Withdrawal result        | \\(b'=b-a\\)                                     |
| Financial conservation   | \\(A'+B'=A+B\\)                                  |
| Double-entry invariant   | \\(\sum Debits=\sum Credits\\)                   |
| Accounting equation      | \\(Assets=Liabilities+Equity\\)                  |
| Serialized capacity      | \\(X\_{max}\leq1/T_c\\)                          |
| Queue utilization        | \\(\rho=\lambda/\mu\\)                           |
| Expected retry attempts  | \\(E[N]=1/(1-p)\\)                               |
| Boolean state-space size | \\(\|S\|=2^n\\)                                  |
| Amdahl's Law             | \\(Speedup(N)=1/(s+(1-s)/N)\\)                   |

## **20.3. Fundamental architecture principles**

**Correctness precedes optimization.**

Increasing the throughput of an incorrect operation only allows the system to produce incorrect results faster.

**Every permitted state transition must preserve the required invariants.**

Valid initialization alone does not guarantee future correctness.

**Enforce critical preconditions at the authoritative modification boundary.**

Earlier validation may become obsolete because of concurrent changes.

**Retries require explicit correctness semantics.**

A timeout does not prove that the original operation failed.

**Financial correctness requires multiple independent invariants.**

Accounting balance, authorization, uniqueness, conservation and lifecycle correctness must work together.

**Testing and formal verification provide different kinds of evidence.**

Neither compensates for an incorrect specification or invalid environmental assumptions.

## **20.4. Recommended textbook references**

| Book                                                 | Author                                               | Relevant topics                                              |
| ---------------------------------------------------- | ---------------------------------------------------- | ------------------------------------------------------------ |
| Designing Data-Intensive Applications                | Martin Kleppmann and Chris Riccomini, second edition | Transactions, consistency, distributed correctness           |
| Object-Oriented Software Construction                | Bertrand Meyer                                       | Design by Contract, class invariants, behavioral correctness |
| A Discipline of Programming                          | Edsger W. Dijkstra                                   | Weakest preconditions, formal reasoning                      |
| The Science of Programming                           | David Gries                                          | Program derivation and correctness proofs                    |
| Specifying Systems                                   | Leslie Lamport                                       | TLA+, temporal logic, concurrent systems                     |
| Principles of Concurrent and Distributed Programming | M. Ben-Ari                                           | Concurrency, synchronization, safety and liveness            |
| The Art of Multiprocessor Programming                | Maurice Herlihy and collaborators                    | Atomic operations, linearizability, concurrent algorithms    |
| Database Internals                                   | Alex Petrov                                          | Transactions, storage engines and distributed consistency    |
| Transaction Processing: Concepts and Techniques      | Jim Gray and Andreas Reuter                          | Transaction correctness, recovery and concurrency            |
| Domain-Driven Design                                 | Eric Evans                                           | Domain invariants, aggregates and business boundaries        |
| Software Architecture: The Hard Parts                | Neal Ford and collaborators                          | Distributed transactions, architectural trade-offs           |
| Release It!                                          | Michael Nygard                                       | Failure handling and production stability                    |

## **20.5. Foundational research papers**

| Research paper                                                         | Authors                             | Contribution                                    |
| ---------------------------------------------------------------------- | ----------------------------------- | ----------------------------------------------- |
| An Axiomatic Basis for Computer Programming (1969)                     | C. A. R. Hoare                      | Hoare logic                                     |
| Proving the Correctness of Multiprocess Programs (1977)                | Leslie Lamport                      | Concurrent correctness reasoning                |
| Defining Liveness (1985)                                               | Bowen Alpern, Fred B. Schneider     | Formal safety and liveness                      |
| Linearizability: A Correctness Condition for Concurrent Objects (1990) | Maurice Herlihy, Jeannette Wing     | Linearizability                                 |
| Sagas (1987)                                                           | Hector Garcia-Molina, Kenneth Salem | Long-running transactional workflows            |
| A Critique of ANSI SQL Isolation Levels (1995)                         | Hal Berenson and collaborators      | Transaction isolation anomalies                 |
| The Escrow Transactional Method (1986)                                 | Patrick O'Neil                      | Coordination-efficient resource constraints     |
| Coordination Avoidance in Database Systems (2014)                      | Peter Bailis and collaborators      | Invariant confluence and coordination avoidance |

These papers establish foundations that we will revisit in the database, distributed systems and transaction-processing phases.

## **20.6. Technical references**

| Resource                                                                                                                                                        | Relevant material                                    |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------- |
| [Microsoft — Interlocked](https://learn.microsoft.com/en-us/dotnet/api/system.threading.interlocked?utm_source=chatgpt.com)                                     | Atomic memory operations                             |
| [Microsoft — C# lock statement](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/lock?utm_source=chatgpt.com)                      | Process-local synchronization                        |
| [Microsoft — Checked and unchecked](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/checked-and-unchecked?utm_source=chatgpt.com) | Arithmetic overflow behavior                         |
| [Microsoft — EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency?utm_source=chatgpt.com)                                          | Optimistic concurrency                               |
| [Microsoft — EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions?utm_source=chatgpt.com)                                        | Transaction management                               |
| [PostgreSQL — Transaction isolation](https://www.postgresql.org/docs/current/transaction-iso.html?utm_source=chatgpt.com)                                       | Isolation levels and concurrency anomalies           |
| [Redis — Transactions](https://redis.io/docs/latest/develop/interact/transactions/?utm_source=chatgpt.com)                                                      | Atomic command execution and transaction limitations |
| [RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110.html?utm_source=chatgpt.com)                                                                 | HTTP method idempotency and conditional requests     |
| [TLA+](https://lamport.azurewebsites.net/tla/tla.html?utm_source=chatgpt.com)                                                                                   | Formal specifications and model checking             |
| [Dafny](https://dafny.org/?utm_source=chatgpt.com)                                                                                                              | Deductive program verification                       |
| [Alloy](https://alloytools.org/?utm_source=chatgpt.com)                                                                                                         | Relational specifications and model analysis         |
| [FsCheck](https://fscheck.github.io/FsCheck/?utm_source=chatgpt.com)                                                                                            | Property-based testing for .NET                      |
| [Jepsen — Consistency Models](https://jepsen.io/consistency?utm_source=chatgpt.com)                                                                             | Distributed consistency guarantees                   |
| [xUnit](https://xunit.net/?utm_source=chatgpt.com)                                                                                                              | Automated .NET testing                               |

The references are provided for further study; their latest revisions and linked source-code implementations were not independently audited during this lesson.

## **20.7. Learning progression**

Phase 01 — System Design and Engineering Fundamentals

# **7 / 10 lessons**

**70%**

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

Progress indicates curriculum delivery, not independently assessed mastery.

## **20.8. Next lesson**

### **Lesson 008 — Abstraction, Encapsulation, Coupling and Cohesion**

Lesson 007 established how to specify and preserve system correctness.

Lesson 008 will establish how to organize software components so that their correctness can be reasoned about independently, their implementations can evolve safely, and changes do not propagate unnecessarily across the architecture.

The lesson will introduce information hiding, abstraction boundaries, dependency management, behavioral contracts, modularity, coupling classifications, cohesion classifications, architectural fitness metrics, SOLID principles and component decomposition.

**Prompt for the next lesson:**

Start Lesson 008 — Abstraction, Encapsulation, Coupling and Cohesion.\
\
Follow our System Design Engineering Master Roadmap and established 20-section learning standard.\
\
Teach me in full technical detail, including abstraction, abstraction levels, information hiding, encapsulation, representation independence, interfaces, implementation boundaries, modularity, separation of concerns, dependency management, dependency inversion, dependency injection, compile-time and runtime dependencies, coupling classifications, content coupling, common coupling, external coupling, control coupling, stamp coupling, data coupling, message coupling, temporal coupling, spatial coupling, semantic coupling, cohesion classifications, coincidental cohesion, logical cohesion, temporal cohesion, procedural cohesion, communicational cohesion, sequential cohesion, functional cohesion, SOLID principles, Liskov substitution, interface segregation, Law of Demeter, dependency graphs, cyclic dependencies, afferent and efferent coupling, instability metrics, abstractness metrics, distance from the main sequence, LCOM, connascence, change propagation, architectural erosion, modular monoliths, microservice boundaries, internal architecture diagrams, mathematical models, C#/.NET implementations, enterprise banking scenarios and practical laboratories.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 008&#x20;
