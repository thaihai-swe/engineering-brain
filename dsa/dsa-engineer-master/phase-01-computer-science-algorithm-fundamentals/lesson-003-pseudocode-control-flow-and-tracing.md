# **Lesson 003 — Pseudocode, Control Flow & Tracing**

Phase 01 — Computer Science & Algorithm Fundamentals

## **01 — Learning objectives and prerequisites**

An algorithm is not merely a sequence of instructions written in a programming language. It is a sequence of computational **state transitions** governed by control-flow rules.

Understanding how these transitions occur is essential for designing correct algorithms, analyzing complexity, debugging implementations and understanding execution at the runtime level.

### **1.1 Learning objectives**

This lesson covers:

- Pseudocode conventions and algorithm representation.
- Variables, expressions and assignment semantics.
- Sequential execution.
- Conditional branching.
- Boolean expressions and short-circuit evaluation.
- `for`, `while` and nested loops.
- Loop boundaries and off-by-one errors.
- `break`, `continue` and early returns.
- Control-flow graphs and basic blocks.
- Execution traces and state-transition systems.
- Loop invariants and termination proofs.
- Algorithm instrumentation and operation counting.
- Deterministic trace-event generation.
- Standalone C# and Python implementations.
- Practical banking transaction-processing scenarios.

### **1.2 Prerequisite knowledge**

From Lessons 001–002:

- Computational problems and specifications.
- Preconditions and postconditions.
- Abstract data types.
- RAM and word-RAM computational models.
- Elementary time and space complexity.
- Mathematical correctness.

### **1.3 Why control flow matters in engineering**

| Engineering system    | Control-flow application                            |
| --------------------- | --------------------------------------------------- |
| SQL Server            | Expression evaluation and execution operators       |
| PostgreSQL            | Executor loops and tuple filtering                  |
| C#/.NET               | Intermediate language, branches and JIT compilation |
| Python                | Bytecode instructions and interpreter dispatch      |
| Payment processing    | Business-rule evaluation                            |
| Distributed systems   | Retry and failure-handling state machines           |
| Workflow engines      | Conditional transitions and dependency execution    |
| Operating systems     | Scheduling and interrupt-handling paths             |
| Performance profiling | Hot loops, execution paths and branch behavior      |

A strong understanding of control flow connects high-level algorithm design with low-level execution behavior.

## **02 — Fundamental concepts and terminology**

### **2.1 What is pseudocode?**

Pseudocode is a structured, language-independent representation of an algorithm.

Its purpose is to express the computational logic clearly without introducing unnecessary programming-language syntax.

Example:

```plaintext
ALGORITHM CalculateSum(A)

    total ← 0

    FOR EACH value IN A DO
        total ← total + value
    END FOR

    RETURN total
```

The same pseudocode can be implemented in C#, Python, Java, C++ or another suitable language.

Pseudocode is generally not executable directly. It must be sufficiently precise to communicate input constraints, control flow, state changes and termination conditions.

### **2.2 Common pseudocode conventions**

| Notation       | Meaning                                    |
| -------------- | ------------------------------------------ |
| `x ← 10`       | Assign 10 to variable x                    |
| `x = 10`       | Test mathematical equality in a condition  |
| `A[i]`         | Access array element at index i            |
| `IF ... THEN`  | Conditional execution                      |
| `ELSE`         | Alternative execution path                 |
| `FOR`          | Controlled iteration                       |
| `WHILE`        | Condition-controlled iteration             |
| `RETURN value` | Terminate the function and return a result |
| `BREAK`        | Terminate the current loop                 |
| `CONTINUE`     | Advance to the next loop iteration         |

Pseudocode conventions are not universal. An algorithm description should make its indexing and boundary conventions explicit.

Throughout this curriculum, indexed sequences will normally use zero-based indexing.

### **2.3 Variables and program state**

A variable is a named location or binding associated with a value.

Consider:

```plaintext
x ← 10
y ← 20
z ← x + y
x ← z - 5
```

Each instruction transforms the current computational state.

| Step | Executed instruction | x  | y  | z  |
| ---- | -------------------- | -- | -- | -- |
| 0    | Initial state        | —  | —  | —  |
| 1    | `x ← 10`             | 10 | —  | —  |
| 2    | `y ← 20`             | 10 | 20 | —  |
| 3    | `z ← x + y`          | 10 | 20 | 30 |
| 4    | `x ← z - 5`          | 25 | 20 | 30 |

The complete set of values relevant to an execution is its computational state.

### **2.4 Assignment versus mathematical equality**

Consider the statement:

```plaintext
x ← x + 1
```

This means:

1. Read the current value of `x`.
2. Add one.
3. Replace the stored value or binding with the result.

It does not mean the mathematical equation:

\\[ x=x+1 \\]

That equation has no solution over ordinary integers.

We can express assignment as a state transition:

\\[ x\_{\text{next}}=x\_{\text{current}}+1 \\]

### **2.5 Three foundational control-flow structures**

Most structured algorithmic behavior can be expressed using:

- Sequence.
- Selection.
- Iteration.

**Sequence**

Execute in order.

**Selection**

Choose one path.

**Iteration**

Repeat while needed.

### **2.6 Sequential execution**

Sequential execution processes instructions in a defined order.

```plaintext
balance ← 1000
deposit ← 300

balance ← balance + deposit
balance ← balance - 100
```

Final result:

\\[ balance=1000+300-100=1200 \\]

Changing instruction order can change the result when operations depend on earlier state.

For example:

```plaintext
x ← 10
x ← x * 2
x ← x + 5
```

Result:

\\[ 10\times2+5=25 \\]

Reversing the last two instructions gives:

\\[ (10+5)\times2=30 \\]

The instructions are not interchangeable.

### **2.7 Conditional branching**

A conditional selects an execution path based on a Boolean expression.

```plaintext
IF amount > 0 THEN
    classification ← "CREDIT"
ELSE IF amount < 0 THEN
    classification ← "DEBIT"
ELSE
    classification ← "ZERO"
END IF
```

Each branch corresponds to a distinct subset of the input domain.

| Condition          | Classification |
| ------------------ | -------------- |
| Amount is positive | Credit         |
| Amount is negative | Debit          |
| Amount is zero     | Zero movement  |

These conditions are mutually exclusive and collectively exhaustive for ordinary integers.

### **2.8 Boolean expressions**

Boolean expressions evaluate to one of two values:

\\[ True,\quad False \\]

The principal logical operators are:

| Logic | C#       | Python |
| ----- | -------- | ------ |
| AND   | `&&`     | `and`  |
| OR    | `\\|\\|` | `or`   |
| NOT   | `!`      | `not`  |

Truth table:

| A     | B     | A AND B | A OR B | NOT A |
| ----- | ----- | ------- | ------ | ----- |
| False | False | False   | False  | True  |
| False | True  | False   | True   | True  |
| True  | False | False   | True   | False |
| True  | True  | True    | True   | False |

### **2.9 Short-circuit evaluation**

Short-circuit evaluation avoids evaluating an operand when the preceding operands already determine the result.

For an AND expression:

```csharp
accountExists && account.IsActive
```

If `accountExists` is false, the second expression is not evaluated.

Similarly, for OR:

```python
is_cached or load_from_storage()
```

If `is_cached` is true, the second expression is not evaluated.

The order of Boolean expressions can affect:

- Runtime cost.
- Exception behavior.
- Side effects.
- Resource consumption.
- Which business-rule failure is reported.

This will be central to today's transaction filtering laboratory.

### **2.10 Loops and iteration**

Loops repeat an operation over a range, collection or changing condition.

A counted loop:

```plaintext
FOR i ← 0 TO n - 1 DO
    Process A[i]
END FOR
```

A condition-controlled loop:

```plaintext
WHILE balance > 0 DO
    balance ← balance - 1
END WHILE
```

A collection traversal:

```plaintext
FOR EACH transaction IN transactions DO
    Process transaction
END FOR
```

### **2.11 Loop-control statements**

| Statement         | Behavior                                                               |
| ----------------- | ---------------------------------------------------------------------- |
| `break`           | Exit the innermost enclosing loop                                      |
| `continue`        | Skip remaining operations in the current iteration                     |
| `return`          | Exit the current function                                              |
| Normal completion | Continue after the loop once its condition fails or input is exhausted |

This distinction becomes particularly important when writing nested loops or implementing early-exit search algorithms.

## **03 — Mathematical foundations**

### **3.1 Program state as a mathematical mapping**

Let \\(V\\) be the set of program variables.

A program state can be represented as a mapping:

\\[ \sigma:V\rightarrow Values \\]

For example:

\\[ \sigma=\\{x\mapsto10,\ y\mapsto20,\ total\mapsto0\\} \\]

Executing an assignment transforms the state.

For the operation:

```plaintext
total ← x + y
```

The resulting state is:

\\[ \sigma'=\\{x\mapsto10,\ y\mapsto20,\ total\mapsto30\\} \\]

We write the transition as:

\\[ \sigma\xrightarrow{instruction}\sigma' \\]

An algorithm execution can therefore be described as a sequence:

\\[ \sigma_0\rightarrow\sigma_1\rightarrow \sigma_2\rightarrow\cdots\rightarrow\sigma_k \\]

The final state should satisfy the algorithm's postcondition.

### **3.2 Sequential composition**

Suppose two instructions correspond to state transformations \\(f\\) and \\(g\\).

Execute \\(f\\), followed by \\(g\\):

\\[ \sigma'=g(f(\sigma)) \\]

Or:

\\[ \sigma'=(g\circ f)(\sigma) \\]

Function composition is associative, but generally not commutative.

\\[ g\circ f\ne f\circ g \\]

This explains why instruction order matters.

### **3.3 Conditional state transformations**

A conditional can be modeled as a piecewise function:

\\[ C(\sigma)= \begin{cases} f(\sigma),&P(\sigma)=True\\\ g(\sigma),&P(\sigma)=False \end{cases} \\]

Where \\(P\\) is a predicate evaluated against the current state.

For example:

```plaintext
IF x > 0 THEN
    y ← x
ELSE
    y ← -x
END IF
```

The resulting value of \\(y\\) is:

\\[ y= \begin{cases} x,&x>0\\\ -x,&x\leq0 \end{cases} \\]

Over mathematical integers:

\\[ y=|x| \\]

A fixed-width implementation must additionally consider whether the absolute value is representable.

### **3.4 Iteration as repeated transformation**

Consider a loop that repeatedly increments a value:

```plaintext
x ← 0

FOR i ← 1 TO n DO
    x ← x + 1
END FOR
```

Let \\(f(x)=x+1\\).

After one iteration:

\\[ x_1=f(x_0)=1 \\]

After two:

\\[ x_2=f(f(x_0))=2 \\]

After \\(n\\) iterations:

\\[ x_n=f^n(x_0)=n \\]

A more general recurrence is:

\\[ \sigma\_{k+1}=F(\sigma_k) \\]

The function \\(F\\) determines how one loop iteration transforms its current state.

### **3.5 Nested-loop mathematics**

Consider:

```plaintext
FOR i ← 0 TO n - 1:

    FOR j ← 0 TO m - 1:

        Process(i, j)
```

The inner operation executes \\(m\\) times for each of the \\(n\\) outer iterations.

Therefore:

\\[ W(n,m)=\sum\_{i=0}^{n-1}m=nm \\]

Under constant-cost processing:

\\[ T(n,m)=\Theta(nm) \\]

If both loops have length \\(n\\):

\\[ T(n)=\Theta(n^2) \\]

However, nested loops do not automatically imply quadratic time.

For example:

```plaintext
FOR i ← 0 TO n - 1:

    FOR j ← 0 TO 9:

        Process(i, j)
```

The inner loop executes exactly ten times.

\\[ W(n)=10n \\]

Therefore:

\\[ T(n)=\Theta(n) \\]

### **3.6 Dependent loop boundaries**

Consider:

```plaintext
FOR i ← 0 TO n - 1:

    FOR j ← 0 TO i - 1:

        Process(i, j)
```

The number of inner-loop iterations depends on the outer-loop index.

\\[ W(n)=\sum\_{i=0}^{n-1}i \\]

\\[ W(n)=\frac{n(n-1)}{2} \\]

This is triangular growth.

### **3.7 Halving-loop mathematics**

Consider:

```plaintext
WHILE n > 1:
    n ← floor(n / 2)
END WHILE
```

For an initial positive integer \\(n_0\\):

\\[ n_k=\left\lfloor\frac{n_0}{2^k}\right\rfloor \\]

The loop terminates when \\(n_k\leq1\\).

The number of iterations is:

\\[ k=\lfloor\log_2 n_0\rfloor \\]

Therefore:

\\[ T(n_0)=\Theta(\log n_0) \\]

under constant-cost division or shift assumptions.

### **3.8 Mathematical contract for the transaction laboratory**

We will process synthetic transaction records containing:

\\[ t_i=(a_i,p_i,v_i) \\]

Where:

- \\(a_i\\): account identifier.
- \\(p_i\\): approval status, a Boolean value.
- \\(v_i\\): signed amount in cents.

For a target account \\(a\\), define an eligibility predicate:

\\[ E(t_i,a)= (a_i=a)\land(p_i=True)\land(v_i>0) \\]

The algorithm returns the count of eligible credits:

\\[ C(T,a)=\sum\_{i=0}^{n-1}[E(t_i,a)] \\]

And their total:

\\[ S(T,a)=\sum\_{i=0}^{n-1}[E(t_i,a)]v_i \\]

The example uses a simplified business rule: include approved, strictly positive transactions belonging to the target account.

Negative movements, zero amounts and unapproved transactions are deliberately excluded.

This is a credit-summary algorithm, **not a net account balance calculation**.

## **04 — Internal architecture and memory layout**

### **4.1 Execution state**

A simplified execution state consists of:

- Current instruction or program counter.
- Local variables.
- Input references.
- Active function calls.
- Intermediate expression results.

This is a conceptual execution model. Actual CPU registers, stack layout and machine instructions depend on the language implementation and compilation strategy.

### **4.2 Control-flow graph (CFG)**

A control-flow graph models the possible execution paths of a program.

Formally:

\\[ G=(V,E) \\]

Where:

- \\(V\\) is the set of program blocks.
- \\(E\\) is the set of directed control-transfer edges.

A basic block is a maximal straight-line sequence of instructions with a single entry point and no internal branching, under the usual intraprocedural CFG definition.

### **4.3 Constructing a CFG**

Consider:

```plaintext
total ← 0

IF x > 0 THEN
    total ← total + x
ELSE
    total ← total - x
END IF

RETURN total
```

A CFG captures both possible branches even though an individual execution follows only one of them.

An execution trace is a particular path through that graph, together with the corresponding state changes.

### **4.4 Loop control-flow graph**

A standard condition-controlled loop contains:

- Initialization block.
- Loop header.
- Conditional branch.
- Loop body.
- Back edge.
- Exit block.

The back edge enables repeated execution.

A compiler can use control-flow information to analyze reachability, loops, variable definitions and possible optimization transformations.

### **4.5 Cyclomatic complexity**

For a single connected control-flow graph, with the usual entry/exit normalization, a common measure of structural complexity is:

\\[ M=E-N+2 \\]

Where:

- \\(E\\): number of edges.
- \\(N\\): number of nodes.

For structured code with binary decision nodes, this often corresponds to:

\\[ M=numberOfDecisions+1 \\]

Consider the transaction filtering logic:

```plaintext
IF account matches:

    IF approved:

        IF amount > 0:

            Include transaction
```

There are three binary decisions.

\\[ M=3+1=4 \\]

This applies to the filtering fragment alone, not the complete processing function, whose loop and additional conditions introduce further decisions.

Cyclomatic complexity describes control-flow structure. It is not the same as time complexity and does not establish correctness.

### **4.6 Trace-event representation**

Each trace event will capture:

```plaintext
TraceEvent
├── Record index
├── Decision reason
├── Current accepted count
└── Current accepted total
```

Possible decisions:

| Reason          | Meaning                                                  |
| --------------- | -------------------------------------------------------- |
| `wrong_account` | Account identifier did not match                         |
| `not_approved`  | Account matched, but approval failed                     |
| `nonpositive`   | Account and approval matched, but amount was nonpositive |
| `accepted`      | All eligibility conditions passed                        |

An explicit reason code is more useful than logging only `True` or `False`.

It identifies which control-flow branch was taken.

### **4.7 Trace storage and ownership**

```plaintext
Input records ──────────────► Algorithm
                                │
                                ├─► Counters and final result
                                │
                                └─► Optional trace collection
                                      ├── Event 0
                                      ├── Event 1
                                      └── Event n-1
```

When tracing is disabled, only the current record, counters and accumulators need to be maintained.

When tracing is enabled, every recorded state snapshot must be stored or emitted.

A materialized full trace therefore introduces additional memory proportional to the number of events.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Transaction-filtering specification**

We will implement a deterministic traversal that summarizes approved positive credits for one target account.

Input rules:

| Field              | Domain                                                        |
| ------------------ | ------------------------------------------------------------- |
| Account identifier | Positive signed 64-bit integer                                |
| Approval status    | Boolean                                                       |
| Amount             | Signed 64-bit integer cents                                   |
| Input              | Finite, stable sequence of valid records                      |
| Target account     | Positive signed 64-bit integer                                |
| Output             | Exact aggregate, operation counters and optional trace events |

Duplicate occurrences are processed independently.

Records are not modified.

### **5.2 Baseline pseudocode**

```plaintext
ALGORITHM ProcessTransactions(T, target, tracing)

    Validate target

    count ← 0
    total ← 0
    visited ← 0

    accountChecks ← 0
    approvalChecks ← 0
    amountChecks ← 0

    events ← empty sequence

    FOR EACH transaction IN T DO

        Validate transaction reference

        index ← visited
        visited ← visited + 1

        accountChecks ← accountChecks + 1

        IF transaction.accountId ≠ target THEN

            reason ← WRONG_ACCOUNT

        ELSE

            approvalChecks ← approvalChecks + 1

            IF transaction.approved = False THEN

                reason ← NOT_APPROVED

            ELSE

                amountChecks ← amountChecks + 1

                IF transaction.amount ≤ 0 THEN

                    reason ← NONPOSITIVE

                ELSE

                    count ← count + 1
                    total ← total + transaction.amount

                    reason ← ACCEPTED

                END IF

            END IF

        END IF

        IF tracing THEN

            Append event(index, reason, count, total)

        END IF

    END FOR

    RETURN summary, counters, events
```

### **5.3 Filtering execution flow**

After optionally recording a trace event, execution proceeds to the next transaction.

### **5.4 Short-circuit behavior**

The three business conditions are logically equivalent to:

```csharp
transaction.AccountId == target
    && transaction.Approved
    && transaction.Amount > 0
```

However, the nested pseudocode makes the number of predicate evaluations explicit.

For a wrong-account record:

```plaintext
Account check:  Executed
Approval check: Not executed
Amount check:   Not executed
```

For a matching but unapproved record:

```plaintext
Account check:  Executed
Approval check: Executed
Amount check:   Not executed
```

This is important when conditions have different computational costs.

### **5.5 Interactive execution trace**

**Target account**

101202

| Index | Account | Approved | Amount | Decision |
| ----- | ------- | -------- | ------ | -------- |
| 0     | 101     | Yes      | 1000   | Next     |
| 1     | 202     | Yes      | 900    | Pending  |
| 2     | 101     | No       | 300    | Pending  |
| 3     | 101     | Yes      | -200   | Pending  |
| 4     | 101     | Yes      | 0      | Pending  |
| 5     | 101     | Yes      | 50     | Pending  |

Accepted count

# **0**

Total accepted cents

# **0**

Account checks

0

Approval checks

0

Amount checks

0

Initialize counters and accumulators to zero.

ResetPreviousNext record&#x20;

### **5.6 Alternative control flow using&#x20;**`continue`

Guard clauses can flatten the nested conditions:

```plaintext
FOR EACH transaction IN transactions:

    IF transaction.accountId ≠ target:
        CONTINUE

    IF NOT transaction.approved:
        CONTINUE

    IF transaction.amount ≤ 0:
        CONTINUE

    count ← count + 1
    total ← total + transaction.amount
```

The two approaches calculate the same summary for valid inputs.

However, the guard-clause version must record rejection events before each `CONTINUE` if complete tracing is required.

Otherwise, rejected records would be missing from the execution trace.

### **5.7 Early termination versus skipping**

Consider a search operation:

```plaintext
FOR EACH transaction:

    IF transaction satisfies condition:

        RETURN transaction
```

This operation terminates immediately after finding a matching record.

Our transaction summary cannot do that because later records may contribute additional eligible amounts.

The control-flow structure must follow the problem's required output, not simply the most concise programming style.

## **06 — Step-by-step worked examples**

### **6.1 Typical transaction trace**

Target account: `101`.

| Index | Account | Approved | Amount |
| ----- | ------- | -------- | ------ |
| 0     | 101     | True     | +1000  |
| 1     | 202     | True     | +900   |
| 2     | 101     | False    | +300   |
| 3     | 101     | True     | -200   |
| 4     | 101     | True     | 0      |
| 5     | 101     | True     | +50    |

The execution trace is:

| Index   | Branch taken  | Accepted count | Total cents |
| ------- | ------------- | -------------- | ----------- |
| Initial | —             | 0              | 0           |
| 0       | Accepted      | 1              | 1000        |
| 1       | Wrong account | 1              | 1000        |
| 2       | Not approved  | 1              | 1000        |
| 3       | Nonpositive   | 1              | 1000        |
| 4       | Nonpositive   | 1              | 1000        |
| 5       | Accepted      | 2              | 1050        |

Final result:

```plaintext
Visited records: 6
Accepted records: 2
Total accepted amount: 1050 cents
```

### **6.2 Counting predicate evaluations**

| Record    | Account check | Approval check | Amount check |
| --------- | ------------- | -------------- | ------------ |
| 0         | Yes           | Yes            | Yes          |
| 1         | Yes           | No             | No           |
| 2         | Yes           | Yes            | No           |
| 3         | Yes           | Yes            | Yes          |
| 4         | Yes           | Yes            | Yes          |
| 5         | Yes           | Yes            | Yes          |
| **Total** | **6**         | **5**          | **4**        |

Total business-predicate evaluations:

\\[ W=6+5+4=15 \\]

Evaluating all three predicates on every record would require:

\\[ 6\times3=18 \\]

The short-circuit structure avoids three predicate evaluations for this fixture.

This is a reduction in counted logical operations, not necessarily a proportional runtime improvement.

### **6.3 Empty input**

```plaintext
Transactions = []
Target = 101
```

No loop iterations execute.

```plaintext
Count = 0
Total = 0
Visited = 0
Account checks = 0
Approval checks = 0
Amount checks = 0
Events = []
```

### **6.4 All records rejected by the first condition**

```plaintext
Account target = 101

(202, approved, 100)
(303, approved, 200)
(404, unapproved, -300)
```

Only account comparisons execute.

\\[ A=3,\quad P=0,\quad M=0 \\]

No approval or amount predicates are evaluated.

### **6.5 All records accepted**

```plaintext
(101, True, 100)
(101, True, 200)
(101, True, 300)
```

Every condition executes.

\\[ A=P=M=3 \\]

\\[ count=3 \\]

\\[ total=600 \\]

### **6.6 Off-by-one errors**

Suppose:

```plaintext
A = [10, 20, 30]
n = 3
```

Valid indices are:

\\[ 0,1,2 \\]

Consider:

```plaintext
FOR i ← 0 TO n:
    Process A[i]
```

If the upper limit is inclusive, this performs four iterations.

The final access is:

```plaintext
A[3]
```

which is out of bounds.

Compare the loop conditions:

| Loop boundary | Visited indices | Correct?                |
| ------------- | --------------- | ----------------------- |
| `i < n`       | 0, 1, 2         | Yes                     |
| `i <= n`      | 0, 1, 2, 3      | No                      |
| `i < n - 1`   | 0, 1            | No, skips final element |
| `i <= n - 1`  | 0, 1, 2         | Yes                     |

Half-open ranges are particularly useful:

\\[ [0,n) \\]

They include the starting boundary and exclude the ending boundary.

Python's `range(n)` uses this convention.

### **6.7 Nested-loop early-exit counterexample**

Consider:

```plaintext
FOR EACH account:

    FOR EACH transaction:

        IF match found:

            BREAK
```

The `BREAK` exits only the transaction loop.

The outer account loop continues.

If the requirement is to terminate the entire search after the first match, the algorithm must return from the function or explicitly propagate the termination condition.

### **6.8 Short-circuit safety**

Compare:

```csharp
account != null && account.IsActive
```

with:

```csharp
account.IsActive && account != null
```

The first expression checks the reference before dereferencing it.

The second may dereference a null reference before evaluating the safety condition.

Although logical conjunction is commutative for mathematical propositions, reordered programming expressions may not be behaviorally equivalent.

Evaluation order matters when expressions can throw exceptions, mutate state or perform I/O.

## **07 — Correctness proofs and invariants**

### **7.1 Primary loop invariant**

Let:

\\[ T_k=\langle t_0,t_1,\ldots,t\_{k-1}\rangle \\]

represent the processed prefix after \\(k\\) records.

The invariant is:

\\[ count_k=\sum\_{i=0}^{k-1}[E(t_i,a)] \\]

\\[ total_k=\sum\_{i=0}^{k-1}[E(t_i,a)]v_i \\]

That is, the state correctly summarizes all eligible transactions within the processed prefix.

### **7.2 Instrumentation invariants**

Define:

\\[ A_k=k \\]

\\[ P_k=\sum\_{i=0}^{k-1}[a_i=a] \\]

\\[ M_k=\sum\_{i=0}^{k-1}[a_i=a\land p_i] \\]

Where:

- \\(A_k\\): account checks.
- \\(P_k\\): approval checks.
- \\(M_k\\): amount checks.

The counters satisfy:

\\[ 0\leq count_k\leq M_k\leq P_k\leq A_k=k \\]

This is an additional structural invariant introduced by the short-circuit evaluation order.

Every accepted record must have passed through all preceding filtering conditions.

### **7.3 Initialization proof**

Before processing any records:

\\[ k=0 \\]

All counters and accumulators are zero.

The empty prefix contains no eligible transactions.

Therefore:

\\[ count_0=0,\quad total_0=0 \\]

\\[ A_0=P_0=M_0=0 \\]

All invariants hold initially.

### **7.4 Maintenance proof**

Assume the invariants hold after processing \\(k\\) records.

Consider transaction \\(t_k\\).

There are four mutually exclusive control-flow cases.

| Case | Condition                              | Summary update           | Counter update            |
| ---- | -------------------------------------- | ------------------------ | ------------------------- |
| A    | Account does not match                 | None                     | Account                   |
| B    | Account matches, not approved          | None                     | Account, approval         |
| C    | Account matches, approved, nonpositive | None                     | Account, approval, amount |
| D    | All conditions satisfied               | Count +1, total + amount | All three                 |

For cases A–C:

\\[ E(t_k,a)=False \\]

The input contributes zero to the required sum and count, so preserving the accumulators maintains the invariant.

For case D:

\\[ E(t_k,a)=True \\]

The updates:

\\[ count\_{k+1}=count_k+1 \\]

\\[ total\_{k+1}=total_k+v_k \\]

extend the correct processed-prefix summary.

The counter increments correspond exactly to which predicates are reached.

Thus, all invariants remain true.

### **7.5 Trace correctness**

When tracing is enabled, exactly one event is appended after every completed record-processing iteration.

Let the trace sequence be:

\\[ L_k=\langle e_0,e_1,\ldots,e\_{k-1}\rangle \\]

Its invariant is:

\\[ |L_k|=k \\]

Each event satisfies:

\\[ e_i.index=i \\]

and its recorded count and total equal the aggregation of the first \\(i+1\\) records.

Because the trace is appended after the corresponding state updates, it records post-iteration state rather than the preceding state.

### **7.6 Termination**

Assume the input is finite with \\(n\\) records and every iterator operation terminates.

Define:

\\[ V(k)=n-k \\]

Each completed iteration consumes one record:

\\[ V(k+1)=V(k)-1 \\]

The variant is a nonnegative integer that strictly decreases until zero.

Therefore, the loop terminates after \\(n\\) completed iterations.

### **7.7 Total correctness**

At termination:

\\[ k=n \\]

Substituting into the invariants gives:

- Correct final accepted count.
- Correct final accepted total.
- Correct predicate-operation counts.
- A complete trace if enabled.

The algorithm is therefore totally correct under its specified domain, stable-input assumptions and exact arithmetic.

## **08 — Time and space complexity**

### **8.1 Analytical operation counting**

Let:

- \\(n\\): total number of transaction occurrences.
- \\(a\\): number belonging to the target account.
- \\(p\\): number both matching and approved.
- \\(m\\): number satisfying all three conditions.

These quantities satisfy:

\\[ 0\leq m\leq p\leq a\leq n \\]

The number of business-rule predicate evaluations is:

\\[ W(n,a,p)=n+a+p \\]

Since:

\\[ 0\leq a,p\leq n \\]

We obtain:

\\[ n\leq W(n,a,p)\leq3n \\]

The total business-predicate work is therefore:

\\[ \Theta(n) \\]

under constant-cost evaluation assumptions.

### **8.2 Counting operations more precisely**

| Operation                | Number of executions  |
| ------------------------ | --------------------- |
| Visit record             | \\(n\\)               |
| Account comparison       | \\(n\\)               |
| Approval test            | \\(a\\)               |
| Positive-amount test     | \\(p\\)               |
| Increment accepted count | \\(m\\)               |
| Add accepted amount      | \\(m\\)               |
| Trace-enabled condition  | \\(n\\)               |
| Append trace event       | \\(n\\), when enabled |
| Append trace event       | 0, when disabled      |

This table describes selected logical operations, not machine instructions or CPU cycles.

### **8.3 Best, average and worst cases**

| Workload                                 | Business-predicate checks | Overall unit-cost time |
| ---------------------------------------- | ------------------------- | ---------------------- |
| All accounts differ                      | \\(n\\)                   | \\(\Theta(n)\\)        |
| Mixture of matching and approved records | \\(n+a+p\\)               | \\(\Theta(n)\\)        |
| All records match and are approved       | \\(3n\\)                  | \\(\Theta(n)\\)        |

The different control-flow paths affect the constant factors, but all cases traverse the complete input.

### **8.4 Expected predicate cost**

Let:

\\[ p_A=P(accountMatches) \\]

and:

\\[ p_P=P(approved\mid accountMatches) \\]

The expected number of approval tests is:

\\[ E[A]=np_A \\]

The expected number of amount tests is:

\\[ E[P]=np_Ap_P \\]

Thus:

\\[ E[W]=n(1+p_A+p_Ap_P) \\]

For example, suppose:

\\[ p_A=0.25,\qquad p_P=0.8 \\]

Then:

\\[ E[W]=n(1+0.25+0.25\times0.8) \\]

\\[ E[W]=1.45n \\]

Instead of evaluating three predicates for every record, the expected number under these assumptions is 1.45 per record.

### **8.5 Interactive short-circuit cost model**

### **Short-circuit predicate cost simulator**

Number of input records

Account match probability

**25%**

Approval probability among matching records

**80%**

Account checks

**1,000,000**

Approval checks

**250,000**

Amount checks

**200,000**

Evaluate every predicate

# **3,000,000**

Expected short-circuit checks

# **1,450,000**

Analytical expected operation counts, not measured execution time.

### **8.6 Ordering predicates by cost and selectivity**

Suppose two independent, side-effect-free predicates have:

- Evaluation costs \\(c_A\\) and \\(c_B\\).
- Match probabilities \\(p_A\\) and \\(p_B\\).

Evaluating \\(A\\) before \\(B\\) gives expected cost:

\\[ E[C\_{AB}]=c_A+p_Ac_B \\]

Evaluating \\(B\\) before \\(A\\):

\\[ E[C\_{BA}]=c_B+p_Bc_A \\]

Choose \\(A\\) first when:

\\[ c_A+p_Ac_B\leq c_B+p_Bc_A \\]

Rearranging:

\\[ c_A(1-p_B)\leq c_B(1-p_A) \\]

For predicates with nonzero rejection probabilities, this can be written as:

\\[ \frac{c_A}{1-p_A} \leq \frac{c_B}{1-p_B} \\]

This gives a simplified rule: prefer predicates with a lower evaluation cost relative to their rejection probability.

The result assumes that reordering is semantically safe. It must not change exception behavior, side effects, dependencies or required rejection-reason precedence.

### **8.7 Auxiliary memory with and without tracing**

| Mode                    | Maintained state                       | Auxiliary space                          |
| ----------------------- | -------------------------------------- | ---------------------------------------- |
| Tracing disabled        | Counters, accumulators, current record | \\(O(1)\\) under unit-cost assumptions   |
| Full materialized trace | Counters plus \\(n\\) events           | \\(O(n)\\) event records                 |
| Bounded trace buffer    | Counters plus at most \\(b\\) events   | \\(O(b)\\) event records                 |
| Streaming trace sink    | Counters plus sink state               | Depends on buffering and output behavior |

Our implementation uses the first two modes.

Because the total uses arbitrary-precision arithmetic, its numeric representation can grow as more amounts are accumulated.

Likewise, retaining a cumulative arbitrary-precision total in every trace event can increase trace bit-space requirements beyond a simple constant-size-per-event model. The \\(O(n)\\) bound describes event count under the unit-cost representation assumption.

### **8.8 Comparing common loop structures**

| Loop structure                             | Iterations or dominant work |
| ------------------------------------------ | --------------------------- |
| One complete traversal                     | \\(\Theta(n)\\)             |
| Two consecutive traversals                 | \\(\Theta(n)\\)             |
| Two independent nested traversals          | \\(\Theta(nm)\\)            |
| Nested traversal with constant inner bound | \\(\Theta(n)\\)             |
| Triangular nested traversal                | \\(\Theta(n^2)\\)           |
| Repeated halving                           | \\(\Theta(\log n)\\)        |
| Full traversal with logarithmic inner loop | \\(\Theta(n\log n)\\)       |
| Early-exit linear search                   | \\(O(n)\\) worst case       |

nn(n−1)/2n²

07001.4K2.1K2.8K015304550

## **09 — Implementation from scratch in C#**

### **9.1 Transaction domain model**

```csharp
using System;
using System.Collections.Generic;
using System.Numerics;

public sealed record Transaction
{
    public long AccountId { get; }

    public bool Approved { get; }

    public long Amount { get; }

    public Transaction(
        long accountId,
        bool approved,
        long amount)
    {
        if (accountId <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(accountId));
        }

        AccountId = accountId;
        Approved = approved;
        Amount = amount;
    }
}
```

The account identifier is validated at construction time.

The signed 64-bit `long` type defines the individual amount domain.

### **9.2 Decision reason and trace model**

```csharp
public enum DecisionReason
{
    WrongAccount,
    NotApproved,
    Nonpositive,
    Accepted
}

public readonly record struct TraceEvent(
    long Index,
    DecisionReason Reason,
    long Count,
    BigInteger Total
);
```

An enumeration provides a typed representation of the possible branch outcomes.

The cumulative amount uses `BigInteger` to avoid overflow.

### **9.3 Processing result**

```csharp
public sealed record ProcessingResult(
    long Count,
    BigInteger Total,
    long Visited,
    long AccountChecks,
    long ApprovalChecks,
    long AmountChecks,
    IReadOnlyList<TraceEvent> Events
);
```

The result separates:

- Business summary.
- Diagnostic counters.
- Optional execution trace.

C# counters are bounded by the signed 64-bit range. The implementation detects overflow in the visited-record counter rather than silently wrapping.

### **9.4 Instrumented traversal algorithm**

```csharp
public static class TransactionProcessor
{
    public static ProcessingResult Process(
        IEnumerable<Transaction> transactions,
        long target,
        bool trace = false)
    {
        ArgumentNullException.ThrowIfNull(
            transactions);

        if (target <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(target));
        }

        long count = 0;
        BigInteger total = 0;

        long visited = 0;
        long accountChecks = 0;
        long approvalChecks = 0;
        long amountChecks = 0;

        var events = new List<TraceEvent>();

        foreach (Transaction tx in transactions)
        {
            ArgumentNullException.ThrowIfNull(tx);

            long index = visited;

            visited = checked(visited + 1);
            accountChecks++;

            DecisionReason reason;

            if (tx.AccountId != target)
            {
                reason = DecisionReason.WrongAccount;
            }
            else
            {
                approvalChecks++;

                if (!tx.Approved)
                {
                    reason = DecisionReason.NotApproved;
                }
                else
                {
                    amountChecks++;

                    if (tx.Amount <= 0)
                    {
                        reason = DecisionReason.Nonpositive;
                    }
                    else
                    {
                        count++;
                        total += tx.Amount;

                        reason = DecisionReason.Accepted;
                    }
                }
            }

            if (trace)
            {
                events.Add(
                    new TraceEvent(
                        index,
                        reason,
                        count,
                        total
                    )
                );
            }
        }

        return new ProcessingResult(
            count,
            total,
            visited,
            accountChecks,
            approvalChecks,
            amountChecks,
            events.AsReadOnly()
        );
    }
}
```

Because the invariant guarantees that all other counters are bounded by `Visited`, checking the increment of `Visited` also prevents these counters from overflowing earlier.

The trace list is allocated only once, and no events are added when tracing is disabled. Large materialized traces remain subject to collection capacity and available memory.

### **9.5 Standalone execution**

Append this console entry point to the preceding code.

```csharp
public static class Program
{
    public static void Main()
    {
        Transaction[] transactions =
        {
            new(101, true, 1000),
            new(202, true, 900),
            new(101, false, 300),
            new(101, true, -200),
            new(101, true, 0),
            new(101, true, 50)
        };

        ProcessingResult result =
            TransactionProcessor.Process(
                transactions,
                target: 101,
                trace: true
            );

        foreach (TraceEvent e in result.Events)
        {
            Console.WriteLine(
                $"{e.Index}: {e.Reason}, " +
                $"count={e.Count}, total={e.Total}");
        }

        Console.WriteLine(
            $"Visited: {result.Visited}");

        Console.WriteLine(
            $"Accepted: {result.Count}");

        Console.WriteLine(
            $"Total: {result.Total}");

        Console.WriteLine(
            $"Account checks: {result.AccountChecks}");

        Console.WriteLine(
            $"Approval checks: {result.ApprovalChecks}");

        Console.WriteLine(
            $"Amount checks: {result.AmountChecks}");

        // Software validation.
        if (result.Count != 2 ||
            result.Total != 1050 ||
            result.Visited != 6 ||
            result.AccountChecks != 6 ||
            result.ApprovalChecks != 5 ||
            result.AmountChecks != 4 ||
            result.Events.Count != 6)
        {
            throw new InvalidOperationException(
                "Unexpected processing result.");
        }

        var empty = TransactionProcessor.Process(
            Array.Empty<Transaction>(), 101);

        if (empty.Count != 0 ||
            empty.Total != 0)
        {
            throw new InvalidOperationException(
                "Unexpected empty-input result.");
        }

        Console.WriteLine(
            "Software checks passed.");
    }
}
```

### **9.6 Expected output**

```plaintext
0: Accepted, count=1, total=1000
1: WrongAccount, count=1, total=1000
2: NotApproved, count=1, total=1000
3: Nonpositive, count=1, total=1000
4: Nonpositive, count=1, total=1000
5: Accepted, count=2, total=1050

Visited: 6
Accepted: 2
Total: 1050
Account checks: 6
Approval checks: 5
Amount checks: 4
Software checks passed.
```

The C# program is provided as a standalone implementation targeting a modern .NET environment. The available executor does not have the .NET SDK, so compilation and execution were not verified.

## **10 — Implementation from scratch in Python**

### **10.1 Domain model and validation**

```python
from dataclasses import dataclass
from collections.abc import Iterable

MAX64 = (1 << 63) - 1
MIN64 = -(1 << 63)


def valid_id(value: int) -> None:

    if (
        type(value) is not int
        or not 1 <= value <= MAX64
    ):
        raise ValueError("invalid identifier")


@dataclass(frozen=True, slots=True)
class Transaction:

    account_id: int
    approved: bool
    amount: int

    def __post_init__(self):

        valid_id(self.account_id)

        if type(self.approved) is not bool:
            raise ValueError("invalid approval")

        if (
            type(self.amount) is not int
            or not MIN64 <= self.amount <= MAX64
        ):
            raise ValueError("invalid amount")
```

Python integers are arbitrary precision, but the input fields are explicitly restricted to match the C# domain.

### **10.2 Trace event and result representations**

```python
@dataclass(frozen=True, slots=True)
class TraceEvent:

    index: int
    reason: str
    count: int
    net: int


@dataclass(frozen=True, slots=True)
class Result:

    count: int
    net: int
    visited: int

    account_checks: int
    approval_checks: int
    amount_checks: int

    events: tuple[TraceEvent, ...]
```

The field `net` retains the cumulative accepted amount in this example. Because only positive approved credits are included, it is not the net movement of the entire account.

### **10.3 Instrumented traversal**

```python
def process(
    rows: Iterable[Transaction],
    target: int,
    trace: bool = False
) -> Result:

    valid_id(target)

    count = 0
    net = 0
    visited = 0

    account_checks = 0
    approval_checks = 0
    amount_checks = 0

    events = []

    for tx in rows:

        if not isinstance(tx, Transaction):
            raise TypeError("invalid record")

        index = visited

        visited += 1
        account_checks += 1

        if tx.account_id != target:

            reason = "wrong_account"

        else:

            approval_checks += 1

            if not tx.approved:

                reason = "not_approved"

            else:

                amount_checks += 1

                if tx.amount <= 0:

                    reason = "nonpositive"

                else:

                    count += 1
                    net += tx.amount

                    reason = "accepted"

        if trace:

            events.append(
                TraceEvent(
                    index,
                    reason,
                    count,
                    net
                )
            )

    return Result(
        count,
        net,
        visited,
        account_checks,
        approval_checks,
        amount_checks,
        tuple(events)
    )
```

### **10.4 Example execution**

```python
rows = [
    Transaction(101, True, 1000),
    Transaction(202, True, 900),
    Transaction(101, False, 300),
    Transaction(101, True, -200),
    Transaction(101, True, 0),
    Transaction(101, True, 50),
]

result = process(rows, 101, trace=True)

for event in result.events:
    print(event)

print(result.count)
print(result.net)
```

Actual result:

```plaintext
TraceEvent(index=0, reason='accepted',
           count=1, net=1000)

TraceEvent(index=1, reason='wrong_account',
           count=1, net=1000)

TraceEvent(index=2, reason='not_approved',
           count=1, net=1000)

TraceEvent(index=3, reason='nonpositive',
           count=1, net=1000)

TraceEvent(index=4, reason='nonpositive',
           count=1, net=1000)

TraceEvent(index=5, reason='accepted',
           count=2, net=1050)
```

### **10.5 Reference implementation without instrumentation**

For valid, already-constructed records:

```python
def reference_summary(rows, target):

    accepted = [
        tx.amount
        for tx in rows
        if (
            tx.account_id == target
            and tx.approved
            and tx.amount > 0
        )
    ]

    return len(accepted), sum(accepted)
```

This reference is intentionally simpler than the instrumented implementation.

It provides an independent expression of the required business behavior.

### **10.6 Deterministic software validation**

```python
result = process(rows, 101, trace=True)

assert (
    result.count,
    result.net,
    result.visited,
    result.account_checks,
    result.approval_checks,
    result.amount_checks
) == (2, 1050, 6, 6, 5, 4)

assert [e.reason for e in result.events] == [
    "accepted",
    "wrong_account",
    "not_approved",
    "nonpositive",
    "nonpositive",
    "accepted",
]

assert process([], 101) == Result(
    0, 0, 0, 0, 0, 0, ()
)

assert process(
    [Transaction(101, True, MAX64)] * 2,
    101
).net == 2 * MAX64

assert process(iter(rows), 101).net == 1050
```

These checks validate:

- Correct final state.
- Deterministic branch selection.
- Empty input behavior.
- Exact large-integer accumulation.
- Iterator-based input processing.

### **10.7 Randomized differential testing**

```python
import random

rng = random.Random(42)

for _ in range(400):

    rows = [
        Transaction(
            rng.randint(1, 4),
            bool(rng.randrange(2)),
            rng.randint(-100, 100)
        )
        for _ in range(rng.randrange(80))
    ]

    target = rng.randint(1, 5)

    expected = reference_summary(rows, target)

    actual = process(
        rows, target, trace=True
    )

    assert (
        actual.count,
        actual.net
    ) == expected
```

### **10.8 Validating counter invariants**

Within each randomized case, verify:

```python
assert actual.account_checks == len(rows)

assert actual.approval_checks == sum(
    tx.account_id == target
    for tx in rows
)

assert actual.amount_checks == sum(
    tx.account_id == target and tx.approved
    for tx in rows
)
```

These checks compare the recorded counters against independently calculated predicate-reachability counts.

### **10.9 Validating trace-prefix correctness**

Every emitted event can be checked against a reference summary of its corresponding input prefix:

```python
for i, event in enumerate(actual.events):

    expected = reference_summary(
        rows[:i + 1],
        target
    )

    assert event.index == i

    assert (
        event.count,
        event.net
    ) == expected
```

This validates intermediate algorithm states rather than checking only the final output.

### **10.10 Trace transparency**

Tracing should not change the calculated business result.

```python
without_trace = process(
    rows, target, trace=False
)

with_trace = process(
    rows, target, trace=True
)

assert (
    without_trace.count,
    without_trace.net
) == (
    with_trace.count,
    with_trace.net
)

assert not without_trace.events
```

This is an example of a behavioral property for instrumentation.

### **10.11 Actual execution results**

The standalone Python implementation was executed during this lesson.

| Software validation                        | Actual result |
| ------------------------------------------ | ------------- |
| Deterministic result and trace checks      | 5 passed      |
| Invalid-target cases                       | 3 passed      |
| Randomized differential cases              | 400 passed    |
| Predicate-counter invariants               | Passed        |
| Intermediate trace-prefix validation       | Passed        |
| Trace-on versus trace-off result agreement | Passed        |

Runtime: CPython 3.12.16.

## **11 — Standard library and source-code investigation**

### **11.1 Higher-level aggregate operators**

Both C# and Python provide standard-library constructs that express filtering and accumulation at a higher level.

| Operation             | C# LINQ       | Python                          |
| --------------------- | ------------- | ------------------------------- |
| Filtering             | `Where()`     | Generator or list comprehension |
| Transformation        | `Select()`    | Generator expression, `map()`   |
| Aggregation           | `Aggregate()` | `sum()`, `functools.reduce()`   |
| Existential predicate | `Any()`       | `any()`                         |
| Universal predicate   | `All()`       | `all()`                         |

These operations still depend on underlying control flow.

### **11.2 Standard-library C# alternative**

For validated records:

```csharp
using System.Linq;
using System.Numerics;

var result = transactions
    .Where(tx =>
        tx.AccountId == 101 &&
        tx.Approved &&
        tx.Amount > 0)
    .Aggregate(
        (Count: 0L, Total: BigInteger.Zero),
        (state, tx) =>
            (
                checked(state.Count + 1),
                state.Total + tx.Amount
            )
    );
```

This expresses the algorithm declaratively.

It does not provide our per-record decision reasons or explicit predicate counters automatically.

### **11.3 Python generator expression**

```python
accepted_amounts = (
    tx.amount
    for tx in rows
    if (
        tx.account_id == 101
        and tx.approved
        and tx.amount > 0
    )
)

total = sum(accepted_amounts)
```

The generator avoids materializing a separate list of all matching amounts.

However, computing count and total separately by traversing the same single-use generator would require additional care.

### **11.4 Python bytecode investigation**

Python source code is transformed into bytecode executed by the Python runtime.

Consider:

```python
def eligible(tx, target):

    return (
        tx.account_id == target
        and tx.approved
        and tx.amount > 0
    )
```

The standard `dis` module provides bytecode inspection:

```python
import dis

dis.dis(eligible)
```

I executed this command using CPython 3.12.16.

Selected instructions from the actual output:

```plaintext
LOAD_FAST                tx
LOAD_ATTR                account_id
LOAD_FAST                target
COMPARE_OP               ==
COPY
POP_JUMP_IF_FALSE        to 92
POP_TOP

LOAD_FAST                tx
LOAD_ATTR                approved
COPY
POP_JUMP_IF_FALSE        to 92
POP_TOP

LOAD_FAST                tx
LOAD_ATTR                amount
LOAD_CONST               0
COMPARE_OP               >

92 RETURN_VALUE
```

The offsets and argument details have been shortened here for readability.

The two `POP_JUMP_IF_FALSE` instructions illustrate short-circuit control flow: if an earlier predicate is false, execution jumps past the remaining expression evaluations.

These are interpreter bytecode instructions, not physical CPU instructions.

### **11.5 Conceptual .NET execution pipeline**

**C# source code**\
`if (amount > 0)`

**C# compiler / Roslyn**

**Common Intermediate Language (CIL)**

Loads, comparisons, conditional branches

**JIT compilation**

Local optimization and machine-code generation

**CPU execution**

This is a typical JIT-based .NET execution model.

Ahead-of-time compilation and other execution configurations may use different paths.

Because no .NET SDK was available, actual C# IL and native disassembly were not generated in this lesson.

### **11.6 Physical CPU branch behavior**

A conditional branch may influence processor execution efficiency.

Modern CPUs can use techniques such as:

- Branch prediction.
- Speculative execution.
- Instruction pipelining.
- Out-of-order execution.
- Conditional moves or predication.

Consider:

```plaintext
IF amount > 0:
    Process amount
```

A workload in which nearly every amount is positive may exhibit different branch-prediction behavior from a workload with unpredictable positive and negative amounts.

However, source-level branch counts do not directly reveal machine-level branch mispredictions.

Hardware performance counters and controlled profiling are necessary to measure that behavior.

### **11.7 Source-code investigation targets**

| Component           | Official source investigation target      |
| ------------------- | ----------------------------------------- |
| CPython interpreter | `Python/bytecodes.c`                      |
| Python disassembler | `Lib/dis.py`                              |
| Roslyn compiler     | `dotnet/roslyn` source repository         |
| .NET JIT compiler   | `src/coreclr/jit`                         |
| LINQ implementation | `System.Linq` sources in `dotnet/runtime` |

The actual CPython bytecode was inspected during this lesson. The pinned C and C++ runtime source implementations were not inspected line by line.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark objective**

We will examine the cost of algorithm instrumentation.

Specifically, compare:

1. Transaction filtering with counters but no trace events.
2. The same filtering and counters with full materialized trace events.

Both configurations produce the same business result.

The comparison therefore isolates the additional behavior associated with retaining a complete trace, subject to the limitations of the benchmark environment.

### **12.2 Deterministic workload generator**

```python
def generate_transactions(n):

    pattern = [
        Transaction(101, True, 1000),
        Transaction(202, True, 900),
        Transaction(101, False, 300),
        Transaction(101, True, -200),
        Transaction(101, True, 0),
        Transaction(101, True, 50),
    ]

    return [
        pattern[i % len(pattern)]
        for i in range(n)
    ]
```

The input repeats the six-record pattern.

The fixture contains repeated references to immutable transaction objects. It does not model a collection containing \\(n\\) separately allocated transaction objects.

### **12.3 Benchmark procedure**

```python
import statistics
import time


def benchmark(rows, trace):

    for _ in range(3):
        process(rows, 101, trace)

    samples = []

    for _ in range(7):

        start = time.perf_counter_ns()

        result = process(rows, 101, trace)

        elapsed = time.perf_counter_ns() - start

        samples.append(elapsed)

    return {
        "count": result.count,
        "total": result.net,
        "median_ns": statistics.median(samples),
        "samples_ns": samples
    }


for n in (1_000, 10_000, 100_000):

    rows = generate_transactions(n)

    print(n, benchmark(rows, False))
    print(n, benchmark(rows, True))
```

### **12.4 Actual benchmark environment**

| Parameter                  | Value                                                |
| -------------------------- | ---------------------------------------------------- |
| Runtime                    | CPython 3.12.16                                      |
| Operating system           | Linux                                                |
| Architecture               | x86-64                                               |
| Processor reported by host | AMD EPYC 9V74                                        |
| Input distribution         | Repeated six-record pattern                          |
| Warmup executions          | 3 per configuration                                  |
| Measured samples           | 7 per configuration                                  |
| Timing scope               | Processing, counters and optional trace construction |
| Input generation           | Outside measured interval                            |

### **12.5 Actual performance results**

| Input records | Trace disabled | Trace enabled | Observed median ratio |
| ------------- | -------------- | ------------- | --------------------- |
| 1,000         | 0.101 ms       | 0.520 ms      | 5.17×                 |
| 10,000        | 1.061 ms       | 5.638 ms      | 5.32×                 |
| 100,000       | 10.880 ms      | 66.350 ms     | 6.10×                 |

Without trace events

Full trace events

0 ms20 ms40 ms60 ms80 ms1,00010,000100,000

Both versions retain linear iteration growth, but the full-trace implementation has substantially greater measured overhead in this experiment.

### **12.6 Business-result validation**

| Records | Accepted count | Accepted total in cents |
| ------- | -------------- | ----------------------- |
| 1,000   | 333            | 175,300                 |
| 10,000  | 3,333          | 1,750,300               |
| 100,000 | 33,333         | 17,500,300              |

Both benchmark configurations returned these same results.

The measured overhead did not arise from intentionally performing a different business computation.

### **12.7 Raw timing samples**

All measurements below are in nanoseconds.

| Input size | Tracing | Seven timing samples                                                 |
| ---------- | ------- | -------------------------------------------------------------------- |
| 1,000      | Off     | 103683, 100398, 170813, 100528, 98956, 99056, 162060                 |
| 1,000      | On      | 483794, 519878, 1038023, 550773, 510564, 520859, 509462              |
| 10,000     | Off     | 1086904, 1028218, 1049439, 1030291, 1060606, 1136357, 1123759        |
| 10,000     | On      | 5249000, 6054268, 6004825, 5520510, 7659287, 5637603, 5442185        |
| 100,000    | Off     | 11096893, 10553591, 10880153, 10324112, 11430485, 11176951, 10721559 |
| 100,000    | On      | 60261509, 70799708, 70300310, 66374474, 66350278, 65055976, 64450383 |

These short shared-environment measurements include runtime variability and do not isolate memory allocation, garbage collection or CPU branch-prediction effects.

### **12.8 Why tracing increases cost**

Each recorded event may introduce additional work:

- Object construction.
- Attribute initialization.
- Collection insertion.
- Reference management.
- Memory allocation.
- Additional retained memory.
- Event-sequence conversion.

In addition, retaining historical integer states can increase memory consumption.

The exact contribution of each factor was not measured separately.

### **12.9 Production instrumentation alternatives**

| Trace strategy       | Benefit                             | Limitation                                     |
| -------------------- | ----------------------------------- | ---------------------------------------------- |
| Full trace           | Complete execution history          | High memory and processing overhead            |
| Sampled trace        | Reduced volume                      | May omit important events                      |
| Bounded ring buffer  | Predictable memory usage            | Older events overwritten                       |
| Error-only trace     | Focuses on exceptional paths        | Normal behavior not fully observable           |
| Conditional tracing  | Enabled for selected requests       | Requires filtering and configuration           |
| Streaming trace sink | Avoids retaining all events locally | Introduces output and backpressure concerns    |
| Aggregated counters  | Low-volume operational visibility   | Insufficient for detailed event reconstruction |

A production algorithm should separate critical business semantics from diagnostic instrumentation.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Guard-clause pattern**

Flatten nested conditionals when rejecting invalid or irrelevant inputs is straightforward:

```python
for tx in rows:

    if tx.account_id != target:
        continue

    if not tx.approved:
        continue

    if tx.amount <= 0:
        continue

    total += tx.amount
```

This improves readability by reducing nesting depth.

However, if each rejection must generate a trace event, a common recording function or explicit branch handling may be preferable.

### **13.2 State-accumulation pattern**

Maintain a small summary that updates incrementally:

```plaintext
INITIALIZE state

FOR EACH item:

    state ← Update(state, item)

RETURN state
```

This is the foundation of:

- Reductions.
- Counters.
- Running sums.
- Minimum and maximum calculations.
- Frequency aggregation.
- Streaming statistics.

### **13.3 Early-exit pattern**

Stop when the required result has been established.

```python
def any_matching_account(rows, target):

    for tx in rows:

        if tx.account_id == target:
            return True

    return False
```

Best-case work is constant, while worst-case work is linear in the number of records, excluding any separate input-validation pass.

Early return is appropriate for existential decision problems, but generally not for full aggregation.

### **13.4 Flag-based control flow**

An alternative to early return is a flag:

```plaintext
found ← False

FOR EACH record:

    IF condition holds:

        found ← True
        BREAK

RETURN found
```

This can be useful when additional cleanup or post-processing is required after exiting the loop.

### **13.5 Loop structure selection**

| Requirement                        | Candidate loop structure                |
| ---------------------------------- | --------------------------------------- |
| Access every record once           | `foreach` / collection iteration        |
| Access elements through indexes    | Counted `for` loop                      |
| Continue until a condition changes | `while`                                 |
| Execute at least once              | Post-tested loop, such as C# `do-while` |
| Enumerate all pairs                | Nested loops                            |
| Find first valid occurrence        | Loop with early return                  |
| Filter unwanted records            | Guard clauses with `continue`           |
| Generate bounded diagnostic events | Instrumented traversal                  |

The appropriate control structure follows from the required behavior and invariant.

### **13.6 Event-driven state-transition pattern**

The transaction processor can be expressed as a state machine:

\\[ State=(count,total,counters) \\]

For every input event \\(t\\):

\\[ State'=Transition(State,t) \\]

This model generalizes to more complex systems, including:

- Workflow processing.
- Event sourcing.
- Stream processors.
- Parsers.
- Finite-state machines.
- Protocol handlers.
- Retry orchestration.

## **14 — Guided LeetCode solutions**

No LeetCode problems are assigned.

Lesson 003 remains within the fundamentals-only block.

The purpose of the standalone transaction example is to develop the ability to reason precisely about:

- Control-flow paths.
- State updates.
- Predicate evaluation.
- Loop boundaries.
- Termination.
- Intermediate execution states.
- Algorithm instrumentation.

Optional guided LeetCode practice begins in Lesson 023.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Transaction screening and reporting control flow**

An enterprise banking reporting component receives a batch of synthetic records and must calculate approved positive credit movements for one account.

**Source transaction records**

**Domain validation**

Identifiers, record types and monetary representation

**Sequential business-rule filtering**

Account → Approval → Positive amount

**Accumulators**

Count and accepted amount

**Observability**

Decision reasons and counters

**Report generation and independent reconciliation**

The local filtering, counters and trace mechanism have been implemented and tested in Python. Database integration, durable audit storage and reporting orchestration are proposed production components.

### **Laboratory 2 — Predicate selectivity and operation accounting**

Suppose a bank processes 10 million records.

Assume:

- 20% match the target account.
- 75% of matching records are approved.
- 90% of approved matching records have positive amounts.

The expected flow is:

**Expected filtering distribution**

All records

10,000,000

Matching account

2,000,000

Approved

1,500,000

Accepted positive credits

1,350,000

Analytical example using the stated conditional probabilities.

Account checks:

\\[ 10,000,000 \\]

Approval checks:

\\[ 10,000,000\times0.2=2,000,000 \\]

Amount checks:

\\[ 2,000,000\times0.75=1,500,000 \\]

Total:

\\[ 13,500,000 \\]

Without conditional short-circuiting:

\\[ 3\times10,000,000=30,000,000 \\]

The simplified expected predicate-work reduction is:

\\[ \frac{30,000,000-13,500,000}{30,000,000} =55\\% \\]

This is not a measured runtime reduction.

### **Laboratory 3 — Bounded trace retention**

One way to prevent trace memory from increasing indefinitely is to retain only the most recent \\(b\\) events.

Python's `collections.deque` provides a reference implementation for this behavior.

```python
from collections import deque

buffer = deque(maxlen=3)

for value in range(6):
    buffer.append(value)

print(list(buffer))
```

Expected output:

```plaintext
[3, 4, 5]
```

A bounded trace buffer has memory proportional to its configured capacity rather than the total processed input length.

However, losing older events makes it unsuitable as the sole authoritative audit history for systems requiring complete event retention.

### **Laboratory 4 — Diagnosing a missing final record**

Suppose a processing function uses:

```python
for i in range(len(rows) - 1):

    process_record(rows[i])
```

For six records, it visits indices:

```plaintext
0, 1, 2, 3, 4
```

Index 5 is omitted.

Using our synthetic fixture, the omitted record is:

```plaintext
(101, True, 50)
```

Correct result:

```plaintext
Accepted count = 2
Total = 1050
```

Incorrect result:

```plaintext
Accepted count = 1
Total = 1000
```

The incorrect loop might pass a test fixture where the final record happens to be rejected.

This illustrates why boundary tests and intermediate trace verification are important.

### **Laboratory 5 — Control flow versus data flow**

Consider:

```plaintext
approved ← true
amount ← 100

IF approved:
    total ← amount
ELSE:
    total ← 0
```

Control flow determines which assignment executes.

Data flow describes which values influence `total`.

Understanding both control dependencies and data dependencies is useful in compiler analysis, parallel execution and program optimization.

### **15.1 Enterprise engineering connections**

| System                     | Application                                   |
| -------------------------- | --------------------------------------------- |
| SQL query executor         | Tuple traversal and predicate filtering       |
| Compiler                   | Control-flow and data-flow analysis           |
| Banking transaction engine | Ordered rule evaluation                       |
| Observability platform     | Trace events, operation counters and sampling |
| Distributed workflow       | Explicit state transitions                    |
| Stream processor           | Incremental state accumulation                |
| Static analyzer            | Unreachable code and boundary reasoning       |
| Performance profiler       | Identifying frequently executed paths         |

## **16 — Technical summary, official references and next lesson**

### **16.1 Core concepts**

| Concept                  | Engineering meaning                                 |
| ------------------------ | --------------------------------------------------- |
| Pseudocode               | Precise, language-independent algorithm description |
| Program state            | Values relevant to the current execution            |
| Assignment               | State transformation                                |
| Sequence                 | Ordered execution of instructions                   |
| Selection                | Conditional path choice                             |
| Iteration                | Repeated state transformation                       |
| Short-circuit evaluation | Avoid unnecessary operand evaluation                |
| Control-flow graph       | Directed graph of possible execution paths          |
| Execution trace          | Observed sequence of paths and state changes        |
| Loop invariant           | Property preserved at iteration boundaries          |
| Loop variant             | Decreasing quantity used to establish termination   |
| Operation counter        | Explicit logical-work instrumentation               |
| Trace event              | Recorded snapshot of selected execution state       |

### **16.2 Complexity summary**

| Operation or pattern        | Time                      | Auxiliary space under unit-cost assumptions |
| --------------------------- | ------------------------- | ------------------------------------------- |
| Sequential traversal        | \\(\Theta(n)\\)           | \\(O(1)\\)                                  |
| Conditional accumulation    | \\(\Theta(n)\\)           | \\(O(1)\\)                                  |
| Full instrumented trace     | \\(\Theta(n)\\)           | \\(O(n)\\) events                           |
| Bounded trace retention     | \\(\Theta(n)\\) traversal | \\(O(b)\\) events                           |
| Nested independent loops    | \\(\Theta(nm)\\)          | \\(O(1)\\), excluding outputs               |
| Triangular pair enumeration | \\(\Theta(n^2)\\)         | \\(O(1)\\), excluding outputs               |
| Halving loop                | \\(\Theta(\log n)\\)      | \\(O(1)\\)                                  |
| Early-exit linear search    | \\(O(n)\\) worst case     | \\(O(1)\\)                                  |

### **16.3 Essential engineering principles**

1. Represent algorithms clearly in pseudocode before implementation.
2. Understand how each instruction transforms state.
3. Derive the valid loop boundaries explicitly.
4. Distinguish a possible control-flow path from an actual execution trace.
5. Preserve correctness when reordering predicates.
6. Use invariants to explain intermediate and final states.
7. Use a decreasing loop variant to establish termination.
8. Separate operation counts from measured execution times.
9. Treat instrumentation as an additional workload.
10. Ensure that observability does not change business semantics.

The standalone Python implementation passed deterministic and randomized software validation, including checks of intermediate states. The trace overhead was measured in the available runtime. C# execution, detailed physical-memory measurement and native machine-code inspection were not available in this environment.

### **16.4 Official and academic references**

| Reference                                                                                                                                                        | Relevant topics                          |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------- |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                       | Algorithm representation and analysis    |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)         | Logic, induction and mathematical proofs |
| [Microsoft — C# Selection Statements](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/selection-statements?utm_source=chatgpt.com) | Conditional control flow                 |
| [Microsoft — C# Iteration Statements](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/iteration-statements?utm_source=chatgpt.com) | Loops and iteration                      |
| [Python — Control Flow Tools](https://docs.python.org/3/tutorial/controlflow.html?utm_source=chatgpt.com)                                                        | Python branches, loops and functions     |
| [Python — dis](https://docs.python.org/3/library/dis.html?utm_source=chatgpt.com)                                                                                | Bytecode disassembly                     |
| [CPython Source](https://github.com/python/cpython?utm_source=chatgpt.com)                                                                                       | Interpreter source investigation         |
| [.NET Runtime Source](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                                  | JIT and runtime internals                |
| [Roslyn Compiler Source](https://github.com/dotnet/roslyn?utm_source=chatgpt.com)                                                                                | C# compiler internals                    |

## **Next lesson prompt**

## **Lesson 004 — Abstract Data Types & Interface Contracts**

Start Lesson 004 — Abstract Data Types & Interface Contracts.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including abstract data types, mathematical ADT specifications, operation semantics, abstract state, concrete representation, abstraction functions, representation invariants, interface contracts, preconditions, postconditions, algebraic specifications, encapsulation, representation independence, mutability, immutable data structures, generic interfaces, exception contracts, behavioral substitutability, equivalence of implementations, stack and queue ADTs, mathematical correctness proofs and algorithmic trade-offs.

Include internal diagrams, execution traces, mathematical derivations, standalone C# and Python implementations, standard-library comparisons, performance analysis, deterministic software tests, enterprise banking scenarios and practical laboratories.

No cumulative projects, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

Start Lesson 004&#x20;
