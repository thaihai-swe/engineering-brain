# **Lesson 015 — Amortized & Expected Analysis**

## **Phase 02 — Discrete Mathematics & Complexity Analysis**

# **01 — Learning Objectives and Prerequisites**

In Lesson 011, we studied asymptotic time complexity. In Lesson 012, we examined space complexity and resource accounting. In Lesson 014, we developed mathematical techniques for proving algorithm correctness.

We now combine these foundations to answer a more advanced engineering question:

**How can a data structure remain efficient when some of its individual operations are expensive?**

Consider a dynamic array that stores banking transactions.

Most insertions simply write a transaction into an available array position. However, when the underlying array becomes full, inserting another transaction requires:

1. Allocating a larger array.
2. Copying existing transactions.
3. Replacing the underlying storage reference.
4. Inserting the new transaction.

One insertion might require copying one million existing records.

Nevertheless, under an appropriate capacity growth policy, insertion has an amortized time complexity of \\(\Theta(1)\\).

Understanding why this statement is mathematically correct—and what it does **not** guarantee—is the central objective of this lesson.

## **1.1 Learning objectives**

By the end of this lesson, you will understand:

| Area                    | Concepts                                                                 |
| ----------------------- | ------------------------------------------------------------------------ |
| Amortized analysis      | Aggregate, accounting and potential methods                              |
| Performance guarantees  | Worst-case, average-case, expected and amortized complexity              |
| Dynamic arrays          | Capacity growth, resizing, shrinking and resize thrashing                |
| Stacks                  | Multipop operations                                                      |
| Queues                  | FIFO queues implemented with two stacks                                  |
| Binary counters         | Bit flips and amortized increment costs                                  |
| Discrete probability    | Sample spaces, events and conditional probability                        |
| Probability rules       | Total probability and Bayes' theorem                                     |
| Independence            | Pairwise and mutual independence                                         |
| Distributions           | Bernoulli, binomial and geometric                                        |
| Statistical mathematics | Expectation, variance and covariance                                     |
| Randomized analysis     | Indicator variables, linearity of expectation and expected collisions    |
| Engineering             | Operation counters, deterministic simulation and performance measurement |

## **1.2 Prerequisite mathematics**

We will use:

- Arithmetic and geometric series.
- Logarithms.
- Summation notation.
- Mathematical induction.
- Representation invariants.
- Basic counting and combinatorics.
- Big O, Big Omega and Big Theta.
- Unit-cost RAM and bit-complexity models.

No source code from previous lessons is required.

## **1.3 Why this matters in software engineering**

Amortized and expected analysis appears throughout modern software systems.

| Technology or structure       | Relevant analysis                      |
| ----------------------------- | -------------------------------------- |
| C# `List<T>`                  | Amortized capacity expansion           |
| C# `Dictionary<TKey,TValue>`  | Expected lookup and amortized resizing |
| C# `Queue<T>`                 | Amortized storage expansion            |
| C# `Stack<T>`                 | Amortized storage expansion            |
| Hash tables                   | Expected collision costs               |
| Disjoint-set union            | Amortized operation complexity         |
| Database hash aggregation     | Hash-distribution-dependent costs      |
| Transaction buffers           | Allocation and copying bursts          |
| Asynchronous message queues   | Uneven processing costs                |
| Randomized sorting algorithms | Expected running time                  |
| Network retry mechanisms      | Geometric probability distributions    |

# **02 — Fundamental Concepts and Terminology**

## **2.1 The problem with individual-operation analysis**

Suppose an operation sequence contains the following costs:

```plaintext
Operation:    1   2   3   4   5   6   7   8   9
Actual cost:  1   2   3   1   5   1   1   1   9
```

The ninth operation performs nine units of work.

However, the entire sequence performs only:

\\[ 1+2+3+1+5+1+1+1+9=24 \\]

The average cost across this particular sequence is:

\\[ \frac{24}{9}\approx 2.67 \\]

036912123456789

The challenge is to prove that this behavior continues for arbitrarily long operation sequences, rather than merely observing it for nine insertions.

## **2.2 Actual cost**

Let:

\\[ c_i \\]

represent the actual computational cost of operation \\(i\\).

Depending on the chosen computational model, cost may represent:

- Array element assignments.
- Key comparisons.
- Stack pushes and pops.
- Hash evaluations.
- Bit flips.
- Memory accesses.
- Copied records.

The total cost of a sequence containing \\(m\\) operations is:

\\[ C(m)=\sum\_{i=1}^{m}c_i \\]

An abstract operation count is not the same thing as a CPU cycle count or elapsed execution time.

## **2.3 Worst-case complexity**

Worst-case complexity describes the maximum cost over all valid inputs or states of a given size.

\\[ T\_{\text{worst}}(n) = \max\_{x\in I_n} T(x) \\]

For a full dynamic array containing \\(n\\) elements, appending an additional element requires copying all existing elements.

\\[ T\_{\text{worst}}(n)=\Theta(n) \\]

## **2.4 Average-case complexity**

Average-case complexity assumes a probability distribution over possible inputs.

For discrete inputs:

\\[ T\_{\text{avg}}(n) = \sum\_{x\in I_n}P(X=x)T(x) \\]

The result depends on the selected probability distribution.

For example, a sequential search might find its target at any of \\(n\\) positions with equal probability.

Its expected comparison count is:

\\[ E[C] = \frac{1+2+\cdots+n}{n} = \frac{n+1}{2} \\]

Therefore:

\\[ E[C]=\Theta(n) \\]

This calculation assumes the target exists and every position is equally likely.

## **2.5 Expected complexity**

Expected complexity measures expected computational cost over a defined source of randomness.

That randomness can originate from:

- Input distributions.
- Random choices made internally by an algorithm.
- Randomized hash functions.
- Random sampling.
- Environmental behavior represented by an explicit probability model.

For a randomized algorithm with fixed input \\(x\\) and random choices \\(R\\):

\\[ E_R[T(x,R)] \\]

A stronger useful formulation is:

\\[ \max\_{x\in I_n}E_R[T(x,R)] \\]

This represents the worst input's expected cost over the algorithm's randomness.

## **2.6 Amortized complexity**

Amortized analysis bounds the total cost of an operation sequence, including its expensive operations.

For every valid sequence \\(\sigma\\) of \\(m\\) operations starting from a specified initial state, suppose:

\\[ C(\sigma)\leq K m+B \\]

where \\(K\\) and \\(B\\) are constants independent of \\(m\\).

Then the average cost across such sequences is bounded by:

\\[ \frac{C(\sigma)}{m} \leq K+\frac{B}{m} \\]

For positive \\(m\\), this gives an amortized complexity of \\(O(1)\\).

**No probability distribution is required.**

The bound can hold even when an adversary chooses the operations.

The initial state matters: an already populated data structure may carry a nonzero initial potential or construction cost that must be included in the analysis.

## **2.7 Comparing the different guarantees**

| Analysis           | Mathematical meaning                  | Requires randomness? | Controls individual latency? |
| ------------------ | ------------------------------------- | -------------------- | ---------------------------- |
| Worst-case         | Maximum individual cost               | No                   | Yes, within the model        |
| Best-case          | Minimum individual cost               | No                   | No                           |
| Average-case       | Mean over input distribution          | Yes                  | No                           |
| Expected           | Mean over defined randomness          | Yes                  | No                           |
| Amortized          | Bound over operation sequences        | No                   | No                           |
| Expected amortized | Expected bound on total sequence cost | Yes                  | No                           |

A data structure may simultaneously have:

\\[ T\_{\text{worst}}(n)=\Theta(n) \\]

and

\\[ T\_{\text{amortized}}(n)=\Theta(1) \\]

There is no contradiction because the two statements describe different guarantees.

## **2.8 Three methods of amortized analysis**

## **Amortized analysis techniques**

**Aggregate method**

Sum actual costs across the entire operation sequence, then divide by the operation count.

**Accounting method**

Assign artificial charges to operations. Save excess charges as credits that pay for future expensive operations.

**Potential method**

Associate stored credit with the mathematical state of the data structure. Calculate amortized cost from changes in potential.

These methods provide alternative ways of proving sequence-level bounds. They do not change the actual algorithms.

# **03 — Mathematical Foundations**

## **3.1 Aggregate method**

The aggregate method starts with:

\\[ C(m)=\sum\_{i=1}^{m}c_i \\]

If we prove:

\\[ C(m)\leq Km \\]

then:

\\[ \frac{C(m)}{m}\leq K \\]

Therefore, the amortized cost is \\(O(1)\\).

### **Geometric growth example**

Consider a dynamic array beginning with capacity 1. Whenever it becomes full, its capacity doubles.

```plaintext
1 → 2 → 4 → 8 → 16 → 32 → 64 → ...
```

The numbers of existing elements copied during successive expansions are:

\\[ 1,2,4,8,16,\ldots \\]

The geometric series is:

\\[ \sum\_{j=0}^{k}2^j=2^{k+1}-1 \\]

### **Derivation**

Let:

\\[ S=1+2+4+\cdots+2^k \\]

Multiply by two:

\\[ 2S=2+4+8+\cdots+2^{k+1} \\]

Subtract:

\\[ 2S-S=2^{k+1}-1 \\]

Thus:

\\[ S=2^{k+1}-1 \\]

For \\(n\geq1\\) appends from an empty capacity-one array, the final capacity is:

\\[ M=2^{\lceil\log_2 n\rceil} \\]

The exact total number of copied existing elements is:

\\[ C\_{\text{copy}}(n)=M-1 \\]

Since:

\\[ n\leq M<2n \\]

we obtain:

\\[ C\_{\text{copy}}(n)<2n-1 \\]

Each append also performs one insertion write.

Consequently:

\\[ C\_{\text{total}}(n)=n+M-1<3n \\]

Therefore:

\\[ \boxed{T\_{\text{append, amortized}}(n)=\Theta(1)} \\]

The model counts element copies and insertion writes. Allocation initialization, runtime bookkeeping and garbage collection are considered separately.

## **3.2 Fixed-increment growth**

Suppose capacity increases by a fixed amount \\(d\\), rather than multiplying by a constant.

```plaintext
d → 2d → 3d → 4d → ... → kd
```

The total number of copied elements is:

\\[ d+2d+3d+\cdots+(k-1)d \\]

Using the arithmetic-series formula:

\\[ C\_{\text{copy}} = d\frac{k(k-1)}{2} \\]

With \\(k=\Theta(n/d)\\):

\\[ C\_{\text{copy}} = \Theta\left(\frac{n^2}{d}\right) \\]

When \\(d\\) is a fixed positive constant:

\\[ C\_{\text{copy}}=\Theta(n^2) \\]

The amortized insertion cost becomes:

\\[ \boxed{\Theta(n)} \\]

Geometric growth and fixed-increment growth therefore have fundamentally different asymptotic behavior.

## **3.3 General geometric growth factor**

Let capacity grow by a fixed factor:

\\[ g>1 \\]

Ignoring integer rounding for the derivation, capacities are:

\\[ 1,g,g^2,\ldots,g^k \\]

The total copying cost before reaching capacity \\(g^k\\) is:

\\[ \sum\_{j=0}^{k-1}g^j = \frac{g^k-1}{g-1} \\]

Since the final capacity is less than \\(gn\\):

\\[ C\_{\text{copy}} < \frac{gn}{g-1} \\]

Hence:

\\[ C\_{\text{total}} < n\left(1+\frac{g}{g-1}\right) \\]

The amortized complexity remains constant for any fixed \\(g>1\\).

| Growth factor | Asymptotic upper coefficient for copy work | Maximum approximate spare fraction immediately after growth |
| ------------- | ------------------------------------------ | ----------------------------------------------------------- |
| 1.25          | 5                                          | 20%                                                         |
| 1.5           | 3                                          | 33.3%                                                       |
| 2             | 2                                          | 50%                                                         |
| 3             | 1.5                                        | 66.7%                                                       |

Larger growth factors reduce copying frequency but increase spare capacity. A real implementation must also handle integer rounding, minimum growth and maximum array size.

## **3.4 Accounting method**

The accounting method introduces an artificial charge:

\\[ \hat c_i \\]

After operation \\(i\\), the total accumulated credit is:

\\[ B_i=B\_{i-1}+\hat c_i-c_i \\]

Initially:

\\[ B_0=0 \\]

A valid accounting proof requires:

\\[ B_i\geq0 \\]

for every prefix of the operation sequence.

If credits never become negative:

\\[ \sum\_{i=1}^{m}c_i \leq \sum\_{i=1}^{m}\hat c_i \\]

### **Dynamic-array accounting**

Charge every append three units:

- One unit pays for the current insertion.
- Two units are deposited into a credit bank.
- Accumulated credit pays for existing-element copies during resizing.

This is mathematical bookkeeping, not an actual bank account or memory allocation.

Since every operation receives a constant charge, proving that the credit bank never goes negative proves constant amortized cost.

## **3.5 Potential method**

Let \\(D_i\\) be the state of the data structure after operation \\(i\\).

Define a potential function:

\\[ \Phi(D_i) \\]

The amortized cost is:

\\[ \boxed{ \hat c_i = c_i+\Phi(D_i)-\Phi(D\_{i-1}) } \\]

Equivalently:

\\[ \hat c_i=c_i+\Delta\Phi_i \\]

Interpretation:

- Increasing potential saves work credit for future operations.
- Decreasing potential releases stored credit.
- An expensive operation can have a small amortized cost if potential decreases sufficiently.

### **Telescoping sum derivation**

Sum the amortized costs:

\\[ \sum\_{i=1}^{m}\hat c_i = \sum\_{i=1}^{m}c_i+ \sum\_{i=1}^{m} \left(\Phi(D_i)-\Phi(D\_{i-1})\right) \\]

Expanding the second summation:

\\[ \begin{aligned} &\Phi(D_1)-\Phi(D_0)\\\ +&\Phi(D_2)-\Phi(D_1)\\\ +&\Phi(D_3)-\Phi(D_2)\\\ &\quad\vdots\\\ +&\Phi(D_m)-\Phi(D\_{m-1}) \end{aligned} \\]

All intermediate terms cancel:

\\[ \sum\_{i=1}^{m}\hat c_i = \sum\_{i=1}^{m}c_i+ \Phi(D_m)-\Phi(D_0) \\]

Rearrange:

\\[ \boxed{ \sum\_{i=1}^{m}c_i = \sum\_{i=1}^{m}\hat c_i+ \Phi(D_0)-\Phi(D_m) } \\]

A common sufficient condition is:

\\[ \Phi(D_0)=0 \\]

and

\\[ \Phi(D_i)\geq0 \\]

Under these conditions:

\\[ \sum c_i\leq\sum\hat c_i \\]

More generally, a bounded initial potential can be included as an additive term.

## **3.6 Discrete probability**

Amortized analysis does not require probability, but expected analysis does.

A probability space contains:

- Sample space \\(\Omega\\): all possible outcomes.
- Events: subsets of possible outcomes.
- Probability measure \\(P\\).
- Random variables: numerical functions of outcomes.

For a fair three-sided hash-bucket experiment:

\\[ \Omega=\\{0,1,2\\} \\]

\\[ P(X=0)=P(X=1)=P(X=2)=\frac13 \\]

For event \\(A\\), representing the result being either bucket 0 or bucket 2:

\\[ A=\\{0,2\\} \\]

\\[ P(A)=\frac23 \\]

For finite discrete sample spaces:

\\[ \sum\_{\omega\in\Omega}P(\omega)=1 \\]

## **3.7 Conditional probability**

Conditional probability measures the probability of event \\(A\\), given that event \\(B\\) has occurred.

\\[ P(A\mid B)=\frac{P(A\cap B)}{P(B)} \\]

provided:

\\[ P(B)>0 \\]

For example, suppose a synthetic transaction system processes two types of messages:

| Type     | Fraction of messages | Retry probability |
| -------- | -------------------- | ----------------- |
| Standard | 90%                  | 1%                |
| Priority | 10%                  | 5%                |

Then:

\\[ P(\text{retry}\mid\text{priority})=0.05 \\]

This is not the same as the unconditional retry probability.

## **3.8 Law of total probability**

Suppose events \\(B_1,\ldots,B_k\\) partition the sample space.

Then:

\\[ P(A) = \sum\_{j=1}^{k} P(A\mid B_j)P(B_j) \\]

Using the synthetic message example:

\\[ \begin{aligned} P(\text{retry}) &=0.01(0.9)+0.05(0.1)\\\ &=0.009+0.005\\\ &=0.014 \end{aligned} \\]

The overall retry probability is 1.4%.

## **3.9 Bayes' theorem**

Bayes' theorem reverses a conditional probability.

\\[ P(B\mid A)= \frac{P(A\mid B)P(B)}{P(A)} \\]

For a message that required a retry:

\\[ P(\text{priority}\mid\text{retry}) = \frac{0.05(0.1)}{0.014} = \frac5{14} \\]

\\[ \approx35.71\\% \\]

Although priority messages represent only 10% of traffic, they represent approximately 35.71% of retrying messages under this hypothetical model.

This illustrates how different workload classes influence observed performance statistics.

## **3.10 Independence**

Events \\(A\\) and \\(B\\) are independent if:

\\[ P(A\cap B)=P(A)P(B) \\]

When \\(P(B)>0\\), this is equivalent to:

\\[ P(A\mid B)=P(A) \\]

### **Pairwise independence**

A collection is pairwise independent if every pair of distinct events is independent.

### **Mutual independence**

Events are mutually independent if every nonempty subset satisfies the corresponding product rule.

Mutual independence implies pairwise independence, but the reverse is not necessarily true.

Consider two independent fair bits \\(X,Y\\), and:

\\[ Z=X\oplus Y \\]

| X | Y | Z |
| - | - | - |
| 0 | 0 | 0 |
| 0 | 1 | 1 |
| 1 | 0 | 1 |
| 1 | 1 | 0 |

Every row has probability \\(1/4\\).

Each pair of bits is independent.

However:

\\[ P(X=0,Y=0,Z=0)=\frac14 \\]

while:

\\[ P(X=0)P(Y=0)P(Z=0)=\frac18 \\]

They are not mutually independent because \\(Z\\) is determined completely by \\(X\\) and \\(Y\\).

This distinction matters when analyzing hash functions and randomized algorithms.

## **3.11 Expected value**

For a discrete random variable \\(X\\):

\\[ E[X]=\sum_x xP(X=x) \\]

Consider the random cost of processing a message:

| Cost in abstract units | Probability |
| ---------------------- | ----------- |
| 1                      | 0.90        |
| 5                      | 0.09        |
| 100                    | 0.01        |

\\[ E[X] = 1(0.90)+5(0.09)+100(0.01) \\]

\\[ E[X]=2.35 \\]

An expected cost of 2.35 does not mean that an individual operation performs 2.35 units of work.

It is the probability-weighted mean.

## **3.12 Bernoulli distribution**

A Bernoulli random variable represents one binary event.

\\[ X= \begin{cases} 1 & \text{success}\\\ 0 & \text{failure} \end{cases} \\]

with:

\\[ P(X=1)=p \\]

\\[ P(X=0)=1-p \\]

Its expectation is:

\\[ E[X]=p \\]

Since \\(X^2=X\\):

\\[ E[X^2]=p \\]

Therefore:

\\[ \operatorname{Var}(X)=p-p^2=p(1-p) \\]

Applications include representing:

- A hash collision.
- A cache hit.
- A transaction requiring retry.
- A randomly sampled record.

## **3.13 Binomial distribution**

Let:

\\[ X=X_1+\cdots+X_n \\]

where the \\(X_i\\) are mutually independent Bernoulli variables with the same success probability \\(p\\).

Then:

\\[ X\sim\operatorname{Binomial}(n,p) \\]

The probability of exactly \\(k\\) successes is:

\\[ P(X=k)= \binom nk p^k(1-p)^{n-k} \\]

The expectation and variance are:

\\[ E[X]=np \\]

\\[ \operatorname{Var}(X)=np(1-p) \\]

For 1,000 independent transaction attempts, each with a 1% retry probability:

\\[ E[X]=1000(0.01)=10 \\]

\\[ \operatorname{Var}(X)=1000(0.01)(0.99)=9.9 \\]

The standard deviation is:

\\[ \sqrt{9.9}\approx3.146 \\]

Real transactions may share dependencies, such as a common service outage. In those cases, the independence assumption may fail and the binomial model may be inappropriate.

## **3.14 Geometric distribution**

Let \\(X\\) represent the number of attempts until the first success, including the successful attempt.

Assume:

- Attempts are mutually independent.
- Each attempt succeeds with probability \\(p\\).
- \\(0\<p\leq1\\).

Then:

\\[ P(X=k)=(1-p)^{k-1}p \\]

To derive the expectation, use the recursive structure:

\\[ E[X]=1+(1-p)E[X] \\]

The first attempt always costs one attempt. On failure, the process starts again under the same assumptions.

Rearranging:

\\[ pE[X]=1 \\]

\\[ \boxed{E[X]=\frac1p} \\]

The variance is:

\\[ \operatorname{Var}(X)=\frac{1-p}{p^2} \\]

For a hypothetical successful-attempt probability of \\(0.8\\):

\\[ E[X]=1.25 \\]

\\[ \operatorname{Var}(X)=0.3125 \\]

This models an idealized retry process, not the behavior of retries during a correlated production outage.

## **3.15 Variance and covariance**

Variance measures dispersion around the mean:

\\[ \operatorname{Var}(X) = E[(X-E[X])^2] \\]

Expanding:

\\[ \boxed{ \operatorname{Var}(X)=E[X^2]-E[X]^2 } \\]

Covariance measures how two random variables vary together:

\\[ \operatorname{Cov}(X,Y) = E[XY]-E[X]E[Y] \\]

For two variables:

\\[ \operatorname{Var}(X+Y) = \operatorname{Var}(X)+\operatorname{Var}(Y) +2\operatorname{Cov}(X,Y) \\]

For \\(n\\) variables:

\\[ \operatorname{Var}\left(\sum_iX_i\right) = \sum_i\operatorname{Var}(X_i) + 2\sum\_{i\<j}\operatorname{Cov}(X_i,X_j) \\]

Independent variables have zero covariance when the relevant moments exist.

Zero covariance alone does not generally establish independence.

### **Example of correlated costs**

Suppose two transaction retry indicators are always identical because both depend on the same simulated service failure.

Let:

\\[ X=Y \\]

and:

\\[ P(X=1)=0.1 \\]

Then:

\\[ \operatorname{Var}(X) = \operatorname{Var}(Y)=0.09 \\]

\\[ \operatorname{Cov}(X,Y)=0.09 \\]

Therefore:

\\[ \operatorname{Var}(X+Y) = 0.09+0.09+2(0.09) = 0.36 \\]

If we incorrectly assumed independence, we would calculate only 0.18.

The expected total remains 0.2 in both cases, but the variance changes substantially.

## **3.16 Indicator random variables**

An indicator variable represents whether an event occurs:

\\[ I_A= \begin{cases} 1 & A\text{ occurs}\\\ 0 & A\text{ does not occur} \end{cases} \\]

Its expectation is:

\\[ E[I_A]=P(A) \\]

Indicator variables allow complex quantities to be decomposed into individual events.

For example, the total number of colliding key pairs in a hash table can be expressed as a sum of pairwise collision indicators.

## **3.17 Linearity of expectation**

For random variables with finite expectations:

\\[ \boxed{ E\left[\sum\_{i=1}^{n}X_i\right] = \sum\_{i=1}^{n}E[X_i] } \\]

**Independence is not required.**

For two variables:

\\[ \begin{aligned} E[X+Y] &=\sum\_{x,y}(x+y)P(X=x,Y=y)\\\ &=\sum\_{x,y}xP(X=x,Y=y)\\\ &\quad+\sum\_{x,y}yP(X=x,Y=y)\\\ &=E[X]+E[Y] \end{aligned} \\]

This is one of the most important techniques in randomized algorithm analysis.

## **3.18 Union bound**

For arbitrary events \\(A_1,\ldots,A_n\\):

\\[ \boxed{ P\left(\bigcup\_{i=1}^{n}A_i\right) \leq\sum\_{i=1}^{n}P(A_i) } \\]

Independence is not required.

The reason is that:

\\[ I\_{\cup A_i}\leq\sum_i I\_{A_i} \\]

Taking expectations gives the union bound.

For ten potential failure events, each with probability at most 0.001:

\\[ P(\text{at least one failure})\leq0.01 \\]

This is an upper bound, not necessarily an equality.

More advanced probabilistic tail bounds are deferred to Lesson 144, consistent with our roadmap.

# **04 — Internal Architecture and Memory Layout**

## **4.1 Dynamic-array representation**

A dynamic array provides the logical behavior of an indexed sequence while using a fixed-size physical array internally.

Its state contains:

```plaintext
DynamicArray<T>
│
├── Buffer ────────────────┐
├── Count = 5              │
└── Capacity = 8           │
                           ▼
Index:     0    1    2    3    4    5    6    7
         ┌────┬────┬────┬────┬────┬────┬────┬────┐
Buffer:  │ A  │ B  │ C  │ D  │ E  │    │    │    │
         └────┴────┴────┴────┴────┴────┴────┴────┘
          ◄── Logical elements ──► ◄─ Unused ──►
```

The count and capacity have different meanings:

- **Count:** number of logically stored elements.
- **Capacity:** number of elements the current array can accommodate.

The fundamental representation invariant is:

\\[ 0\leq n\leq M \\]

where \\(n\\) is count and \\(M\\) is capacity.

Valid element indices satisfy:

\\[ 0\leq i\<n \\]

An index can be physically inside the allocated array while still being outside the logical collection.

## **4.2 Resize operation**

Consider a full array containing four transaction IDs.

Before insertion — Count = 4, capacity = 4

101

0

102

1

103

2

104

3

Allocate an array with capacity 8 and copy four elements

101

102

103

104

–

–

–

–

Insert transaction 105 — Count = 5, capacity = 8

101

102

103

104

105

–

–

–

Actual modeled cost: four element copies and one insertion write.

## **4.3 Peak memory during resizing**

During copying, both arrays may be live simultaneously.

For an old capacity of \\(M\\) and new capacity \\(2M\\):

\\[ M\_{\text{peak slots}}=M+2M=3M \\]

For one million elements occupying 32 bytes per inline element:

| Allocation           | Payload size |
| -------------------- | ------------ |
| Old array            | 32 MB        |
| New array            | 64 MB        |
| Combined live arrays | 96 MB        |

These are decimal MB and exclude array headers, alignment, unrelated allocations and garbage collector overhead.

If the collection stores references rather than inline value types, resizing copies references—not entire referenced objects.

Important C# distinctions:

- `int[]` stores integer values.
- An array of fixed-size structs stores struct values.
- An array of class types stores object references.
- Copying references can involve garbage collector write barriers.
- Actual object layout is a runtime implementation detail.

The old buffer becomes eligible for garbage collection when no references keep it reachable. It is not necessarily reclaimed immediately.

## **4.4 Dynamic-array growth and memory trade-off**

### **Capacity growth explorer**

Idealized geometric expansion from a full array containing 1,000 elements, followed by one insertion.

1.25×1.5×2×3×

New capacity

# **2,000**

Unused slots after insertion

# **999**

Existing elements copied

# **1,000**

Upper copy-work coefficient

# **2.00**

Occupied: 50.0%Unused: 50.0%

Smaller growth factors save unused capacity but increase the total copying work over long insertion sequences.

## **4.5 Two-stack queue representation**

A FIFO queue can be implemented using two LIFO stacks.

- `incoming`: receives newly enqueued items.
- `outgoing`: supplies items in FIFO order.

```plaintext
          ENQUEUE
             │
             ▼
      Incoming stack
      ┌─────────────┐
Top   │     105     │
      │     104     │
      │     103     │
      └─────────────┘
             │
             │ Transfer only when
             │ outgoing is empty
             ▼
      Outgoing stack
      ┌─────────────┐
Top   │     101     │────────► DEQUEUE
      │     102     │
      └─────────────┘
```

The logical FIFO sequence is:

```plaintext
101, 102, 103, 104, 105
```

The critical invariant is:

\\[ Q= \operatorname{topToBottom}(\text{outgoing}) \mathbin{\Vert} \operatorname{bottomToTop}(\text{incoming}) \\]

Here, \\(\Vert\\) denotes sequence concatenation.

Each item moves:

1. Into the incoming stack.
2. From incoming to outgoing.
3. Out of the outgoing stack.

An individual dequeue may cause many transfers, but each element can be transferred at most once.

## **4.6 Stack multipop representation**

A multipop operation removes up to \\(k\\) elements from a stack.

```plaintext
Before MULTIPOP(3):

Top
 ▼
 E
 D
 C
 B
 A

After MULTIPOP(3):

Top
 ▼
 B
 A
```

Although a multipop may remove thousands of entries, it cannot remove an element that has not previously been pushed.

That observation is the foundation of the aggregate proof.

## **4.7 Binary-counter representation**

A binary counter can be represented as an array of bits.

```plaintext
Index:     3   2   1   0
          ┌───┬───┬───┬───┐
Bits:     │ 0 │ 1 │ 1 │ 1 │
          └───┴───┴───┴───┘
                         ▲
                    Least significant
                           bit

Value = 7
```

Incrementing to 8 gives:

```plaintext
0111 → 1000
```

Four bits change.

However, the least significant bit flips much more frequently than higher-order bits.

Studying the total flips over a long sequence gives an amortized constant bound.

This is a bit-operation analysis. A fixed-width CPU integer increment is a different computational model, usually treated as a single primitive arithmetic operation.

# **05 — Algorithm Mechanics and Execution Diagrams**

## **5.1 Dynamic-array append algorithm**

```plaintext
ALGORITHM Append(value)

    IF Count = Capacity THEN
        newCapacity ← 2 × Capacity
        newBuffer ← allocate array(newCapacity)

        FOR i ← 0 TO Count - 1 DO
            newBuffer[i] ← buffer[i]
        END FOR

        buffer ← newBuffer
        Capacity ← newCapacity
    END IF

    buffer[Count] ← value
    Count ← Count + 1
```

Append valueArray full?Write value at CountAllocate double capacityCopy existing elementsReplace buffer referenceIncrement CountReturnNoYes

Cost model:

- Ordinary append: one element write.
- Resizing append: \\(n\\) copies and one element write.
- Allocation failure, invalid capacity and integer overflow must be handled independently of the complexity proof.

## **5.2 Dynamic-array shrinking**

If we allow removals, we might reclaim unnecessary capacity.

A naive shrinking rule is:

```plaintext
Grow:
    When count = capacity, double capacity.

Shrink:
    When count becomes capacity / 2,
    halve capacity.
```

Unfortunately, this policy can cause repeated growth and shrinking.

### **Resize thrashing**

Suppose:

```plaintext
Count = 4
Capacity = 4
```

An adversarial sequence alternates append and remove-last:

```plaintext
Append → Count = 5, Capacity = 8
Remove → Count = 4, Capacity = 4

Append → Count = 5, Capacity = 8
Remove → Count = 4, Capacity = 4

Repeat...
```

Each append copies four existing elements. Each removal copies another four remaining elements.

At a large capacity, a repeated sequence of this form produces \\(\Theta(n)\\) copying per operation.

### **The solution: hysteresis**

Use separated growth and shrinking thresholds.

```plaintext
Grow when:
    Count = Capacity

Shrink after removal when:
    Count ≤ Capacity / 4

Shrink to:
    Capacity / 2
```

### **Resize hysteresis**

After resizing, utilization returns near 50%, leaving room before either resize threshold is encountered again.

This separation prevents consecutive operations from repeatedly reversing the previous resize.

A minimum capacity is also needed to avoid shrinking to zero.

## **5.3 Multipop algorithm**

```plaintext
ALGORITHM MultiPop(k)

    REQUIRE k ≥ 0

    removed ← 0

    WHILE removed < k AND stack is not empty DO
        Pop()
        removed ← removed + 1
    END WHILE

    RETURN removed
```

For a stack initially containing \\(s\\) elements:

\\[ c=\min(k,s) \\]

when measuring successful element removals.

Including loop checks and operation overhead:

\\[ T(k,s)=\Theta(1+\min(k,s)) \\]

A multipop request of one billion does not perform one billion pops if the stack contains only five elements.

## **5.4 Two-stack queue algorithms**

### **Enqueue**

```plaintext
ALGORITHM Enqueue(value)

    incoming.Push(value)
```

Actual stack-operation cost:

\\[ c\_{\text{enqueue}}=1 \\]

### **Dequeue**

```plaintext
ALGORITHM Dequeue()

    IF incoming is empty AND outgoing is empty THEN
        THROW underflow
    END IF

    IF outgoing is empty THEN

        WHILE incoming is not empty DO
            value ← incoming.Pop()
            outgoing.Push(value)
        END WHILE

    END IF

    RETURN outgoing.Pop()
```

DequeueQueue empty?Underflow errorOutgoing empty?Pop outgoingIncoming empty?Pop incomingPush outgoingReturn oldest elementYesNoNoYesNoYes

When transferring \\(k\\) elements:

\\[ c\_{\text{dequeue}}=2k+1 \\]

There are:

- \\(k\\) incoming pops.
- \\(k\\) outgoing pushes.
- One outgoing pop.

## **5.5 Binary-counter increment algorithm**

For a \\(b\\)-bit counter where arithmetic wraps modulo \\(2^b\\):

```plaintext
ALGORITHM Increment()

    i ← 0

    WHILE i < b AND bits[i] = 1 DO
        bits[i] ← 0
        i ← i + 1
    END WHILE

    IF i < b THEN
        bits[i] ← 1
    END IF
```

The number of bit flips depends on the number of trailing ones.

Let \\(t(x)\\) be the number of trailing ones in binary representation \\(x\\).

For an increment without overflow:

\\[ c(x)=t(x)+1 \\]

If the counter contains all ones, the wrapping increment flips exactly \\(b\\) bits.

# **06 — Step-by-Step Worked Examples**

## **6.1 Dynamic-array complete operation trace**

We start with:

```plaintext
Count = 0
Capacity = 1
Actual total cost = 0
```

For the append-only potential proof, define:

\\[ \Phi(n,M)=2n-M+1 \\]

The added constant 1 ensures that initial potential is zero for our empty capacity-one starting state.

For reachable append-only states, this potential is nonnegative.

| Append | Count after | Capacity | Copies | Actual cost | Potential after | Amortized cost |
| ------ | ----------- | -------- | ------ | ----------- | --------------- | -------------- |
| 0      | 0           | 1        | 0      | 0           | 0               | —              |
| 1      | 1           | 1        | 0      | 1           | 2               | 3              |
| 2      | 2           | 2        | 1      | 2           | 3               | 3              |
| 3      | 3           | 4        | 2      | 3           | 3               | 3              |
| 4      | 4           | 4        | 0      | 1           | 5               | 3              |
| 5      | 5           | 8        | 4      | 5           | 3               | 3              |
| 6      | 6           | 8        | 0      | 1           | 5               | 3              |
| 7      | 7           | 8        | 0      | 1           | 7               | 3              |
| 8      | 8           | 8        | 0      | 1           | 9               | 3              |
| 9      | 9           | 16       | 8      | 9           | 3               | 3              |

Totals:

\\[ \sum c_i=24 \\]

\\[ \sum\hat c_i=27 \\]

\\[ \Phi(D_9)=3 \\]

Verify the telescoping identity:

\\[ 24=27+0-3 \\]

### **Interactive dynamic-array trace**

Append 9

1

2

3

4

5

6

7

8

9

–

–

–

–

–

–

–

Capacity

# **16**

Existing copies

# **8**

Actual cost

# **9**

Potential

# **3**

Amortized cost

# **3**

Total actual cost

# **24**

\#1

1

\#2

2

\#3

3

\#4

1

\#5

5

\#6

1

\#7

1

\#8

1

\#9

9

Bars show actual insertion work. Every completed operation has a mathematically derived amortized cost of three.

## **6.2 Stack multipop trace**

Operation sequence:

```plaintext
Push(A)
Push(B)
Push(C)
Push(D)
Push(E)
MultiPop(4)
MultiPop(10)
```

Define the potential as the number of stored elements:

\\[ \Phi(S)=|S| \\]

| Operation    | Stack size after | Actual element work | Change in potential | Amortized work |
| ------------ | ---------------- | ------------------- | ------------------- | -------------- |
| Push A       | 1                | 1                   | +1                  | 2              |
| Push B       | 2                | 1                   | +1                  | 2              |
| Push C       | 3                | 1                   | +1                  | 2              |
| Push D       | 4                | 1                   | +1                  | 2              |
| Push E       | 5                | 1                   | +1                  | 2              |
| MultiPop(4)  | 1                | 4                   | −4                  | 0              |
| MultiPop(10) | 0                | 1                   | −1                  | 0              |
| **Total**    |                  | **10**              | **0**               | **10**         |

A zero amortized element-operation cost does not mean the implementation performs no work. Method invocations and empty checks introduce constant overhead.

## **6.3 Two-stack queue trace**

Consider:

```plaintext
Enqueue(101)
Enqueue(102)
Enqueue(103)
Dequeue()
Enqueue(104)
Dequeue()
Dequeue()
Dequeue()
```

Define:

\\[ \Phi(Q)=2|\text{incoming}| \\]

Stacks are displayed with their top element first.

| Operation     | Incoming      | Outgoing | Actual cost | Potential | Amortized cost |
| ------------- | ------------- | -------- | ----------- | --------- | -------------- |
| Enqueue 101   | 101           | Empty    | 1           | 2         | 3              |
| Enqueue 102   | 102, 101      | Empty    | 1           | 4         | 3              |
| Enqueue 103   | 103, 102, 101 | Empty    | 1           | 6         | 3              |
| Dequeue → 101 | Empty         | 102, 103 | 7           | 0         | 1              |
| Enqueue 104   | 104           | 102, 103 | 1           | 2         | 3              |
| Dequeue → 102 | 104           | 103      | 1           | 2         | 1              |
| Dequeue → 103 | 104           | Empty    | 1           | 2         | 1              |
| Dequeue → 104 | Empty         | Empty    | 3           | 0         | 1              |
| **Total**     |               |          | **16**      |           | **16**         |

The first dequeue is seven times as expensive in the selected cost model as a dequeue that does not trigger a transfer.

Yet each dequeue has an amortized cost of one.

## **6.4 Binary-counter trace**

Start with a four-bit counter at zero.

| Increment | Binary after | Actual bit flips | Set bits after | Amortized cost |
| --------- | ------------ | ---------------- | -------------- | -------------- |
| 0         | 0000         | 0                | 0              | —              |
| 1         | 0001         | 1                | 1              | 2              |
| 2         | 0010         | 2                | 1              | 2              |
| 3         | 0011         | 1                | 2              | 2              |
| 4         | 0100         | 3                | 1              | 2              |
| 5         | 0101         | 1                | 2              | 2              |
| 6         | 0110         | 2                | 2              | 2              |
| 7         | 0111         | 1                | 3              | 2              |
| 8         | 1000         | 4                | 1              | 2              |

Total bit flips:

\\[ 1+2+1+3+1+2+1+4=15 \\]

The worst increment flips four bits, but the mean for these eight increments is:

\\[ 15/8=1.875 \\]

## **6.5 Adversarial input for fixed-increment arrays**

Consider a dynamic array that grows by one slot whenever full.

Appending eight elements produces:

| Append | Existing elements copied |
| ------ | ------------------------ |
| 1      | 0                        |
| 2      | 1                        |
| 3      | 2                        |
| 4      | 3                        |
| 5      | 4                        |
| 6      | 5                        |
| 7      | 6                        |
| 8      | 7                        |

Total copy work:

\\[ 0+1+2+\cdots+7=28 \\]

Total insertion work:

\\[ 8+28=36 \\]

With doubling, eight appends require only seven copies and eight writes:

\\[ 8+7=15 \\]

This gap increases quadratically versus linearly as the number of insertions grows.

## **6.6 Expected hash collisions**

Suppose distinct keys are mapped into \\(b\\) buckets.

For each distinct key pair \\((i,j)\\), define:

\\[ I\_{ij}= \begin{cases} 1 & h(k_i)=h(k_j)\\\ 0 & \text{otherwise} \end{cases} \\]

The total number of colliding unordered pairs is:

\\[ C=\sum\_{i\<j}I\_{ij} \\]

If each distinct pair satisfies:

\\[ P(h(k_i)=h(k_j))=\frac1b \\]

then linearity of expectation gives:

\\[ E[C] = \sum\_{i\<j}\frac1b \\]

Since there are:

\\[ \binom n2=\frac{n(n-1)}2 \\]

distinct pairs:

\\[ \boxed{ E[C]=\frac{n(n-1)}{2b} } \\]

Mutual independence of every collision indicator is not required for this expectation.

### **Numerical example**

For 1,000 distinct synthetic customer IDs and 2,000 buckets:

\\[ E[C] = \frac{1000(999)}{4000} \\]

\\[ E[C]=249.75 \\]

This counts colliding pairs, not necessarily buckets containing collisions, failed insertions or extra comparisons.

For example, three keys in one bucket produce:

\\[ \binom32=3 \\]

colliding pairs.

## **6.7 Expected collisions with nonuniform buckets**

Uniform distribution is an assumption that must be justified.

Suppose bucket probabilities are:

\\[ p_1,p_2,\ldots,p_b \\]

Then, using conditional probability:

\\[ P(h(x)=h(y)) = \sum\_{j=1}^{b} P(h(x)=j) P(h(y)=j\mid h(x)=j) \\]

If placements are independent and follow the same bucket distribution:

\\[ P(\text{collision})=\sum\_{j=1}^{b}p_j^2 \\]

Consider four buckets.

| Distribution            | Bucket probabilities   | Pair collision probability |
| ----------------------- | ---------------------- | -------------------------- |
| Uniform                 | 0.25, 0.25, 0.25, 0.25 | 0.25                       |
| Skewed                  | 0.70, 0.10, 0.10, 0.10 | 0.52                       |
| Completely concentrated | 1, 0, 0, 0             | 1                          |

For 100 keys, there are 4,950 unordered pairs.

01.5K3K4.5K6KUniformSkewedConcentrated

The shape of the input distribution can fundamentally change actual data-structure behavior.

# **07 — Correctness Proofs and Invariants**

## **7.1 Dynamic-array correctness proof**

Define the abstract sequence after \\(n\\) successful insertions:

\\[ A=(a_0,a_1,\ldots,a\_{n-1}) \\]

Representation invariant:

1. Capacity is positive.
2. Count is between zero and capacity.
3. Every logical element is stored at its corresponding array position.
4. Element order is preserved during resizing.

### **Initialization**

An empty array has:

\\[ n=0,\quad M=1 \\]

The representation invariant holds vacuously.

### **Maintenance: append without resizing**

If count is less than capacity, position \\(n\\) is available.

Write the new element at position \\(n\\).

Increment count:

\\[ n'=n+1 \\]

All previously stored elements remain unchanged, so the abstract sequence becomes:

\\[ A'=A\mathbin{\Vert}(x) \\]

The invariant is preserved.

### **Maintenance: append with resizing**

If:

\\[ n=M \\]

allocate new capacity:

\\[ M'=2M \\]

The copy loop invariant is:

\\[ \forall j\<i,\quad \text{newBuffer}[j]=\text{oldBuffer}[j] \\]

Initially, \\(i=0\\), so it holds vacuously.

Each iteration copies the next element and increments \\(i\\).

At termination:

\\[ i=n \\]

Therefore, all \\(n\\) existing elements are preserved.

The insertion is then performed at position \\(n\\).

The new count satisfies:

\\[ n+1\leq2M \\]

because \\(M\geq1\\).

Thus, the representation invariant is preserved.

### **Termination**

The copying loop executes exactly \\(n\\) iterations. All remaining operations are finite.

Subject to successful allocation and representable capacity, append terminates and is correct.

## **7.2 Dynamic-array potential proof**

Define:

\\[ \Phi(n,M)=2n-M+1 \\]

### **Case 1: no resize**

Actual cost:

\\[ c_i=1 \\]

Count increases by one, capacity is unchanged.

\\[ \Delta\Phi = [2(n+1)-M+1]-[2n-M+1] =2 \\]

Therefore:

\\[ \hat c_i=1+2=3 \\]

### **Case 2: resize**

Before insertion:

\\[ n=M \\]

After insertion:

\\[ n'=n+1,\quad M'=2n \\]

Actual cost:

\\[ c_i=n+1 \\]

Potential before:

\\[ \Phi\_{\text{before}}=2n-n+1=n+1 \\]

Potential after:

\\[ \Phi\_{\text{after}} = 2(n+1)-2n+1=3 \\]

Change in potential:

\\[ \Delta\Phi=3-(n+1)=2-n \\]

Therefore:

\\[ \hat c_i=(n+1)+(2-n)=3 \\]

Both cases give:

\\[ \boxed{\hat c_i=3} \\]

The initial potential is zero, and subsequent reachable states have nonnegative potential.

Therefore:

\\[ C(m)\leq3m \\]

This is a deterministic amortized upper bound.

## **7.3 Accounting proof for doubling**

Charge three units for every insertion.

For a prefix of \\(n\\) insertions:

\\[ B_n=3n-C(n) \\]

Since:

\\[ C(n)=n+M-1 \\]

we obtain:

\\[ B_n=2n-M+1 \\]

This is exactly our potential function.

For reachable states:

\\[ M<2n \\]

when \\(n>0\\), so:

\\[ B_n>0 \\]

Initially:

\\[ B_0=0 \\]

The credit balance never becomes negative.

This demonstrates the close relationship between the accounting and potential methods.

## **7.4 Potential proof with expansion and shrinking**

For an array that doubles when full and halves at one-quarter utilization, use the piecewise potential:

\\[ \Phi(n,M)= \begin{cases} 2n-M & n\geq M/2\\\ M/2-n & n\<M/2 \end{cases} \\]

This potential is nonnegative for every valid state.

Use minimum capacity 2, so the initial empty array has:

\\[ \Phi(0,2)=1 \\]

The initial potential contributes one additive unit to the total bound.

### **Growth case**

The old array is full:

\\[ n=M \\]

Potential before:

\\[ \Phi\_{\text{before}}=M \\]

After doubling and inserting:

\\[ n'=M+1,\quad M'=2M \\]

Potential after:

\\[ \Phi\_{\text{after}}=2 \\]

Actual cost:

\\[ c=M+1 \\]

Hence:

\\[ \hat c=(M+1)+(2-M)=3 \\]

### **Shrinking case**

Suppose a removal reduces count to:

\\[ n'=\frac M4 \\]

Before removal, count is:

\\[ n=\frac M4+1 \\]

For the capacities where shrinking is permitted:

\\[ \Phi\_{\text{before}}=\frac M4-1 \\]

After shrinking:

\\[ M'=\frac M2 \\]

\\[ n'=\frac{M'}2 \\]

Therefore:

\\[ \Phi\_{\text{after}}=0 \\]

Counting one removal or clear operation and copying the remaining elements:

\\[ c=1+\frac M4 \\]

Then:

\\[ \begin{aligned} \hat c &=1+\frac M4-\left(\frac M4-1\right)\\\ &=2 \end{aligned} \\]

### **Ordinary operations**

Without resizing, the potential changes by at most two units upward per insertion and one unit upward per removal.

Thus:

- Append amortized cost: at most 3.
- Remove-last amortized cost: at most 2.

For a sequence of \\(a\\) appends and \\(r\\) valid removals:

\\[ \boxed{ C\leq3a+2r+1 } \\]

The additional 1 accounts for initial potential.

## **7.5 Multipop aggregate proof**

Suppose an initially empty stack executes \\(m\\) operations.

Let:

- \\(p\\): successful pushes.
- \\(d\\): total successful pops, including removals by multipop.

A stack element cannot be removed twice without being inserted again.

Therefore:

\\[ d\leq p \\]

Total element-operation cost:

\\[ C=p+d\leq2p\leq2m \\]

Adding constant overhead for each public operation still gives:

\\[ C=\Theta(m) \\]

Therefore, multipop has amortized \\(O(1)\\) time across such sequences.

If multipop must return \\(k\\) removed elements in a new collection, its individual output-materialization cost remains \\(\Theta(k)\\).

## **7.6 Two-stack queue correctness proof**

Define the logical FIFO sequence:

\\[ Q=O\mathbin{\Vert}\operatorname{reverse}(I) \\]

where \\(O\\) and \\(I\\) are the stacks listed from top to bottom.

### **Enqueue**

Pushing \\(x\\) onto incoming changes:

\\[ I'=x\mathbin{\Vert}I \\]

Therefore:

\\[ \operatorname{reverse}(I') = \operatorname{reverse}(I)\mathbin{\Vert}x \\]

The logical queue becomes:

\\[ Q'=Q\mathbin{\Vert}x \\]

Thus enqueue correctly appends to the tail.

### **Dequeue when outgoing is nonempty**

The top of outgoing is the first element in \\(Q\\).

Popping it removes the oldest queued element.

### **Dequeue when outgoing is empty**

Initially:

\\[ Q=\operatorname{reverse}(I) \\]

Transferring every item from incoming to outgoing reverses their order.

After the transfer:

\\[ O'=\operatorname{reverse}(I) \\]

and:

\\[ I'=\varnothing \\]

Therefore:

\\[ Q'=O'\mathbin{\Vert}\operatorname{reverse}(I')=Q \\]

The transfer preserves logical queue order.

The subsequent pop removes the oldest element.

### **Termination**

Each transfer-loop iteration reduces incoming size by one.

Incoming size is a nonnegative integer.

Therefore, the transfer loop terminates.

## **7.7 Two-stack queue potential proof**

Use:

\\[ \Phi(Q)=2|\text{incoming}| \\]

Initially:

\\[ \Phi=0 \\]

### **Enqueue**

\\[ c=1,\quad\Delta\Phi=2 \\]

\\[ \hat c=3 \\]

### **Dequeue without transfer**

\\[ c=1,\quad\Delta\Phi=0 \\]

\\[ \hat c=1 \\]

### **Dequeue with transfer**

Let \\(k\\) be the number of incoming elements.

\\[ c=2k+1 \\]

After transferring, incoming becomes empty:

\\[ \Delta\Phi=-2k \\]

Therefore:

\\[ \hat c=(2k+1)-2k=1 \\]

For \\(e\\) enqueues and \\(d\\) valid dequeues:

\\[ \boxed{ C\leq3e+d } \\]

This proof assumes that individual stack pushes and pops have constant modeled cost. Array resizing inside an alternative stack implementation must be accounted for separately or composed with its own amortized proof.

## **7.8 Binary-counter aggregate proof**

For a \\(b\\)-bit counter initially containing zero, after \\(m\\) increments, bit \\(j\\) has flipped:

\\[ \left\lfloor\frac{m}{2^j}\right\rfloor \\]

times, including when the counter wraps.

Therefore:

\\[ C(m)=\sum\_{j=0}^{b-1} \left\lfloor\frac{m}{2^j}\right\rfloor \\]

Using:

\\[ \left\lfloor x\right\rfloor\leq x \\]

we obtain:

\\[ C(m) \leq m\sum\_{j=0}^{b-1}\frac1{2^j} \\]

The infinite geometric series is:

\\[ \sum\_{j=0}^{\infty}\frac1{2^j}=2 \\]

Hence:

\\[ C(m)<2m \\]

Therefore:

\\[ \boxed{ T\_{\text{increment, amortized}}=\Theta(1) } \\]

## **7.9 Binary-counter potential proof**

Define potential as the number of bits equal to one.

\\[ \Phi(x)=\operatorname{popcount}(x) \\]

For an increment involving \\(t\\) trailing ones, without overflow:

- \\(t\\) ones become zeros.
- One zero becomes one.

Actual cost:

\\[ c=t+1 \\]

Change in potential:

\\[ \Delta\Phi=1-t \\]

Amortized cost:

\\[ \hat c=(t+1)+(1-t)=2 \\]

For a wrapping increment that clears all \\(b\\) bits:

\\[ c=b,\quad\Delta\Phi=-b \\]

\\[ \hat c=0 \\]

The amortized cost never exceeds two bit flips per increment.

## **7.10 Expected hash-table lookup proof**

For separate chaining, suppose \\(n\\) stored keys are distributed among \\(b\\) buckets.

Let \\(L\\) be the chain length encountered by an absent query key \\(q\\).

Define:

\\[ I_i= \mathbf{1}\\{h(k_i)=h(q)\\} \\]

Then:

\\[ L=\sum\_{i=1}^{n}I_i \\]

Under a hash model with collision probability \\(1/b\\) for every distinct key and query pair:

\\[ E[L]=\sum\_{i=1}^{n}\frac1b=\frac nb \\]

Define the load factor:

\\[ \alpha=\frac nb \\]

Therefore, including constant hash and bucket-access work:

\\[ E[T\_{\text{lookup}}]=\Theta(1+\alpha) \\]

If resizing maintains:

\\[ \alpha=O(1) \\]

then expected lookup time is constant under the assumed hash model.

However, if all keys collide:

\\[ L=n \\]

The worst-case lookup cost remains:

\\[ \Theta(n) \\]

Expected constant-time lookup is not an unconditional worst-case guarantee.

# **08 — Time and Space Complexity**

## **8.1 Complexity comparison**

| Structure / operation          | Individual worst case | Amortized or expected bound          | Conditions                                     |
| ------------------------------ | --------------------- | ------------------------------------ | ---------------------------------------------- |
| Dynamic array append           | \\(\Theta(n)\\)       | Amortized \\(\Theta(1)\\)            | Fixed-factor geometric growth                  |
| Dynamic array remove-last      | \\(\Theta(n)\\)       | Amortized \\(\Theta(1)\\)            | Hysteresis shrinking                           |
| Dynamic array indexing         | \\(\Theta(1)\\)       | \\(\Theta(1)\\)                      | Fixed-width indexing model                     |
| Dynamic array middle insertion | \\(\Theta(n)\\)       | \\(\Theta(n)\\) worst-case sequences | Elements must shift                            |
| Fixed-increment array append   | \\(\Theta(n)\\)       | Amortized \\(\Theta(n)\\)            | Constant capacity increment                    |
| Stack multipop                 | \\(\Theta(n)\\)       | Amortized \\(O(1)\\)                 | Initially empty stack; element-operation model |
| Two-stack queue enqueue        | \\(\Theta(1)\\)       | \\(\Theta(1)\\)                      | Constant-time underlying stack primitives      |
| Two-stack queue dequeue        | \\(\Theta(n)\\)       | Amortized \\(\Theta(1)\\)            | Lazy transfer                                  |
| Binary-counter increment       | \\(\Theta(b)\\)       | Amortized \\(\Theta(1)\\)            | Initially zero; bit-flip model                 |
| Hash-chain lookup              | \\(\Theta(n)\\)       | Expected \\(\Theta(1+\alpha)\\)      | Appropriate collision model                    |

## **8.2 Space complexity**

| Representation                    | Persistent storage                                           | Additional temporary storage                |
| --------------------------------- | ------------------------------------------------------------ | ------------------------------------------- |
| Dynamic array                     | \\(\Theta(n+1)\\) under doubling and appropriate utilization | \\(\Theta(n)\\) during resize               |
| Dynamic array without shrinking   | \\(\Theta(M)\\)                                              | Up to \\(\Theta(M)\\) during growth         |
| Two-stack queue with linked nodes | \\(\Theta(n)\\) live nodes                                   | \\(O(1)\\) transfer-local references        |
| Stack multipop                    | \\(\Theta(n)\\) before operation                             | \\(O(1)\\) when discarding items            |
| Binary-counter array              | \\(\Theta(b)\\)                                              | \\(O(1)\\)                                  |
| Separate-chaining hash table      | \\(\Theta(n+b)\\)                                            | Potentially \\(\Theta(n+b)\\) during rehash |

A linked-stack queue may allocate new nodes during transfers, even though its asymptotic live storage remains linear. Garbage collector timing can cause additional transient memory retention.

## **8.3 Why amortized time does not imply bounded latency**

Suppose a synthetic ledger buffer holds:

\\[ n=1,048,576 \\]

elements at full capacity.

The next insertion under doubling performs:

\\[ 1,048,576+1=1,048,577 \\]

modeled element writes.

Amortized insertion work is still bounded by three units.

These two facts can coexist.

For systems with strict individual-request deadlines, the distinction is essential.

Possible alternatives include:

- Preallocation.
- Fixed-capacity ring buffers.
- Segmented storage.
- Incremental migration.
- Bounded queues with backpressure.
- Data structures with stronger per-operation worst-case guarantees.

## **8.4 Computational model limitations**

The derived constants belong to specific cost models.

For a real C# runtime, elapsed time also depends on:

- Size and representation of `T`.
- Array initialization.
- Memory allocation.
- Cache locality.
- Memory bandwidth.
- Pointer chasing.
- JIT compilation.
- Bounds checks.
- Garbage collection.
- Reference write barriers.
- CPU and memory contention.

For example, if memory initialization is charged as one operation per newly allocated slot, a resize from \\(M\\) to \\(2M\\) has an additional cost proportional to \\(2M\\).

The total allocation and initialization work over geometric expansions remains \\(O(n)\\), but the constant-three bound from our copy-and-write model does not include that work.

Likewise, `BigInteger` arithmetic is not generally a constant-time operation in the bit-complexity model.

The mathematical complexity, cost model and physical execution time must remain separate.

# **09 — Implementation from Scratch in C#**

We will implement a standalone operation-sequence simulator containing:

1. Dynamic array with geometric growth.
2. Optional shrinking with hysteresis.
3. Linked-node stack.
4. Two-stack FIFO queue.
5. Stack multipop.
6. Binary counter.
7. Actual and amortized cost instrumentation.
8. Deterministic correctness tests.
9. Exhaustive short-operation-sequence validation.
10. A basic performance measurement harness.

No third-party packages are necessary.

## **9.1 Cost-instrumentation contract**

Each operation records:

```csharp
public readonly record struct Cost(
    long Actual,
    long PotentialBefore,
    long PotentialAfter)
{
    public long Amortized =>
        checked(Actual + PotentialAfter - PotentialBefore);
}
```

For each operation:

\\[ \hat c_i=c_i+\Phi_i-\Phi\_{i-1} \\]

An accumulated cost recorder should satisfy:

\\[ C\_{\text{actual}} = C\_{\text{amortized}} +\Phi\_{\text{initial}} -\Phi\_{\text{current}} \\]

This identity becomes an executable software invariant.

## **9.2 Complete standalone implementation**

The following is a single `Program.cs` targeting .NET 8 or later.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;

// ============================================================
// 1. Cost accounting
// ============================================================

public readonly record struct Cost(
    long Actual,
    long Before,
    long After)
{
    public long Amortized =>
        checked(Actual + After - Before);
}

public sealed class CostMeter
{
    public long InitialPotential { get; }
    public long CurrentPotential { get; private set; }
    public long TotalActual { get; private set; }
    public long TotalAmortized { get; private set; }
    public long MaximumActual { get; private set; }
    public long Operations { get; private set; }

    public CostMeter(long initialPotential)
    {
        InitialPotential = initialPotential;
        CurrentPotential = initialPotential;
    }

    public Cost Record(long actual, long after)
    {
        var cost = new Cost(actual, CurrentPotential, after);

        TotalActual = checked(TotalActual + actual);

        TotalAmortized =
            checked(TotalAmortized + cost.Amortized);

        MaximumActual = Math.Max(MaximumActual, actual);

        Operations = checked(Operations + 1);
        CurrentPotential = after;

        return cost;
    }

    public bool IdentityHolds()
    {
        return TotalActual ==
            checked(
                TotalAmortized
                + InitialPotential
                - CurrentPotential);
    }

    public double MeanActual =>
        Operations == 0
            ? 0
            : (double)TotalActual / Operations;
}

// ============================================================
// 2. Dynamic array
// ============================================================

public sealed class DynamicArray<T>
{
    private T[] _buffer;
    private readonly bool _allowShrink;

    public int Count { get; private set; }

    public int Capacity => _buffer.Length;

    public long CopiedElements { get; private set; }

    public long Resizes { get; private set; }

    public CostMeter Meter { get; }

    public DynamicArray(bool allowShrink = false)
    {
        _allowShrink = allowShrink;

        _buffer = new T[allowShrink ? 2 : 1];

        Meter = new CostMeter(Potential);
    }

    public long Potential
    {
        get
        {
            if (!_allowShrink)
            {
                return 2L * Count - Capacity + 1;
            }

            // Piecewise potential for growth and shrinking.
            return Count >= Capacity / 2
                ? 2L * Count - Capacity
                : Capacity / 2L - Count;
        }
    }

    public T this[int index]
    {
        get
        {
            if ((uint)index >= (uint)Count)
                throw new ArgumentOutOfRangeException(
                    nameof(index));

            return _buffer[index];
        }
    }

    public Cost Add(T value)
    {
        long copies = 0;

        if (Count == Capacity)
        {
            copies = Resize(
                checked(Capacity * 2));
        }

        _buffer[Count] = value;
        Count++;

        return Meter.Record(
            copies + 1,
            Potential);
    }

    public (T Value, Cost Cost) RemoveLast()
    {
        if (!_allowShrink)
            throw new InvalidOperationException(
                "This instance is append-only.");

        if (Count == 0)
            throw new InvalidOperationException(
                "Array is empty.");

        int newCount = Count - 1;
        T result = _buffer[newCount];

        long copies = 0;

        // Allocate first if a shrink is required.
        // An allocation failure leaves the logical array unchanged.
        if (Capacity > 2 &&
            newCount <= Capacity / 4)
        {
            int newCapacity = Capacity / 2;
            var next = new T[newCapacity];

            for (int i = 0; i < newCount; i++)
            {
                next[i] = _buffer[i];
                copies++;
            }

            // Model one logical removal/clear operation.
            _buffer[newCount] = default!;

            _buffer = next;

            CopiedElements =
                checked(CopiedElements + copies);

            Resizes++;
        }
        else
        {
            // Release the removed reference, if T is a reference type.
            _buffer[newCount] = default!;
        }

        Count = newCount;

        var cost = Meter.Record(
            copies + 1,
            Potential);

        return (result, cost);
    }

    private long Resize(int newCapacity)
    {
        var next = new T[newCapacity];

        long copies = 0;

        for (int i = 0; i < Count; i++)
        {
            next[i] = _buffer[i];
            copies++;
        }

        _buffer = next;

        CopiedElements =
            checked(CopiedElements + copies);

        Resizes++;

        return copies;
    }
}

// ============================================================
// 3. Linked stack
// ============================================================

public sealed class LinkedStack<T>
{
    private sealed class Node
    {
        public T Value { get; }

        public Node? Next { get; }

        public Node(T value, Node? next)
        {
            Value = value;
            Next = next;
        }
    }

    private Node? _top;

    public int Count { get; private set; }

    public void Push(T value)
    {
        int nextCount = checked(Count + 1);

        _top = new Node(value, _top);

        Count = nextCount;
    }

    public T Pop()
    {
        if (_top is null)
            throw new InvalidOperationException(
                "Stack is empty.");

        Node node = _top;

        _top = node.Next;
        Count--;

        return node.Value;
    }

    public int MultiPop(int maximum)
    {
        if (maximum < 0)
            throw new ArgumentOutOfRangeException(
                nameof(maximum));

        int removed = 0;

        while (removed < maximum && Count > 0)
        {
            Pop();
            removed++;
        }

        return removed;
    }
}

// ============================================================
// 4. Two-stack FIFO queue
// ============================================================

public sealed class TwoStackQueue<T>
{
    private readonly LinkedStack<T> _incoming = new();
    private readonly LinkedStack<T> _outgoing = new();

    public CostMeter Meter { get; } = new(0);

    public long MovedElements { get; private set; }

    public int Count =>
        checked(_incoming.Count + _outgoing.Count);

    private long Potential =>
        2L * _incoming.Count;

    public Cost Enqueue(T value)
    {
        _ = checked(Count + 1);

        _incoming.Push(value);

        return Meter.Record(1, Potential);
    }

    public (T Value, Cost Cost) Dequeue()
    {
        if (Count == 0)
            throw new InvalidOperationException(
                "Queue is empty.");

        long actual = 0;

        if (_outgoing.Count == 0)
        {
            while (_incoming.Count > 0)
            {
                T value = _incoming.Pop();
                _outgoing.Push(value);

                actual += 2;
                MovedElements++;
            }
        }

        T result = _outgoing.Pop();
        actual++;

        return (
            result,
            Meter.Record(actual, Potential));
    }
}

// ============================================================
// 5. Binary counter
// ============================================================

public sealed class BinaryCounter
{
    private readonly bool[] _bits;

    private int _ones;

    public CostMeter Meter { get; } = new(0);

    public BinaryCounter(int width)
    {
        if (width <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(width));

        _bits = new bool[width];
    }

    public Cost Increment()
    {
        int i = 0;
        long flips = 0;

        while (i < _bits.Length && _bits[i])
        {
            _bits[i] = false;

            _ones--;
            flips++;
            i++;
        }

        if (i < _bits.Length)
        {
            _bits[i] = true;

            _ones++;
            flips++;
        }

        return Meter.Record(flips, _ones);
    }

    public string ReadBits()
    {
        var result = new char[_bits.Length];

        for (int i = 0; i < _bits.Length; i++)
        {
            result[_bits.Length - 1 - i] =
                _bits[i] ? '1' : '0';
        }

        return new string(result);
    }
}

// ============================================================
// 6. Deterministic tests and experiments
// ============================================================

public static class Program
{
    private static void Require(
        bool condition,
        string message)
    {
        if (!condition)
            throw new Exception(
                $"Validation failed: {message}");
    }

    private static void ExpectException<TException>(
        Action action)
        where TException : Exception
    {
        try
        {
            action();
        }
        catch (Exception ex) when (ex is TException)
        {
            return;
        }

        throw new Exception(
            $"Expected {typeof(TException).Name}");
    }

    public static void Main(string[] args)
    {
        TestAppendOnly();
        TestShrinking();
        TestQueue();
        TestMultiPop();
        TestBinaryCounter();

        int validSequences = ExhaustiveValidation(10);

        Console.WriteLine(
            $"All validation checks passed. " +
            $"Valid length-10 sequences: {validSequences}");

        PrintArrayTrace();
        PrintQueueTrace();
        PrintGrowthExperiment();

        if (Array.IndexOf(args, "--bench") >= 0)
            RunBenchmarks();
    }

    private static void TestAppendOnly()
    {
        var array = new DynamicArray<int>();

        for (int i = 0; i < 10_000; i++)
        {
            Cost cost = array.Add(i);

            Require(cost.Amortized == 3,
                "Append amortized cost");

            Require(array.Potential >= 0,
                "Array nonnegative potential");

            Require(array.Meter.IdentityHolds(),
                "Array telescoping identity");

            Require(array.Count <= array.Capacity,
                "Array capacity invariant");

            Require(array[i] == i,
                "Latest element");
        }

        for (int i = 0; i < array.Count; i++)
        {
            Require(array[i] == i,
                "All existing elements preserved");
        }

        Require(array.CopiedElements ==
                array.Capacity - 1L,
            "Exact aggregate copy count");

        ExpectException<ArgumentOutOfRangeException>(
            () => { _ = array[-1]; });

        ExpectException<ArgumentOutOfRangeException>(
            () => { _ = array[array.Count]; });
    }

    private static void TestShrinking()
    {
        var array = new DynamicArray<int>(true);

        for (int i = 0; i < 4096; i++)
        {
            Cost cost = array.Add(i);

            Require(cost.Amortized <= 3,
                "Growing array bound");
        }

        // Repeatedly fill and remove around a threshold.
        // Proper hysteresis prevents resize thrashing.
        for (int i = 0; i < 1000; i++)
        {
            array.Add(999_999);

            var removed = array.RemoveLast();

            Require(removed.Value == 999_999,
                "Remove last value");

            Require(removed.Cost.Amortized <= 2,
                "Ordinary removal bound");
        }

        for (int i = 4095; i >= 0; i--)
        {
            var removed = array.RemoveLast();

            Require(removed.Value == i,
                "LIFO removal order");

            Require(removed.Cost.Amortized <= 2,
                "Shrinking removal bound");

            Require(array.Potential >= 0,
                "Shrinking potential");

            Require(array.Meter.IdentityHolds(),
                "Shrinking telescoping identity");
        }

        Require(array.Capacity == 2,
            "Minimum capacity");

        ExpectException<InvalidOperationException>(
            () => { array.RemoveLast(); });
    }

    private static void TestQueue()
    {
        var queue = new TwoStackQueue<int>();

        for (int i = 0; i < 1000; i++)
        {
            Cost cost = queue.Enqueue(i);

            Require(cost.Amortized == 3,
                "Queue enqueue amortized cost");
        }

        for (int i = 0; i < 1000; i++)
        {
            var result = queue.Dequeue();

            Require(result.Value == i,
                "FIFO order");

            Require(result.Cost.Amortized == 1,
                "Queue dequeue amortized cost");
        }

        Require(queue.Meter.TotalActual == 4000,
            "Complete queue actual cost");

        Require(queue.MovedElements == 1000,
            "Every element transferred once");

        Require(queue.Meter.IdentityHolds(),
            "Queue telescoping identity");

        ExpectException<InvalidOperationException>(
            () => { queue.Dequeue(); });
    }

    private static void TestMultiPop()
    {
        var stack = new LinkedStack<int>();

        for (int i = 0; i < 5; i++)
            stack.Push(i);

        Require(stack.MultiPop(0) == 0,
            "Zero multipop");

        Require(stack.MultiPop(4) == 4,
            "Four removals");

        Require(stack.MultiPop(10) == 1,
            "Multipop limited by stack count");

        Require(stack.Count == 0,
            "Empty stack");

        ExpectException<ArgumentOutOfRangeException>(
            () => { stack.MultiPop(-1); });
    }

    private static void TestBinaryCounter()
    {
        var counter = new BinaryCounter(8);

        const int increments = 1000;

        for (int i = 1; i <= increments; i++)
        {
            Cost cost = counter.Increment();

            string expected =
                Convert.ToString(i % 256, 2)
                    .PadLeft(8, '0');

            Require(counter.ReadBits() == expected,
                "Binary value and wraparound");

            Require(cost.Amortized <= 2,
                "Binary increment amortized bound");

            Require(counter.Meter.IdentityHolds(),
                "Binary telescoping identity");
        }

        long expectedFlips = 0;

        for (int bit = 0; bit < 8; bit++)
            expectedFlips += increments >> bit;

        Require(counter.Meter.TotalActual ==
                expectedFlips,
            "Exact bit-flip count");
    }

    // Enumerates both enqueue/dequeue and add/remove sequences.
    // Each bit represents one operation choice.
    private static int ExhaustiveValidation(int length)
    {
        if (length < 0 || length > 16)
            throw new ArgumentOutOfRangeException(
                nameof(length));

        int validSequences = 0;

        for (int mask = 0; mask < (1 << length); mask++)
        {
            var queue = new TwoStackQueue<int>();

            var referenceQueue = new Queue<int>();

            var array = new DynamicArray<int>(true);

            var referenceList = new List<int>();

            bool valid = true;

            for (int i = 0; i < length; i++)
            {
                bool insert =
                    (mask & (1 << i)) != 0;

                if (insert)
                {
                    var a = array.Add(i);
                    var q = queue.Enqueue(i);

                    referenceList.Add(i);
                    referenceQueue.Enqueue(i);

                    Require(a.Amortized <= 3,
                        "Exhaustive array insertion bound");

                    Require(q.Amortized == 3,
                        "Exhaustive queue insertion bound");
                }
                else
                {
                    if (referenceQueue.Count == 0)
                    {
                        valid = false;
                        break;
                    }

                    var q = queue.Dequeue();

                    Require(
                        q.Value == referenceQueue.Dequeue(),
                        "Exhaustive FIFO correctness");

                    int last = referenceList.Count - 1;

                    var a = array.RemoveLast();

                    Require(a.Value == referenceList[last],
                        "Exhaustive remove-last correctness");

                    referenceList.RemoveAt(last);

                    Require(a.Cost.Amortized <= 2,
                        "Exhaustive array removal bound");

                    Require(q.Cost.Amortized == 1,
                        "Exhaustive queue removal bound");
                }

                Require(queue.Count ==
                        referenceQueue.Count,
                    "Queue count");

                Require(array.Count ==
                        referenceList.Count,
                    "Array count");

                for (int j = 0; j < array.Count; j++)
                {
                    Require(array[j] == referenceList[j],
                        "Array logical contents");
                }

                Require(queue.Meter.IdentityHolds(),
                    "Queue aggregate identity");

                Require(array.Meter.IdentityHolds(),
                    "Array aggregate identity");
            }

            if (valid)
                validSequences++;
        }

        return validSequences;
    }

    private static void PrintArrayTrace()
    {
        var array = new DynamicArray<int>();

        Console.WriteLine(
            "\nAppend  Count  Capacity  Actual  Phi  Amortized");

        for (int i = 1; i <= 9; i++)
        {
            Cost c = array.Add(i);

            Console.WriteLine(
                $"{i,6} {array.Count,6} " +
                $"{array.Capacity,9} {c.Actual,7} " +
                $"{c.After,4} {c.Amortized,10}");
        }
    }

    private static void PrintQueueTrace()
    {
        var queue = new TwoStackQueue<int>();

        for (int i = 101; i <= 103; i++)
            queue.Enqueue(i);

        var first = queue.Dequeue();

        Console.WriteLine(
            $"\nFirst dequeue = {first.Value}; " +
            $"actual={first.Cost.Actual}; " +
            $"amortized={first.Cost.Amortized}");

        queue.Enqueue(104);

        while (queue.Count > 0)
        {
            var item = queue.Dequeue();

            Console.WriteLine(
                $"Dequeue={item.Value}, " +
                $"actual={item.Cost.Actual}, " +
                $"amortized={item.Cost.Amortized}");
        }

        Console.WriteLine(
            $"Queue total actual=" +
            $"{queue.Meter.TotalActual}");
    }

    private static void PrintGrowthExperiment()
    {
        Console.WriteLine(
            "\nN,Capacity,Copies,Actual,Mean,Worst");

        foreach (int n in new[]
                 {
                     1024, 1025,
                     4096, 4097,
                     65536, 65537
                 })
        {
            var array = new DynamicArray<int>();

            for (int i = 0; i < n; i++)
                array.Add(i);

            Console.WriteLine(
                $"{n},{array.Capacity}," +
                $"{array.CopiedElements}," +
                $"{array.Meter.TotalActual}," +
                $"{array.Meter.MeanActual:F6}," +
                $"{array.Meter.MaximumActual}");
        }
    }

    // ========================================================
    // 7. Reproducible benchmark harness
    // ========================================================

    private static void RunBenchmarks()
    {
        Console.WriteLine(
            RuntimeInformation.FrameworkDescription);

        Console.WriteLine(
            RuntimeInformation.OSDescription);

        Console.WriteLine(
            $"Architecture: " +
            $"{RuntimeInformation.ProcessArchitecture}");

        Console.WriteLine(
            $"Logical processors: " +
            $"{Environment.ProcessorCount}");

        Console.WriteLine(
            $"Stopwatch frequency: " +
            $"{Stopwatch.Frequency}");

        Console.WriteLine(
            $"Server GC: " +
            $"{System.Runtime.GCSettings.IsServerGC}");

        foreach (int n in new[]
                 { 10_000, 100_000, 1_000_000 })
        {
            Benchmark(
                $"InstrumentedDynamicArray n={n}",
                n,
                () =>
                {
                    var data = new DynamicArray<int>();

                    for (int i = 0; i < n; i++)
                        data.Add(i);

                    return (long)data.Count + data[n - 1];
                });

            Benchmark(
                $"List default capacity n={n}",
                n,
                () =>
                {
                    var data = new List<int>();

                    for (int i = 0; i < n; i++)
                        data.Add(i);

                    return (long)data.Count + data[n - 1];
                });

            Benchmark(
                $"List preallocated n={n}",
                n,
                () =>
                {
                    var data = new List<int>(n);

                    for (int i = 0; i < n; i++)
                        data.Add(i);

                    return (long)data.Count + data[n - 1];
                });

            Benchmark(
                $"TwoStackQueue burst n={n}",
                2L * n,
                () =>
                {
                    var queue = new TwoStackQueue<int>();

                    for (int i = 0; i < n; i++)
                        queue.Enqueue(i);

                    long checksum = 0;

                    for (int i = 0; i < n; i++)
                        checksum += queue.Dequeue().Value;

                    return checksum;
                });

            Benchmark(
                $"Queue<T> burst n={n}",
                2L * n,
                () =>
                {
                    var queue = new Queue<int>();

                    for (int i = 0; i < n; i++)
                        queue.Enqueue(i);

                    long checksum = 0;

                    for (int i = 0; i < n; i++)
                        checksum += queue.Dequeue();

                    return checksum;
                });
        }
    }

    private static void Benchmark(
        string name,
        long operationCount,
        Func<long> workload)
    {
        const int warmups = 3;
        const int repetitions = 7;

        long checksum = 0;

        for (int i = 0; i < warmups; i++)
            checksum = workload();

        var milliseconds = new double[repetitions];

        var allocated = new long[repetitions];

        for (int i = 0; i < repetitions; i++)
        {
            long bytesBefore =
                GC.GetAllocatedBytesForCurrentThread();

            long start = Stopwatch.GetTimestamp();

            checksum = workload();

            long end = Stopwatch.GetTimestamp();

            long bytesAfter =
                GC.GetAllocatedBytesForCurrentThread();

            milliseconds[i] =
                (end - start) * 1000.0
                / Stopwatch.Frequency;

            allocated[i] = bytesAfter - bytesBefore;
        }

        Console.WriteLine($"\n{name}");

        Console.WriteLine(
            "Raw ms: " +
            string.Join(", ", milliseconds));

        Console.WriteLine(
            "Raw allocated bytes: " +
            string.Join(", ", allocated));

        var sortedTime = (double[])milliseconds.Clone();

        var sortedAlloc = (long[])allocated.Clone();

        Array.Sort(sortedTime);
        Array.Sort(sortedAlloc);

        double medianMs =
            sortedTime[repetitions / 2];

        Console.WriteLine(
            $"Median ms: {medianMs:F6}");

        Console.WriteLine(
            $"Median ns/operation: " +
            $"{medianMs * 1_000_000 / operationCount:F3}");

        Console.WriteLine(
            $"Median allocated bytes: " +
            $"{sortedAlloc[repetitions / 2]}");

        Console.WriteLine(
            $"Checksum: {checksum}");
    }
}
```

## **9.3 Running the implementation**

Create an independent console application:

```bash
dotnet new console -n AmortizedAnalysis
cd AmortizedAnalysis
```

Replace `Program.cs` with the complete implementation.

Build and run:

```bash
dotnet build -c Release
dotnet run -c Release
```

Run benchmarks:

```bash
dotnet run -c Release -- --bench
```

No previous lesson files are necessary.

## **9.4 Expected deterministic output**

For the nine-element array trace:

```plaintext
Append  Count  Capacity  Actual  Phi  Amortized
     1      1         1       1    2          3
     2      2         2       2    3          3
     3      3         4       3    3          3
     4      4         4       1    5          3
     5      5         8       5    3          3
     6      6         8       1    5          3
     7      7         8       1    7          3
     8      8         8       1    9          3
     9      9        16       9    3          3
```

For the queue:

```plaintext
First dequeue = 101; actual=7; amortized=1
Dequeue=102, actual=1, amortized=1
Dequeue=103, actual=1, amortized=1
Dequeue=104, actual=3, amortized=1
Queue total actual=16
```

These outputs are derived from the implementation and mathematical traces; they are not captured execution logs.

## **9.5 Software validation strategy**

| Validation                            | Expected invariant                        |
| ------------------------------------- | ----------------------------------------- |
| 10,000 append operations              | All indexed values preserved              |
| Array growth                          | Each append has amortized cost 3          |
| Alternating add/remove                | No repeated reversal of growth and shrink |
| Shrinking                             | Minimum capacity maintained               |
| 1,000 enqueues and dequeues           | FIFO order preserved                      |
| Queue transfer                        | Every element transferred exactly once    |
| Queue underflow                       | Explicit exception                        |
| Binary counter                        | Correct modulo-256 behavior               |
| Multipop                              | No removal beyond available items         |
| Exhaustive binary operation sequences | Reference collections agree               |
| Every recorded sequence               | Telescoping identity holds                |

For exhaustive sequences of length 10, there are:

\\[ 2^{10}=1024 \\]

possible operation-choice strings before filtering underflows.

The number whose prefixes never remove from an empty collection is:

\\[ \binom{10}{5}=252 \\]

Therefore, the expected count of complete valid sequences is 252.

This validates software behavior against reference implementations; it does not constitute a mathematical proof for unbounded input lengths.

## **9.6 Implementation limitations**

The examples are intentionally designed for education:

- They are not thread-safe.
- They do not implement collection interfaces or enumerators.
- They do not provide transactional or strongly exception-safe semantics for all failures. In particular, allocation failure during linked-stack queue transfer can leave a transfer partially completed.
- Linked stack allocation and garbage collection are excluded from the primitive stack-operation cost model.
- The counters add overhead and can affect benchmark comparisons.
- Doubling uses checked integer arithmetic; it does not implement the full maximum-array-length policy of the production .NET collections.

The environment was checked for the .NET SDK, C# compiler and Mono runtime. None was available. The C# source is therefore **implemented but not executed**, and no compilation success or benchmark timings are claimed.

# **10 — Standalone C# Probability and Expected-Cost Simulator**

As requested, this section replaces the previous Python implementation section with a second standalone C# implementation.

The purpose is to distinguish three techniques:

1. **Exact mathematical derivation.**
2. **Exhaustive enumeration of a finite sample space.**
3. **Seeded Monte Carlo simulation.**

They provide different kinds of evidence.

## **10.1 Exact versus simulated probability**

Suppose three distinct keys are distributed independently and uniformly across four buckets.

There are:

\\[ 4^3=64 \\]

equally likely placements.

Let \\(C\\) count colliding unordered pairs.

Possible values of \\(C\\) are:

- 0: all three keys occupy different buckets.
- 1: exactly two keys share a bucket.
- 3: all three keys occupy the same bucket.

A collision count of exactly two is impossible for three keys, because equality of bucket indices is transitive.

### **Exact distribution**

All distinct:

\\[ 4\cdot3\cdot2=24 \\]

Exactly one pair:

\\[ 3\cdot4\cdot3=36 \\]

All three together:

\\[ 4 \\]

| Collision pairs | Placements | Probability |
| --------------- | ---------- | ----------- |
| 0               | 24         | \\(3/8\\)   |
| 1               | 36         | \\(9/16\\)  |
| 3               | 4          | \\(1/16\\)  |

0%15%30%45%60%0123

Expected number of colliding pairs:

\\[ E[C] = 0\left(\frac38\right) + 1\left(\frac9{16}\right) + 3\left(\frac1{16}\right) \\]

\\[ E[C]=\frac34 \\]

Second moment:

\\[ E[C^2] = \frac9{16}+\frac9{16} = \frac98 \\]

Variance:

\\[ \operatorname{Var}(C) = \frac98-\left(\frac34\right)^2 = \frac9{16} \\]

Probability of at least one collision:

\\[ P(C\geq1)=\frac58 \\]

Notice the distinction between the expected number of collisions, \\(0.75\\), and the probability of at least one collision, \\(0.625\\).

## **10.2 Exact rational arithmetic in C#**

Using floating-point arithmetic for exact mathematical probabilities introduces rounding.

For finite rational sample spaces, we can use:

```plaintext
Rational
├── BigInteger Numerator
└── BigInteger Denominator
```

For example:

\\[ \frac{36}{64}=\frac9{16} \\]

A rational-number representation can preserve this equality exactly.

## **10.3 Complete independent probability implementation**

Create a separate console application for this program. It does not depend on Section 09.

```csharp
using System;
using System.Collections.Generic;
using System.Numerics;

public readonly struct Rational
{
    public BigInteger Numerator { get; }

    public BigInteger Denominator { get; }

    public Rational(
        BigInteger numerator,
        BigInteger denominator)
    {
        if (denominator.IsZero)
            throw new DivideByZeroException();

        if (denominator.Sign < 0)
        {
            numerator = -numerator;
            denominator = -denominator;
        }

        BigInteger gcd =
            BigInteger.GreatestCommonDivisor(
                BigInteger.Abs(numerator),
                denominator);

        Numerator = numerator / gcd;

        Denominator = denominator / gcd;
    }

    public static Rational operator +(
        Rational a,
        Rational b)
    {
        return new Rational(
            a.Numerator * b.Denominator
            + b.Numerator * a.Denominator,
            a.Denominator * b.Denominator);
    }

    public static Rational operator -(
        Rational a,
        Rational b)
    {
        return new Rational(
            a.Numerator * b.Denominator
            - b.Numerator * a.Denominator,
            a.Denominator * b.Denominator);
    }

    public static Rational operator *(
        Rational a,
        Rational b)
    {
        return new Rational(
            a.Numerator * b.Numerator,
            a.Denominator * b.Denominator);
    }

    public static Rational operator /(
        Rational a,
        Rational b)
    {
        return new Rational(
            a.Numerator * b.Denominator,
            a.Denominator * b.Numerator);
    }

    public double ToDouble()
    {
        return (double)Numerator /
            (double)Denominator;
    }

    public override string ToString() =>
        Denominator == BigInteger.One
            ? Numerator.ToString()
            : $"{Numerator}/{Denominator}";
}

public sealed class SampleStatistics
{
    public long Count { get; private set; }

    public double Mean { get; private set; }

    private double _m2;

    // Welford's online variance recurrence.
    public void Add(double value)
    {
        Count++;

        double delta = value - Mean;

        Mean += delta / Count;

        double delta2 = value - Mean;

        _m2 += delta * delta2;
    }

    public double SampleVariance =>
        Count > 1
            ? _m2 / (Count - 1)
            : double.NaN;

    public double StandardError =>
        Count > 1
            ? Math.Sqrt(SampleVariance / Count)
            : double.NaN;
}

public static class Program
{
    public static void Main()
    {
        ExactCollisionExperiment();
        ConditionalProbabilityExperiment();

        ExactWaitingExperiment();

        SimulateCollisions(
            trials: 100_000,
            seed: 15015);

        SimulateWaiting(
            trials: 100_000,
            seed: 15016);

        SimulateGeometric(
            trials: 100_000,
            seed: 15017);
    }

    private static void Require(
        bool condition,
        string message)
    {
        if (!condition)
            throw new Exception(message);
    }

    // Three distinct keys placed into four buckets.
    private static int CountPairs(int a, int b, int c)
    {
        int result = 0;

        if (a == b) result++;
        if (a == c) result++;
        if (b == c) result++;

        return result;
    }

    private static void ExactCollisionExperiment()
    {
        const int buckets = 4;

        long outcomes = 0;
        long sum = 0;
        long sumSquared = 0;
        long positive = 0;

        long[] histogram = new long[4];

        for (int a = 0; a < buckets; a++)
        for (int b = 0; b < buckets; b++)
        for (int c = 0; c < buckets; c++)
        {
            int collisions = CountPairs(a, b, c);

            histogram[collisions]++;

            outcomes++;

            sum += collisions;

            sumSquared += collisions * collisions;

            if (collisions > 0)
                positive++;
        }

        var mean = new Rational(sum, outcomes);

        var secondMoment =
            new Rational(sumSquared, outcomes);

        var variance =
            secondMoment - mean * mean;

        var any =
            new Rational(positive, outcomes);

        Require(outcomes == 64,
            "Sample-space size");

        Require(histogram[0] == 24 &&
                histogram[1] == 36 &&
                histogram[2] == 0 &&
                histogram[3] == 4,
            "Exact histogram");

        Require(mean.Numerator == 3 &&
                mean.Denominator == 4,
            "Exact mean");

        Require(variance.Numerator == 9 &&
                variance.Denominator == 16,
            "Exact variance");

        Require(any.Numerator == 5 &&
                any.Denominator == 8,
            "Exact collision probability");

        Console.WriteLine("EXACT COLLISIONS");

        for (int i = 0; i < histogram.Length; i++)
        {
            Console.WriteLine(
                $"C={i}: " +
                $"{histogram[i]}/{outcomes}");
        }

        Console.WriteLine($"Mean = {mean}");

        Console.WriteLine($"Variance = {variance}");

        Console.WriteLine(
            $"P(at least one) = {any}");
    }

    private static void ConditionalProbabilityExperiment()
    {
        var standard =
            new Rational(9, 10);

        var priority =
            new Rational(1, 10);

        var retryGivenStandard =
            new Rational(1, 100);

        var retryGivenPriority =
            new Rational(5, 100);

        var retry =
            standard * retryGivenStandard
            + priority * retryGivenPriority;

        var priorityGivenRetry =
            (priority * retryGivenPriority) / retry;

        Require(retry.Numerator == 7 &&
                retry.Denominator == 500,
            "Total probability");

        Require(priorityGivenRetry.Numerator == 5 &&
                priorityGivenRetry.Denominator == 14,
            "Bayes calculation");

        Console.WriteLine("\nCONDITIONAL PROBABILITY");

        Console.WriteLine(
            $"P(retry) = {retry}");

        Console.WriteLine(
            $"P(priority | retry) = " +
            $"{priorityGivenRetry}");
    }

    // Eight transactions arrive simultaneously.
    // A randomly selected transaction has a uniformly
    // random FIFO position from 0 to 7.
    // Each predecessor requires 2 abstract time units.
    private static void ExactWaitingExperiment()
    {
        const int batchSize = 8;
        const int serviceTime = 2;

        long sum = 0;
        long sumSquared = 0;

        for (int position = 0;
             position < batchSize;
             position++)
        {
            long waiting = position * serviceTime;

            sum += waiting;

            sumSquared += waiting * waiting;
        }

        var mean = new Rational(sum, batchSize);

        var variance =
            new Rational(sumSquared, batchSize)
            - mean * mean;

        Require(mean.Numerator == 7 &&
                mean.Denominator == 1,
            "Queue waiting expectation");

        Require(variance.Numerator == 21 &&
                variance.Denominator == 1,
            "Queue waiting variance");

        Console.WriteLine("\nEXACT FIFO WAITING");

        Console.WriteLine($"Mean = {mean}");

        Console.WriteLine(
            $"Variance = {variance}");
    }

    private static void SimulateCollisions(
        int trials,
        int seed)
    {
        var random = new Random(seed);

        var stats = new SampleStatistics();

        long anyCollision = 0;

        for (int i = 0; i < trials; i++)
        {
            int collisions = CountPairs(
                random.Next(4),
                random.Next(4),
                random.Next(4));

            stats.Add(collisions);

            if (collisions > 0)
                anyCollision++;
        }

        Report(
            "Collision pairs",
            stats,
            exactMean: 0.75,
            seed);

        Console.WriteLine(
            $"P(at least one): " +
            $"{(double)anyCollision / trials:F6}");

        Console.WriteLine(
            "Exact P(at least one): 0.625");
    }

    private static void SimulateWaiting(
        int trials,
        int seed)
    {
        var random = new Random(seed);

        var stats = new SampleStatistics();

        for (int i = 0; i < trials; i++)
        {
            int position = random.Next(8);

            double waiting = position * 2;

            stats.Add(waiting);
        }

        Report(
            "FIFO waiting",
            stats,
            exactMean: 7,
            seed);
    }

    private static void SimulateGeometric(
        int trials,
        int seed)
    {
        var random = new Random(seed);

        var stats = new SampleStatistics();

        const double successProbability = 0.8;

        for (int i = 0; i < trials; i++)
        {
            long attempts = 1;

            while (random.NextDouble() >=
                   successProbability)
            {
                attempts = checked(attempts + 1);
            }

            stats.Add(attempts);
        }

        Report(
            "Attempts until success",
            stats,
            exactMean: 1.25,
            seed);
    }

    private static void Report(
        string name,
        SampleStatistics stats,
        double exactMean,
        int seed)
    {
        double margin =
            1.96 * stats.StandardError;

        Console.WriteLine($"\nSIMULATION: {name}");

        Console.WriteLine($"Seed: {seed}");

        Console.WriteLine(
            $"Trials: {stats.Count}");

        Console.WriteLine(
            $"Estimated mean: {stats.Mean:F6}");

        Console.WriteLine(
            $"Exact mean: {exactMean:F6}");

        Console.WriteLine(
            $"Sample variance: " +
            $"{stats.SampleVariance:F6}");

        Console.WriteLine(
            $"Mean absolute error: " +
            $"{Math.Abs(stats.Mean - exactMean):F6}");

        Console.WriteLine(
            $"Estimated standard error: " +
            $"{stats.StandardError:F6}");

        Console.WriteLine(
            $"Approximate 95% normal interval: " +
            $"[{stats.Mean - margin:F6}, " +
            $"{stats.Mean + margin:F6}]");
    }
}
```

Run it using:

```bash
dotnet new console -n ExpectedAnalysis
cd ExpectedAnalysis
```

Replace `Program.cs` and run:

```bash
dotnet run -c Release
```

The `Rational` type is deliberately minimal. Its default zero-initialized struct state is not a valid rational number; the example always constructs rational values explicitly. Its `ToDouble()` method is intended for the small rational values used here, not for robust conversion of arbitrarily huge numerators and denominators.

## **10.4 Analytically expected exact output**

```plaintext
EXACT COLLISIONS
C=0: 24/64
C=1: 36/64
C=2: 0/64
C=3: 4/64
Mean = 3/4
Variance = 9/16
P(at least one) = 5/8

CONDITIONAL PROBABILITY
P(retry) = 7/500
P(priority | retry) = 5/14

EXACT FIFO WAITING
Mean = 7
Variance = 21
```

The Monte Carlo output is intentionally not fabricated.

When executed, the simulator will report its estimated means, variances and uncertainty.

## **10.5 Welford's online variance algorithm**

Computing variance directly from:

\\[ E[X^2]-E[X]^2 \\]

can suffer numerical cancellation when values are large and close together.

Welford's recurrence maintains the running mean and sum of squared deviations.

For the next observation \\(x_k\\):

\\[ \delta=x_k-\mu\_{k-1} \\]

\\[ \mu_k=\mu\_{k-1}+\frac{\delta}{k} \\]

\\[ M\_{2,k} = M\_{2,k-1}+ \delta(x_k-\mu_k) \\]

The sample variance is:

\\[ s^2=\frac{M\_{2,k}}{k-1} \\]

The simulator therefore needs only constant additional storage for numerical statistics.

## **10.6 Understanding simulation uncertainty**

If the trials are independent and have finite variance, the standard error of the sample mean is:

\\[ SE=\frac{s}{\sqrt{N}} \\]

An approximate large-sample normal interval is:

\\[ \bar x\pm1.96SE \\]

For 100,000 trials, the theoretical standard errors under our idealized models are:

| Experiment         | Exact mean | Exact variance | Theoretical standard error |
| ------------------ | ---------- | -------------- | -------------------------- |
| Collision pairs    | 0.75       | 0.5625         | 0.002372                   |
| FIFO waiting       | 7          | 21             | 0.014491                   |
| Geometric attempts | 1.25       | 0.3125         | 0.001768                   |

These are calculated uncertainty estimates, not measured simulation results.

A seeded pseudorandom experiment is deterministic within its reproducible runtime setup. Exact random sequences should not be assumed to remain identical across every runtime version.

A simulation provides empirical evidence; it is not a substitute for the exact probability proof.

# **11 — Standard Library and Source-Code Investigation**

## **11.1 C# collection implementations**

.NET provides optimized collection implementations that use many of the concepts discussed in this lesson.

| .NET collection           | Internal representation                 | Relevant performance behavior                                |
| ------------------------- | --------------------------------------- | ------------------------------------------------------------ |
| `List<T>`                 | Resizable array                         | Occasional expensive capacity growth                         |
| `Stack<T>`                | Resizable array                         | Occasional expensive push                                    |
| `Queue<T>`                | Resizable circular array                | Occasional expensive enqueue                                 |
| `Dictionary<TKey,TValue>` | Hash-based buckets and entries          | Collision handling and resizing                              |
| `LinkedList<T>`           | Doubly linked nodes                     | Node allocations, no bulk array resizing                     |
| `ConcurrentQueue<T>`      | Concurrent queue with segmented storage | Concurrency-specific allocation and synchronization behavior |

The educational implementations in Section 09 are not intended to replace the production .NET collections.

## **11.2 Investigating&#x20;**`List<T>.Add`

The official Microsoft documentation establishes two distinct cases:

- If existing capacity is sufficient, insertion is \\(O(1)\\).
- If expansion is needed, insertion is \\(O(n)\\) because existing elements must be copied.&#x20;

  [image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

  Microsoft Learn



The public API therefore exposes behavior consistent with amortized dynamic-array analysis.

```csharp
var list = new List<int>();

for (int i = 0; i < 20; i++)
{
    int oldCapacity = list.Capacity;

    list.Add(i);

    Console.WriteLine(
        $"Count={list.Count}, " +
        $"Capacity={list.Capacity}, " +
        $"Resized={oldCapacity != list.Capacity}");
}
```

This program observes capacity changes without inspecting private implementation fields.

## **11.3 Runtime source investigation**

The retrieved .NET runtime `main` branch source for `List<T>` exposes a capacity-growth helper that generally doubles the previous capacity, uses a default initial capacity for an empty buffer, and accounts for requested capacity and maximum array length.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



Its logical behavior can be represented by the following pseudocode:

```plaintext
ComputeCapacity(required):

    IF existing capacity is zero THEN
        candidate = default initial capacity
    ELSE
        candidate = twice existing capacity

    Handle maximum array length

    Ensure candidate is at least required capacity

    RETURN candidate
```

The production policy is more sophisticated than our educational implementation.

In particular, it must handle:

- Initially empty storage.
- Bulk insertion.
- Maximum array lengths.
- Integer overflow.
- Allocations larger than the ordinary growth factor.
- Runtime-specific optimizations.

### **Relevant source files**

The following links target the .NET 8.0.0 release for reproducible investigation.

| Collection                | Pinned source                                                                                                                                                           |
| ------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `List<T>`                 | [List.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs?utm_source=chatgpt.com)             |
| `Dictionary<TKey,TValue>` | [Dictionary.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/Dictionary.cs?utm_source=chatgpt.com) |
| `Queue<T>`                | [Queue.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Collections/src/System/Collections/Generic/Queue.cs?utm_source=chatgpt.com)               |
| `Stack<T>`                | [Stack.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Collections/src/System/Collections/Generic/Stack.cs?utm_source=chatgpt.com)               |

**Source investigation status:** the accessible `List<T>` main-branch source excerpt and official API documentation were inspected. The pinned .NET 8 source pages could not be retrieved directly during this lesson. The links are provided for further investigation, not as evidence of a completed release-level source audit.

## **11.4 Investigating&#x20;**`Queue<T>`

Our queue implementation uses two stacks to demonstrate amortized analysis.

The production `Queue<T>` instead uses a resizable circular array.

```plaintext
Capacity = 8
Head = 5
Tail = 2
Count = 5

Index:    0    1    2    3    4    5    6    7
        ┌────┬────┬────┬────┬────┬────┬────┬────┐
        │ D  │ E  │    │    │    │ A  │ B  │ C  │
        └────┴────┴────┴────┴────┴────┴────┴────┘
                   ▲              ▲
                  Tail           Head
```

Logical FIFO order:

```plaintext
A → B → C → D → E
```

A circular array avoids moving all remaining elements after every dequeue.

Microsoft documents that enqueue is constant-time when sufficient storage exists and becomes linear-time when the internal array requires reallocation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **Two-stack queue versus circular queue**

| Property            | Two-stack linked queue             | Resizable circular queue       |
| ------------------- | ---------------------------------- | ------------------------------ |
| Enqueue             | Constant primitive work            | Usually constant               |
| Dequeue             | May transfer all incoming elements | Constant primitive work        |
| Expensive operation | Dequeue transfer                   | Array expansion                |
| Memory locality     | Lower due to linked nodes          | Higher due to contiguous slots |
| Allocation pattern  | Individual nodes                   | Occasional arrays              |
| FIFO semantics      | Yes                                | Yes                            |
| Typical use         | Learning and specialized designs   | General-purpose collections    |

Detailed queue implementations will be studied again in the data-structure phases.

## **11.5 Investigating&#x20;**`Stack<T>`

.NET's generic `Stack<T>` uses an array-backed representation.

According to the official documentation, pushing an element is constant-time while capacity remains available and linear-time when new backing storage is required.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Our linked-stack implementation avoids bulk resizing so the two-stack queue proof can isolate the transfer cost.

However, linked nodes introduce their own costs:

- Per-node allocation.
- References between nodes.
- Reduced locality.
- Garbage collection pressure.

Theoretical constant-time operations do not imply identical practical performance.

## **11.6 Capacity reservation**

One of the simplest engineering optimizations is to reserve capacity when the approximate workload size is known.

```csharp
const int transactionCount = 1_000_000;

var transactions =
    new List<long>(transactionCount);

for (long i = 0; i < transactionCount; i++)
{
    transactions.Add(i);
}
```

This avoids capacity growth during these insertions, provided the count does not exceed the reserved capacity.

Other relevant APIs include:

```csharp
list.EnsureCapacity(100_000);

dictionary.EnsureCapacity(100_000);

queue.EnsureCapacity(100_000);

stack.EnsureCapacity(100_000);
```

Capacity reservation trades a potentially larger initial allocation for fewer unpredictable future allocations.

It does not eliminate the cost of allocating and initializing the reserved storage.

## **11.7 Nested amortized costs**

Suppose we implement the two-stack queue using two dynamic-array stacks rather than linked nodes.

We now have two separate sources of expensive operations:

1. Queue transfer.
2. Stack capacity expansion.

Let the amortized stack-operation cost be bounded by \\(K\\).

A complete enqueue-and-dequeue lifecycle performs four primitive stack operations per element:

```plaintext
Incoming.Push
Incoming.Pop
Outgoing.Push
Outgoing.Pop
```

For \\(n\\) elements enqueued and later dequeued:

\\[ C\_{\text{stack primitives}}\leq4n \\]

If each stack's aggregate work is linear in its operation count, then:

\\[ C\_{\text{composed}}\leq4Kn+O(1) \\]

Therefore, the two-stack queue still has amortized constant-time operations, but the constants and individual worst-case costs change.

Amortized proofs can be composed when the assumptions and initial-state costs of each component are accounted for.

# **12 — Performance Benchmarking and Optimization**

## **12.1 Three layers of performance evidence**

| Evidence                      | What it establishes                                   |
| ----------------------------- | ----------------------------------------------------- |
| Mathematical proof            | General complexity bound under stated assumptions     |
| Deterministic operation count | Algorithmic work for specific operation sequences     |
| Runtime measurement           | Observed execution behavior on a specific environment |

All three are useful, but none should be confused with the others.

## **12.2 Analytical dynamic-array experiment**

Compare doubling against fixed-increment growth of one slot.

For \\(n\\) insertions:

### **Fixed-increment growth**

\\[ C\_{\text{fixed}} = n+\frac{n(n-1)}2 = \frac{n(n+1)}2 \\]

### **Doubling**

\\[ C\_{\text{double}} = n+2^{\lceil\log_2 n\rceil}-1 \\]

| Insertions | Fixed-increment actual work | Doubling actual work |
| ---------- | --------------------------- | -------------------- |
| 16         | 136                         | 31                   |
| 64         | 2,080                       | 127                  |
| 256        | 32,896                      | 511                  |
| 1,024      | 524,800                     | 2,047                |
| 4,096      | 8,390,656                   | 8,191                |
| 65,536     | 2,147,516,416               | 131,071              |

### **Capacity growth — operation count comparison**

Exact analytical counts of element copies and insertion writes.

641,0244,09665,536

Doubling

# **2,047**

Grow by one

# **524,800**

Doubling

3.31 log₁₀ units

Grow by one

5.72 log₁₀ units

Ratio of modeled work

# **256.38×**

Bars use a logarithmic scale. The ratio compares abstract operations, not measured execution speed.

The modeled work reduction can be enormous for large arrays.

However, a 16,000-fold reduction in counted work must not automatically be reported as a 16,000-fold reduction in elapsed time.

## **12.3 Investigating the resize boundary**

Benchmarking only powers of two can conceal the most expensive insertion.

Compare \\(n=2^k\\) with \\(n=2^k+1\\).

| Insertions | Final capacity | Total copies | Actual total work | Mean work per append | Maximum single append |
| ---------- | -------------- | ------------ | ----------------- | -------------------- | --------------------- |
| 1,024      | 1,024          | 1,023        | 2,047             | 1.9990               | 513                   |
| 1,025      | 2,048          | 2,047        | 3,072             | 2.9971               | 1,025                 |
| 4,096      | 4,096          | 4,095        | 8,191             | 1.9998               | 2,049                 |
| 4,097      | 8,192          | 8,191        | 12,288            | 2.9993               | 4,097                 |
| 65,536     | 65,536         | 65,535       | 131,071           | 2.0000               | 32,769                |
| 65,537     | 131,072        | 131,071      | 196,608           | 3.0000               | 65,537                |

All values are analytical.

Immediately before a growth boundary, the average tends toward two. Immediately after the boundary, it tends toward three.

The individual resize cost continues increasing with collection size.

## **12.4 Average versus tail performance**

Consider a batch of 1,000 enqueues followed by 1,000 dequeues in a two-stack queue.

Actual modeled work:

- Enqueues: \\(1,000\\).
- Transfer: \\(2,000\\).
- Dequeues: \\(1,000\\).

Total:

\\[ C=4000 \\]

Number of public queue operations:

\\[ m=2000 \\]

Mean:

\\[ \frac{4000}{2000}=2 \\]

The first dequeue costs:

\\[ 2(1000)+1=2001 \\]

The other 999 dequeues cost one unit each.

Average across all operations

# **2**

Maximum dequeue cost

# **2,001**

Median dequeue cost

# **1**

p99 dequeue cost

# **1**

Dequeue cost distribution

99.9%

999 dequeues cost one unit each.

0.1%

One dequeue costs 2,001 units.

Using the nearest-rank percentile definition, the p99 of these 1,000 dequeue costs is one.

Even the p99 can fail to reveal rare expensive operations.

This is why an engineering investigation should examine:

- Median.
- p95.
- p99.
- Higher tail percentiles when enough samples exist.
- Maximum.
- Raw observations.
- Causes of the expensive operations.

These are operation-cost statistics, not measured request latency percentiles.

## **12.5 Benchmark methodology**

The C# benchmark harness in Section 09 uses:

| Parameter              | Configuration                                                 |
| ---------------------- | ------------------------------------------------------------- |
| Build configuration    | Release, when run as instructed                               |
| Input sizes            | 10,000; 100,000; 1,000,000                                    |
| Input generation       | Deterministic sequential integers                             |
| Warmup runs            | 3 per workload                                                |
| Measured runs          | 7 per workload                                                |
| Timing                 | `Stopwatch.GetTimestamp()`                                    |
| Summary                | Median batch duration                                         |
| Allocation measurement | Current-thread allocated bytes                                |
| Output validation      | Correctness checks and retained checksums                     |
| Timed scope            | Collection construction and public operations                 |
| GC policy              | Normal runtime behavior; no forced collections in timed loops |

The benchmark prints raw samples instead of concealing variation behind one summary number.

### **Interpretation limitations**

The custom collections record instrumentation on every operation, whereas the standard-library baselines do not.

Consequently, these timings would compare complete implementations, not isolate the performance of geometric growth or queue transfer alone.

For a fairer optimized comparison, implement a second custom version without instrumentation, retain the instrumented version for operation counting, and compare both separately.

Also note that allocated bytes do not directly measure:

- Peak live heap size.
- Resident memory.
- Garbage collection pauses.
- Native runtime allocations.
- Total retained memory.

## **12.6 Performance evidence status**

| Activity                             | Status                                                         |
| ------------------------------------ | -------------------------------------------------------------- |
| Roadmap and canonical lesson title   | Verified against the supplied roadmap                          |
| Mathematical derivations             | Completed                                                      |
| Analytical operation traces          | Completed                                                      |
| Deterministic C# test harness        | Implemented, not executed                                      |
| Exhaustive sequence validator        | Implemented, not executed                                      |
| Exact rational probability simulator | Implemented, not executed                                      |
| Seeded Monte Carlo simulation        | Implemented, not executed                                      |
| .NET wall-clock measurements         | Not available                                                  |
| Runtime environment                  | x86-64; no .NET SDK/compiler/runtime available                 |
| Source investigation                 | Partial; public docs and accessible main-branch source excerpt |

No empirical throughput, elapsed-time speedup or allocation result is claimed.

BenchmarkDotNet will receive more detailed treatment in Lesson 016.

# **13 — Problem-Solving Patterns and Algorithm Selection**

## **13.1 Recognizing an amortized-analysis problem**

Consider amortized analysis when you observe:

- Most operations are cheap.
- A small number of operations can be expensive.
- Expensive operations change the state so that another expensive operation cannot immediately occur.
- Work can be attributed to earlier cheap operations.
- Each item can participate in an expensive action only a bounded number of times.

Typical patterns include:

| Observation                                  | Likely technique                                |
| -------------------------------------------- | ----------------------------------------------- |
| Capacity grows geometrically                 | Geometric series / aggregate                    |
| Each item removed at most once               | Aggregate or accounting                         |
| Two categories of expensive and cheap states | Potential method                                |
| Objects accumulate before batch processing   | Accounting or potential                         |
| Work depends on random placement             | Expected analysis                               |
| Expensive operations can immediately repeat  | Investigate thrashing and adversarial sequences |

## **13.2 Choosing a proof method**

Analyze operation sequenceCan total work be summeddirectly?Aggregate methodCan earlier operations savecredit?Accounting methodPotential methodDoes randomness affectcost?Deterministic amortizedboundExplicit probability modelExpected orexpected-amortized analysisYesNoYesState-dependent creditNoYes

For dynamic arrays, all three amortized methods work.

For complicated data structures, the potential method often provides the cleanest way to relate the data structure's current state to future computational cost.

## **13.3 Selecting a data structure from latency constraints**

| Requirement                                 | Appropriate starting point                       |
| ------------------------------------------- | ------------------------------------------------ |
| Growable indexed collection                 | Dynamic array                                    |
| General-purpose FIFO processing             | Circular-array queue                             |
| Known maximum number of elements            | Preallocated array or fixed-capacity ring buffer |
| Strict bound on individual queue operations | Fixed-capacity queue with explicit full behavior |
| Low allocation rate                         | Reusable contiguous storage                      |
| Avoid large contiguous reallocation         | Segmented collection                             |
| Constant expected key lookup                | Well-designed hash table                         |
| Deterministic logarithmic comparison bound  | Balanced search tree                             |
| Demonstrating lazy transfer                 | Two-stack queue                                  |

No single data structure is best for every workload.

## **13.4 Common analytical mistakes**

### **Mistake 1 — Treating amortized complexity as average-case complexity**

Incorrect:

> An append is probably cheap.

Correct:

A geometric-growth policy guarantees linear total insertion work for sufficiently long valid append sequences.

Probability is not needed.

### **Mistake 2 — Treating expected complexity as a worst-case guarantee**

Incorrect:

> Hash-table lookup is always constant-time.

Correct:

Expected constant-time lookup depends on collision behavior, load factor and the selected hash model.

### **Mistake 3 — Dividing one expensive operation by many unrelated operations**

Amortized analysis must apply to a precisely defined sequence starting from an accounted-for state.

If a dynamic array is already full of one million elements, its next append can cost one million copies.

You cannot simply exclude the construction history and claim the single measured operation costs three units.

### **Mistake 4 — Ignoring initial potential**

The potential identity includes:

\\[ \Phi(D_0) \\]

A partially populated initial state can carry substantial potential. Omitting that term may invalidate the bound.

### **Mistake 5 — Choosing a negative unbounded potential**

A potential function is useful only if its lower bound is controlled.

For example:

\\[ \Phi(D_m)=-m^2 \\]

could artificially reduce displayed amortized costs while failing to provide a valid upper bound on actual work.

### **Mistake 6 — Assuming independent events without justification**

Linearity of expectation does not require independence.

However, variance calculations and many probability distribution formulas do require additional assumptions.

Always determine which mathematical property is actually required.

### **Mistake 7 — Confusing collision pairs and collision events**

For five keys in one bucket:

- Colliding unordered pairs: \\(\binom52=10\\).
- Buckets containing more than one item: 1.
- Additional keys beyond the first: 4.

These are three distinct metrics.

# **14 — Guided Practice**

No LeetCode problems are assigned in Lesson 015.

Our roadmap reserves Lessons 001–022 for foundational learning before optional platform-based practice begins.

This lesson's original worked examples and engineering laboratories are sufficient to introduce amortized and expected analysis without requiring interview problems or a knowledge assessment.

# **15 — Practical Engineering Laboratories and Enterprise Banking Applications**

All scenarios below use synthetic data. They are standalone experiments, not components of a cumulative project.

## **Laboratory 15.1 — Transaction-buffer expansion**

### **Scenario**

A banking reconciliation process collects transaction identifiers before batch processing:

```plaintext
Transaction ingestion
          │
          ▼
In-memory transaction buffer
          │
          ▼
Batch reconciliation
          │
          ▼
Persist reconciliation results
```

During normal operation, transaction identifiers are appended to a dynamic collection.

An unexpected traffic burst can trigger expansion.

### **Workloads**

Use the `DynamicArray<long>` implementation from Section 09.

| Workload                 | Insertions |
| ------------------------ | ---------- |
| Small batch              | 1,024      |
| Boundary crossing        | 1,025      |
| Medium batch             | 65,536     |
| Medium boundary crossing | 65,537     |
| Large batch              | 1,000,000  |

Generate deterministic synthetic identifiers using:

```csharp
long transactionId = 10_000_000L + i;
```

No random generation is required for the fundamental resizing experiment.

### **Metrics**

Record:

- Number of transactions inserted.
- Number of capacity expansions.
- Final count.
- Final capacity.
- Number of existing elements copied.
- Total modeled work.
- Maximum individual insertion cost.
- Average modeled work per insertion.

For one million appends from initial capacity one:

\\[ M=1,048,576 \\]

\\[ C\_{\text{copy}}=1,048,575 \\]

\\[ C\_{\text{actual}}=2,048,575 \\]

\\[ C\_{\text{mean}}=2.048575 \\]

The number of capacity expansions is 20.

### **Enterprise interpretation**

A reconciliation job may tolerate occasional expensive resizes because total batch throughput remains acceptable.

An order-processing service with strict individual latency requirements may not tolerate them.

The same asymptotic complexity can therefore lead to different architecture choices.

## **Laboratory 15.2 — Detecting resize thrashing**

### **Scenario**

A temporary fraud-analysis buffer fluctuates around a capacity boundary.

Suppose the initial state is:

\\[ n=M=65,536 \\]

The workload contains 1,000 alternating append/remove cycles.

### **Policy A: aggressive shrinking**

- Append to a full buffer doubles capacity.
- Remove back to half utilization immediately halves capacity.

Each cycle performs:

\\[ 65,536+65,536=131,072 \\]

existing-element copies.

Over 1,000 cycles:

\\[ 131,072,000 \\]

copies occur.

Adding 2,000 insertion/removal operations:

\\[ C_A=131,074,000 \\]

### **Policy B: hysteresis shrinking**

- Grow when full.
- Shrink only at one-quarter utilization.

The first append expands capacity.

The later removals return utilization to roughly 50%, which does not trigger shrinking.

Therefore, over the same 1,000 cycles:

\\[ C_B=65,536+2000=67,536 \\]

| Metric                   | Aggressive policy | Hysteresis policy |
| ------------------------ | ----------------- | ----------------- |
| Operation count          | 2,000             | 2,000             |
| Existing copies          | 131,072,000       | 65,536            |
| Total modeled work       | 131,074,000       | 67,536            |
| Growth/shrink operations | 2,000             | 1                 |

These counts exclude the common work needed to create the initial full collection.

035M70M105M140MAggressive shrinkingHysteresis

### **Standalone C# policy simulator**

The following program simulates both policies without allocating enormous arrays. It counts the copies each policy would require.

```csharp
using System;

public static class Program
{
    public static void Main()
    {
        Run(
            name: "Aggressive",
            initialCapacity: 65_536,
            cycles: 1000,
            shrinkDivisor: 2);

        Run(
            name: "Hysteresis",
            initialCapacity: 65_536,
            cycles: 1000,
            shrinkDivisor: 4);
    }

    private static void Run(
        string name,
        long initialCapacity,
        int cycles,
        int shrinkDivisor)
    {
        long count = initialCapacity;
        long capacity = initialCapacity;

        long copies = 0;
        long resizes = 0;

        for (int i = 0; i < cycles; i++)
        {
            // Append.
            if (count == capacity)
            {
                copies = checked(copies + count);
                capacity = checked(capacity * 2);
                resizes++;
            }

            count++;

            // Remove.
            count--;

            if (capacity > 2 &&
                count <= capacity / shrinkDivisor)
            {
                copies = checked(copies + count);
                capacity /= 2;
                resizes++;
            }
        }

        long operations = 2L * cycles;

        Console.WriteLine(
            $"{name}: " +
            $"copies={copies:N0}, " +
            $"resizes={resizes:N0}, " +
            $"actual={copies + operations:N0}");
    }
}
```

Expected output:

```plaintext
Aggressive: copies=131,072,000, resizes=2,000, actual=131,074,000
Hysteresis: copies=65,536, resizes=1, actual=67,536
```

This is an operation-count simulator, not a wall-clock memory-copy benchmark.

## **Laboratory 15.3 — Message-queue transfer bursts**

### **Scenario**

A synthetic transaction-message processor receives a burst of messages before starting a consumer.

```plaintext
Producer
   │
   │  100,000 transaction messages
   ▼
Incoming stack
   │
   │  Lazy transfer
   ▼
Outgoing stack
   │
   ▼
Consumer
```

Use the two-stack queue from Section 09.

### **Workload A — Batch arrival**

```plaintext
Enqueue 100,000 messages.
Dequeue all 100,000 messages.
```

Total actual stack work:

\\[ 4n=400,000 \\]

Total public operations:

\\[ 2n=200,000 \\]

Maximum single dequeue:

\\[ 2n+1=200,001 \\]

### **Workload B — Alternating arrival and processing**

```plaintext
Enqueue one message.
Dequeue one message.
Repeat 100,000 times.
```

Total actual stack work is still:

\\[ 400,000 \\]

However, every dequeue costs:

\\[ 2(1)+1=3 \\]

| Metric                  | Batch arrival | Alternating arrival |
| ----------------------- | ------------- | ------------------- |
| Enqueues                | 100,000       | 100,000             |
| Dequeues                | 100,000       | 100,000             |
| Total modeled work      | 400,000       | 400,000             |
| Mean work per operation | 2             | 2                   |
| Maximum dequeuing work  | 200,001       | 3                   |
| Maximum queue occupancy | 100,000       | 1                   |

The total amortized behavior is identical, while individual operation behavior is drastically different.

### **Enterprise interpretation**

An asynchronous service may care more about the following than the amortized mean alone:

- Queue occupancy.
- Age of the oldest pending message.
- Consumer service rate.
- Maximum transfer cost.
- Allocation pressure.
- Whether processing deadlines can be met.

For bounded workloads, preallocated ring buffers may provide more predictable per-operation behavior.

## **Laboratory 15.4 — Hash distribution and synthetic account IDs**

### **Scenario**

A transaction-deduplication component tracks a collection of processed transaction identifiers.

Suppose a simplified hash function uses:

```csharp
bucket = transactionId % bucketCount;
```

A workload consisting of sequential identifiers may distribute evenly, while specially structured identifiers may concentrate in one bucket.

### **Independent C# collision counter**

```csharp
using System;

public static class Program
{
    public static void Main()
    {
        const int n = 100_000;
        const int buckets = 1024;

        Run(
            "Sequential",
            n,
            buckets,
            i => i);

        Run(
            "Concentrated",
            n,
            buckets,
            i => (long)i * buckets);
    }

    private static void Run(
        string name,
        int n,
        int buckets,
        Func<int, long> generate)
    {
        var counts = new long[buckets];

        for (int i = 0; i < n; i++)
        {
            long id = generate(i);

            int bucket = (int)(id % buckets);

            counts[bucket]++;
        }

        long pairs = 0;
        long maximumChain = 0;
        int occupied = 0;

        foreach (long count in counts)
        {
            if (count > 0)
                occupied++;

            maximumChain =
                Math.Max(maximumChain, count);

            pairs = checked(
                pairs + count * (count - 1) / 2);
        }

        Console.WriteLine(
            $"{name}: " +
            $"occupied={occupied}, " +
            $"maxBucket={maximumChain}, " +
            $"pairs={pairs:N0}");
    }
}
```

### **Expected analytical results**

For 100,000 sequential IDs and 1,024 buckets:

\\[ 100,000=97(1024)+672 \\]

Therefore:

- 672 buckets contain 98 identifiers.
- 352 buckets contain 97 identifiers.

The number of colliding pairs is:

\\[ 672\binom{98}{2} + 352\binom{97}{2} \\]

\\[ =4,833,984 \\]

For the concentrated distribution, every identifier falls into one bucket:

\\[ C=\binom{100,000}{2} \\]

\\[ C=4,999,950,000 \\]

| Metric              | Sequential IDs | Concentrated IDs |
| ------------------- | -------------- | ---------------- |
| Occupied buckets    | 1,024          | 1                |
| Maximum bucket size | 98             | 100,000          |
| Colliding pairs     | 4,833,984      | 4,999,950,000    |

This illustrates why a good expected-performance guarantee requires a justified hash-distribution model.

The simplified modulo function is a teaching example, not a recommended production deduplication implementation. Production deduplication also requires appropriate persistence, concurrency and correctness guarantees.

## **Laboratory 15.5 — Binary-counter workload**

### **Scenario**

A software-defined bit-vector counter tracks a synthetic processing sequence.

Use the `BinaryCounter` class from Section 09.

For an eight-bit counter incremented 1,000 times:

\\[ C= 1000+500+250+125+62+31+15+7 \\]

\\[ \boxed{C=1990} \\]

The mean bit-flip cost is:

\\[ \frac{1990}{1000}=1.99 \\]

The maximum cost of one increment is eight flips.

| Bit position | Exact flip count |
| ------------ | ---------------- |
| 0            | 1,000            |
| 1            | 500              |
| 2            | 250              |
| 3            | 125              |
| 4            | 62               |
| 5            | 31               |
| 6            | 15               |
| 7            | 7                |

03006009001.2K01234567

This is another direct application of geometric-series analysis.

## **Laboratory 15.6 — Exact versus simulated waiting cost**

### **Scenario**

Eight synthetic transaction messages arrive simultaneously. Each message requires exactly two abstract time units of service.

For a uniformly selected message, the number of messages ahead of it is:

\\[ X\sim\operatorname{Uniform}\\{0,1,\ldots,7\\} \\]

Waiting time, excluding its own service:

\\[ W=2X \\]

| Queue position | Waiting units |
| -------------- | ------------- |
| 1              | 0             |
| 2              | 2             |
| 3              | 4             |
| 4              | 6             |
| 5              | 8             |
| 6              | 10            |
| 7              | 12            |
| 8              | 14            |

Exact expectation:

\\[ E[X]=\frac{0+7}{2}=3.5 \\]

\\[ E[W]=2(3.5)=7 \\]

For a discrete uniform variable on integers from 0 through 7:

\\[ \operatorname{Var}(X) = \frac{8^2-1}{12} = 5.25 \\]

Therefore:

\\[ \operatorname{Var}(W)=4(5.25)=21 \\]

Use the seeded C# simulator in Section 10 to compare the exact mean against a Monte Carlo estimate.

The assumptions are deliberately simple:

- All messages arrive simultaneously.
- One consumer processes them sequentially.
- Every service time is identical.
- The chosen message is uniformly sampled from the batch.

This is not a general queueing-theory model of a production banking system.

## **15.7 Enterprise architecture decisions**

For a synthetic payment-processing application, different internal components may require different performance guarantees.

**Transaction ingestion**

Preallocated bounded queue and backpressure

**Transaction processing**

Bounded work per request where latency matters

**Deduplication index**

Expected hash cost, persistent uniqueness guarantees

**Batch buffer**

Geometric growth and reserved capacity

**Durable transaction records**

Independent correctness, recovery and consistency requirements

This is a proposed architecture illustrating data-structure selection, not an implemented banking system.

| Component            | Main engineering concern   | Relevant analysis                      |
| -------------------- | -------------------------- | -------------------------------------- |
| Payment ingestion    | Per-message latency        | Worst-case                             |
| Batch reconciliation | Total work and memory      | Amortized                              |
| Transaction lookup   | Collision distribution     | Expected                               |
| Retry processing     | Correlated failures        | Conditional probability and covariance |
| Capacity planning    | Growth and allocation      | Aggregate resource accounting          |
| Batch scheduling     | Queue occupancy and bursts | Sequence analysis                      |

Amortized performance is particularly useful for throughput-oriented processing, while worst-case analysis becomes increasingly important when individual operations have hard resource or timing limits.

# **16 — Technical Summary, Official References and Next Lesson**

## **16.1 The core mathematical relationships**

| Concept                            | Formula                                             |
| ---------------------------------- | --------------------------------------------------- |
| Actual sequence cost               | \\(\displaystyle C=\sum_i c_i\\)                    |
| Aggregate mean                     | \\(\displaystyle C/m\\)                             |
| Accounting balance                 | \\(\displaystyle B_i=B\_{i-1}+\hat c_i-c_i\\)       |
| Potential method                   | \\(\displaystyle \hat c_i=c_i+\Phi_i-\Phi\_{i-1}\\) |
| Telescoping identity               | \\(\displaystyle C=\sum_i\hat c_i+\Phi_0-\Phi_m\\)  |
| Geometric series                   | \\(\displaystyle \sum\_{j=0}^{k}2^j=2^{k+1}-1\\)    |
| Conditional probability            | \\(\displaystyle P(A\mid B)=P(A\cap B)/P(B)\\)      |
| Bayes' theorem                     | \\(\displaystyle P(B\mid A)=P(A\mid B)P(B)/P(A)\\)  |
| Expected value                     | \\(\displaystyle E[X]=\sum_x xP(X=x)\\)             |
| Variance                           | \\(\displaystyle E[X^2]-E[X]^2\\)                   |
| Covariance                         | \\(\displaystyle E[XY]-E[X]E[Y]\\)                  |
| Linearity of expectation           | \\(\displaystyle E[\sum_i X_i]=\sum_i E[X_i]\\)     |
| Expected uniform hash collisions   | \\(\displaystyle n(n-1)/(2b)\\)                     |
| Expected hash-chain length         | \\(\displaystyle n/b\\)                             |
| Geometric-distribution expectation | \\(\displaystyle 1/p\\)                             |

## **16.2 Potential functions worth retaining**

| Problem                     | Potential function              | Amortized bound                                   |
| --------------------------- | ------------------------------- | ------------------------------------------------- |
| Append-only doubling array  | \\(2n-M+1\\)                    | 3 modeled units per append                        |
| Growing and shrinking array | Piecewise utilization potential | At most 3 per append, 2 per removal               |
| Multipop stack              | Number of stored elements       | At most 2 element operations per public operation |
| Two-stack queue             | Twice incoming size             | 3 per enqueue, 1 per dequeue                      |
| Binary counter              | Number of set bits              | At most 2 bit flips per increment                 |

These constants are specific to the abstract cost models defined in this lesson.

## **16.3 Most important engineering conclusions**

1\. **Amortized analysis is not probabilistic analysis.** It can provide a deterministic guarantee over adversarial operation sequences.

2\. An operation can have linear worst-case complexity and constant amortized complexity simultaneously.

3\. Geometric capacity growth produces linear total copying work; fixed-increment growth produces quadratic work for a constant increment.

4\. Hysteresis prevents repeated resizing around a single capacity boundary.

5\. Linearity of expectation does not require independence.

6\. Variance is sensitive to dependence and covariance, even when expected values remain unchanged.

7\. Expected hash-table efficiency requires an explicit collision assumption.

8\. Simulation helps investigate behavior but does not replace a mathematical proof.

9\. Low average work can conceal substantial maximum work and latency bursts.

10\. A theoretical constant-time bound does not establish a particular execution time, amount of allocated memory or latency SLA.

## **16.4 Learning connection to upcoming data structures**

| Later topic             | Connection to Lesson 015                       |
| ----------------------- | ---------------------------------------------- |
| Dynamic arrays          | Geometric growth and shrinking                 |
| Stacks and queues       | Multipop and lazy transfer                     |
| Hash tables             | Expected collisions and amortized resizing     |
| Disjoint-set union      | Advanced amortized complexity                  |
| Self-adjusting trees    | Potential analysis                             |
| Fibonacci heaps         | Deferred work and potential functions          |
| Randomized algorithms   | Expectation over internal randomness           |
| Probabilistic analysis  | Advanced probability bounds                    |
| Performance engineering | Separating formal complexity from measurements |

## **16.5 Official and academic references**

### **Algorithms and mathematics**

- [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)
- [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com)
- [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)
- [Introduction to Algorithms, Fourth Edition — MIT Press](https://mitpress.mit.edu/9780262046305/introduction-to-algorithms/?utm_source=chatgpt.com)

### **C# and .NET**

\- [Microsoft — List<T> Class](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.list-1?view=net-8.0&utm_source=chatgpt.com)
