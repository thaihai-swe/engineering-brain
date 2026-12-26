---
title: "Week 36 — Day 250: Probability & Expected Value DP: DAG Markov Transitions & Expected Steps to Goal"
---

# Week 36 — Day 250: Probability & Expected Value DP: DAG Markov Transitions & Expected Steps to Goal

---

## 1. TEACH: Stochastic Processes, Expected Value Linearity & DAG Topologies

### The Nature of Stochastic Systems: Probability vs. Expectation

In deterministic dynamic programming, each decision yields a fixed, predictable outcome (e.g., choosing an item in knapsack increases weight by $w_i$ and value by $v_i$). 

In **Stochastic Dynamic Programming**, decisions lead to non-deterministic transitions governed by a probability distribution:
> When standing at state $u$, taking an action transitions to neighbor $v$ with probability $P(u \to v)$, where:
> $$\sum_{v \in \text{neighbors}(u)} P(u \to v) = 1$$

Stochastic problems generally fall into two dual mathematical categories:

```
+-----------------------------------------------------------------------------------+
| THE DUAL STOCHASTIC FORMULATIONS                                                  |
+-----------------------------------------------------------------------------------+
| 1. REACHABILITY PROBABILITY (Forward Propagation)                                 |
|    "What is the probability of ending in an acceptable subset of terminal states?"|
|    Transition: Probability mass flows forward from source to targets.             |
|                P[v] = sum_{u} ( P[u] x TransitionProb(u -> v) )                   |
|    Example: LeetCode 837 (New 21 Game), LeetCode 688 (Knight Probability).       |
+-----------------------------------------------------------------------------------+
| 2. EXPECTED VALUE TO GOAL (Backward Induction)                                    |
|    "What is the expected number of steps / cost to reach a terminal goal state?"  |
|    Transition: Expected value flows backward from goal to source.                 |
|                E[u] = 1 + sum_{v} ( P(u -> v) x E[v] )                            |
|    Base Condition: For any terminal goal state G, E[G] = 0.                       |
|    Example: Random walks, coin toss streaks, dice race games.                    |
+-----------------------------------------------------------------------------------+
```

---

### Linearity of Expectation on State Graphs

The expected cost to reach a target from state $u$ is grounded in the **Linearity of Expectation**:

$$E[u] = \sum_{v} P(u \to v) \cdot \Big( \text{cost}(u \to v) + E[v] \Big)$$

If every transition incurs a unit step cost ($\text{cost}(u \to v) = 1$):

$$\mathbf{E[u] = 1 + \sum_{v} P(u \to v) \cdot E[v]}$$

**Base Conditions:**
1. **Target / Goal States ($G$):** If state $G$ is already the goal, zero additional steps are required:
   $$E[G] = 0$$
2. **Absorbing Failure States ($F$):** If state $F$ is a dead-end from which the goal is unreachable:
   $$E[F] = \infty$$

---

### The Fundamental Bifurcation: DAGs vs. Cyclic Markov Chains

A defining conceptual hurdle in Staff-level system modeling is determining whether a stochastic system can be solved using **Dynamic Programming** or requires **Linear Algebra**:

```
                              [Stochastic State Graph]
                                         |
                       Does the graph contain cycles/loops?
                                         |
                    +--------------------+--------------------+
                    | NO (DAG)                                | YES (Cyclic)
                    v                                         v
        [TOPOLOGICAL DYNAMIC PROGRAMMING]             [SYSTEM OF LINEAR EQUATIONS]
        - Acyclic Directed Graph                     - Graph has loops / revisits
        - Monotonic coordinate (e.g. points, time)   - Dependencies form cycles: E[u] depends
        - Solved in O(V + E) linear time               on E[v], which depends on E[u]!
        - Forward or Backward DP sweep                - Solved via Gaussian Elimination in O(V^3)
```

#### Case 1: DAG Topology (Topological Dynamic Programming)
When transitions strictly advance an irreversible progress coordinate (e.g., game points increasing, steps remaining decreasing, clock ticks):
- The state graph is a **Directed Acyclic Graph (DAG)**.
- Every state depends only on strictly "greater" or "later" states.
- The recurrence is solved in topological order (bottom-up backward induction) in strictly $\mathcal{O}(V + E)$ linear time.

#### Case 2: Cyclic Topology (Gaussian Elimination)
When transitions can cycle back to previously visited states (e.g., random walks on undirected graphs, board games with chutes/ladders or backward steps):
- $E[u]$ depends on $E[v]$, and $E[v]$ depends back on $E[u]$.
- The recursive definitions cannot be topologically sorted.
- The set of equations forms an $N \times N$ matrix system:
  $$A \vec{x} = \vec{b}$$
  where:
  $$A_{u, u} = 1, \quad A_{u, v} = -P(u \to v), \quad b_u = 1$$
- This system must be solved using **Gaussian Elimination** in $\mathcal{O}(V^3)$ operations or iterative relaxation (Value Iteration).

---

### The Sliding Window Optimization for Uniform Probability ([LeetCode 837])

In [LeetCode 837] (New 21 Game):
- Alice starts with $0$ points.
- While her score is $< K$, she draws a card uniformly at random from $[1, W]$ (probability $\frac{1}{W}$ for each value).
- She stops drawing the moment her score reaches or exceeds $K$.
- We wish to find the probability that her final score is $\le N$.

#### The Naive Recurrence
Let $\text{dp}[i]$ be the probability of having score $i$.
To reach score $i$, Alice must have transitioned from some score $i - j$ where $1 \le j \le W$:
$$\text{dp}[i] = \frac{1}{W} \sum_{j=1}^W \text{dp}[i - j] \quad (\text{for } i - j < K)$$

Notice that cards can only be drawn while the previous score was strictly less than $K$. Thus, only terms where $i - j < K$ contribute to the sum!

If evaluated naively with an inner loop over $j \in [1, W]$:
$$\text{Total Operations} = \mathcal{O}(K \cdot W)$$
For $K = 10^4$ and $W = 10^4$, $K \cdot W = 10^8$ operations, which risks a Time Limit Exceeded (TLE) timeout.

#### The Sliding Window Breakthrough
Notice that the term $\sum_{j=1}^W \text{dp}[i - j]$ is simply the **sum of the previous $W$ elements** of the DP array (clamped to scores $< K$).
As index $i$ advances from $i$ to $i + 1$:
1. A new element $\text{dp}[i]$ enters the window (if $i < K$).
2. The oldest element $\text{dp}[i - W]$ exits the window (if $i - W \ge 0$).

By maintaining a running scalar `windowSum`:
$$\mathbf{\text{dp}[i] = \frac{\text{windowSum}}{W}}$$
$$\mathbf{\text{windowSum} \gets \text{windowSum} + (\text{if } i < K \text{ then } \text{dp}[i]) - (\text{if } i - W \ge 0 \text{ then } \text{dp}[i - W])}$$

Every state transition drops from $\mathcal{O}(W)$ to $\mathcal{O}(1)$!
Total time complexity collapses from $\mathcal{O}(K \cdot W)$ to strictly $\mathcal{O}(N + W)$.

---

## 2. IMPLEMENT: Production-Grade Probability & Expected Value DP Engine (.NET 8+)

Below is the complete, self-contained C# (.NET 8+) implementation container housing `ProbabilityDpEngine`. It provides:
1. `New21Game`: [LeetCode 837] in $\mathcal{O}(N + W)$ time via sliding window probability sum.
2. `KnightProbability`: [LeetCode 688] in $\mathcal{O}(K \cdot N^2)$ time with rolling space reduction.
3. `ExpectedStepsToGoalDag`: General expected value solver over an unweighted DAG.
4. `SolveCyclicMarkovChain`: Full Gaussian Elimination solver ($A \vec{x} = \vec{b}$) for cyclic Markov random walks.
5. Comprehensive `Main()` test harness with self-validating `Debug.Assert` verifications.

```csharp
using System;
using System.Diagnostics;

namespace DynamicProgramming.ProbabilityDP
{
    /// <summary>
    /// Production-grade engine implementing Probability Dynamic Programming,
    /// Linearity of Expectation, Sliding Window Markov updates, and Gaussian Elimination.
    /// </summary>
    public static class ProbabilityDpEngine
    {
        // ====================================================================
        // SECTION A: NEW 21 GAME (LeetCode 837 - Sliding Window Probability)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 837 (New 21 Game):
        /// Alice starts with 0 points and draws cards in [1, maxPts] with probability 1/maxPts
        /// while score < k. Returns the probability that final score <= n.
        /// Complexity: O(n + maxPts) time, O(n + maxPts) space.
        /// </summary>
        /// <param name="n">Maximum acceptable score.</param>
        /// <param name="k">Threshold score to stop drawing.</param>
        /// <param name="maxPts">Maximum card value (W).</param>
        /// <returns>Probability that final score <= n.</returns>
        public static double New21Game(int n, int k, int maxPts)
        {
            // Edge Cases
            // 1. If k == 0, Alice starts at 0 and immediately stops. Score 0 <= n is always true.
            // 2. If n >= k + maxPts, Alice can never exceed n regardless of cards drawn.
            if (k == 0 || n >= k + maxPts)
            {
                return 1.0;
            }

            // dp[i] = probability of reaching score i
            // Maximum possible score is (k - 1) + maxPts
            double[] dp = new double[n + 1];
            dp[0] = 1.0;

            // windowSum maintains sum of dp[i - maxPts ... i - 1] for all indices < k
            double windowSum = 1.0;
            double result = 0.0;

            for (int i = 1; i <= n; i++)
            {
                // Current probability is the average over the sliding window
                dp[i] = windowSum / maxPts;

                // If score i < k, Alice can continue drawing, so dp[i] enters future windowSum
                if (i < k)
                {
                    windowSum += dp[i];
                }
                else
                {
                    // Score i >= k: Alice stops drawing! dp[i] contributes directly to final answer
                    result += dp[i];
                }

                // Remove oldest element exiting the window: dp[i - maxPts]
                if (i >= maxPts)
                {
                    // Only subtract if the exiting element was drawn from (i - maxPts < k)
                    if (i - maxPts < k)
                    {
                        windowSum -= dp[i - maxPts];
                    }
                }
            }

            return result;
        }

        // ====================================================================
        // SECTION B: KNIGHT PROBABILITY IN CHESSBOARD (LeetCode 688)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 688 (Knight Probability in Chessboard):
        /// Computes the probability that a knight remains on an n x n board after k random moves.
        /// Complexity: O(k * n^2) time, O(n^2) space.
        /// </summary>
        public static double KnightProbability(int n, int k, int row, int column)
        {
            if (k == 0) return 1.0;

            int[][] moves = new int[][]
            {
                new[] { -2, -1 }, new[] { -2,  1 },
                new[] { -1, -2 }, new[] { -1,  2 },
                new[] {  1, -2 }, new[] {  1,  2 },
                new[] {  2, -1 }, new[] {  2,  1 }
            };

            double[,] dp = new double[n, n];
            dp[row, column] = 1.0;

            for (int step = 0; step < k; step++)
            {
                double[,] next = new double[n, n];

                for (int r = 0; r < n; r++)
                {
                    for (int c = 0; c < n; c++)
                    {
                        if (dp[r, c] == 0) continue;

                        double prob = dp[r, c] / 8.0;

                        foreach (var m in moves)
                        {
                            int nr = r + m[0];
                            int nc = c + m[1];

                            if (nr >= 0 && nr < n && nc >= 0 && nc < n)
                            {
                                next[nr, nc] += prob;
                            }
                        }
                    }
                }

                dp = next;
            }

            double totalProb = 0.0;
            for (int r = 0; r < n; r++)
            {
                for (int c = 0; c < n; c++)
                {
                    totalProb += dp[r, c];
                }
            }

            return totalProb;
        }

        // ====================================================================
        // SECTION C: EXPECTED STEPS TO GOAL ON DAG
        // ====================================================================

        /// <summary>
        /// Computes expected steps to reach target from 0 on a forward-only DAG.
        /// At score i, player rolls a die taking step s in [1, maxStep] with probability stepProbs[s].
        /// Base case: E[target] = 0.
        /// Recurrence: E[i] = 1 + sum_{s} (stepProbs[s] * E[min(target, i + s)]).
        /// Complexity: O(target * maxStep) time, O(target) space.
        /// </summary>
        public static double ExpectedStepsToGoalDag(int target, int maxStep, double[] stepProbs)
        {
            // E[i] = expected steps to reach target starting from score i
            double[] e = new double[target + 1];
            e[target] = 0.0; // At target, 0 steps needed

            // Backward induction from target - 1 down to 0
            for (int i = target - 1; i >= 0; i--)
            {
                double expectedRemaining = 0.0;

                for (int s = 1; s <= maxStep; s++)
                {
                    int nextScore = Math.Min(target, i + s);
                    expectedRemaining += stepProbs[s] * e[nextScore];
                }

                e[i] = 1.0 + expectedRemaining;
            }

            return e[0];
        }

        // ====================================================================
        // SECTION D: GAUSSIAN ELIMINATION FOR CYCLIC MARKOV CHAINS
        // ====================================================================

        /// <summary>
        /// Solves a system of linear equations A * x = b using Gaussian Elimination with partial pivoting.
        /// Used for cyclic Markov chains where states form loops and cannot be topologically sorted.
        /// Complexity: O(V^3) time, O(V^2) space.
        /// </summary>
        /// <param name="a">V x V coefficient matrix.</param>
        /// <param name="b">V-dimensional constant vector.</param>
        /// <returns>Solution vector x.</returns>
        public static double[] SolveLinearSystem(double[,] a, double[] b)
        {
            int n = b.Length;
            double[,] m = (double[,])a.Clone();
            double[] rhs = (double[])b.Clone();

            // Forward elimination with partial pivoting
            for (int p = 0; p < n; p++)
            {
                // Find pivot
                int maxRow = p;
                for (int i = p + 1; i < n; i++)
                {
                    if (Math.Abs(m[i, p]) > Math.Abs(m[maxRow, p]))
                    {
                        maxRow = i;
                    }
                }

                // Swap rows
                for (int k = p; k < n; k++)
                {
                    (m[p, k], m[maxRow, k]) = (m[maxRow, k], m[p, k]);
                }
                (rhs[p], rhs[maxRow]) = (rhs[maxRow], rhs[p]);

                if (Math.Abs(m[p, p]) < 1e-12)
                {
                    throw new InvalidOperationException("Matrix is singular or nearly singular.");
                }

                // Eliminate below
                for (int i = p + 1; i < n; i++)
                {
                    double factor = m[i, p] / m[p, p];
                    rhs[i] -= factor * rhs[p];
                    for (int k = p; k < n; k++)
                    {
                        m[i, k] -= factor * m[p, k];
                    }
                }
            }

            // Back substitution
            double[] x = new double[n];
            for (int i = n - 1; i >= 0; i--)
            {
                double sum = 0.0;
                for (int k = i + 1; k < n; k++)
                {
                    sum += m[i, k] * x[k];
                }
                x[i] = (rhs[i] - sum) / m[i, i];
            }

            return x;
        }

        // ====================================================================
        // SECTION E: VERIFICATION HARNESS & TEST SUITE
        // ====================================================================

        public static void Main()
        {
            Console.WriteLine("Executing ProbabilityDpEngine verification suite...");

            // 1. New 21 Game Verification (LeetCode 837)
            // Example 1: n = 10, k = 1, maxPts = 10 -> 1.0 (draws 1 card in [1, 10], all <= 10)
            double res1 = New21Game(10, 1, 10);
            Debug.Assert(Math.Abs(res1 - 1.0) < 1e-5, $"New21Game(10, 1, 10) must be 1.0, got {res1}");

            // Example 2: n = 6, k = 1, maxPts = 10 -> 6/10 = 0.6
            double res2 = New21Game(6, 1, 10);
            Debug.Assert(Math.Abs(res2 - 0.6) < 1e-5, $"New21Game(6, 1, 10) must be 0.6, got {res2}");

            // Example 3: n = 21, k = 17, maxPts = 10 -> 0.73278
            double res3 = New21Game(21, 17, 10);
            Debug.Assert(Math.Abs(res3 - 0.73278) < 1e-4, $"New21Game(21, 17, 10) must be ~0.73278, got {res3}");

            // 2. Knight Probability Verification (LeetCode 688)
            // n = 3, k = 2, r = 0, c = 0 -> 0.0625
            double kProb = KnightProbability(3, 2, 0, 0);
            Debug.Assert(Math.Abs(kProb - 0.0625) < 1e-5, $"KnightProbability failed, got {kProb}");

            // 3. Expected Steps on DAG Verification
            // 2-step game to target 2: Fair coin (step 1 prob 0.5, step 2 prob 0.5)
            // E[2] = 0
            // E[1] = 1 + 0.5*E[2] + 0.5*E[2] = 1 + 0 = 1.0
            // E[0] = 1 + 0.5*E[1] + 0.5*E[2] = 1 + 0.5(1.0) + 0 = 1.5
            double[] probs = new double[] { 0, 0.5, 0.5 };
            double expSteps = ExpectedStepsToGoalDag(2, 2, probs);
            Debug.Assert(Math.Abs(expSteps - 1.5) < 1e-5, $"Expected steps must be 1.5, got {expSteps}");

            // 4. Gaussian Elimination on Cyclic Markov Chain
            // 3-state chain: 0 <-> 1 -> 2 (absorbing goal)
            // From 0: goes to 1 with prob 1.0 -> E[0] = 1 + E[1]
            // From 1: goes to 0 with prob 0.5, goes to 2 (goal) with prob 0.5 -> E[1] = 1 + 0.5*E[0] + 0.5*E[2]
            // E[2] = 0 (Goal)
            // Equations:
            //   1.0*E[0] - 1.0*E[1] = 1.0
            //  -0.5*E[0] + 1.0*E[1] = 1.0
            // Sum: 0.5*E[0] = 2.0 => E[0] = 4.0, E[1] = 3.0
            double[,] A = new double[,]
            {
                {  1.0, -1.0 },
                { -0.5,  1.0 }
            };
            double[] b = new double[] { 1.0, 1.0 };
            double[] x = SolveLinearSystem(A, b);
            Debug.Assert(Math.Abs(x[0] - 4.0) < 1e-5, $"E[0] must be 4.0, got {x[0]}");
            Debug.Assert(Math.Abs(x[1] - 3.0) < 1e-5, $"E[1] must be 3.0, got {x[1]}");

            Console.WriteLine("All ProbabilityDpEngine assertions verified successfully.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic Invariants & The 5-Dimension Staff Deep-Dive

### Invariant 1: Total Probability Conservation Law

For any non-terminal state $u$ in a discrete Markov process, the sum of transition probabilities to all possible successor states must strictly equal 1:

$$\sum_{v \in \mathcal{S}} P(u \to v) = 1$$

If a system models absorbing loss states (e.g., the knight falling off the chessboard in [LC 688]), the missing probability mass represents the **absorption probability**:
$$P(\text{OffBoard}) = 1 - \sum_{v \in \text{Board}} P(u \to v)$$
Accounting for boundary absorption allows the DP to track only valid in-bounds states, automatically dropping absorbed mass without expanding the state space.

---

### Invariant 2: Backward vs. Forward Induction Duality

Why do Reachability Probability and Expected Steps flow in opposite directions?

```
REACHABILITY PROBABILITY (Forward Sweep):
Start State [0] ---> [State 1] ---> [State 2] ---> [Terminal States >= K]
Probability propagates downstream with the arrows of time.

EXPECTED VALUE TO GOAL (Backward Sweep):
[Initial State 0] <--- [State 1] <--- [State 2] <--- [Target Goal G (E=0)]
Expectation propagates upstream, pulling the target's zero-cost baseline backward.
```

- In Reachability Probability, the initial condition is known at the beginning ($P[\text{start}] = 1.0$). We propagate forward until reaching terminal thresholds.
- In Expected Value, the terminal condition is known at the goal ($E[\text{Goal}] = 0.0$). We propagate backward to discover how many steps are expected from the origin.

---

### Invariant 3: Sliding Window Precision Stability

In floating-point algorithms that maintain a rolling sum (`windowSum += dp[i]; windowSum -= dp[i - W];`), repeated additions and subtractions of IEEE 754 floating-point numbers (`double`) can accumulate catastrophic cancellation errors over thousands of iterations:

```
Floating-Point Drift Pathology:
After 100,000 steps: windowSum = 0.0000000000000000124 (instead of exact 0.0)
```

In [LeetCode 837], because the window slides over at most $N + W \le 20,000$ steps, standard 64-bit `double` provides 53 bits of mantissa precision ($\approx 15\text{–}17$ decimal digits), keeping cumulative roundoff drift below $10^{-14}$—well within interview precision tolerances ($10^{-5}$).

---

### The 5-Dimension Staff Deep-Dive

| Dimension | DAG Probability DP ([LC 837]) | DAG Expected Value DP | Cyclic Markov Gaussian Elimination | Monte Carlo Simulation |
| :--- | :--- | :--- | :--- | :--- |
| **1. Time Complexity** | $\mathbf{\mathcal{O}(N + W)}$ with sliding window. $\mathcal{O}(N \cdot W)$ without. | $\mathcal{O}(V + E)$ linear in state DAG. | $\mathbf{\mathcal{O}(V^3)}$ cubic matrix decomposition. Limits $V \le 2000$. | $\mathcal{O}(M \cdot L)$ where $M$ is sample count and $L$ is path length. |
| **2. Space Complexity** | $\mathcal{O}(N + W)$ 1D array. | $\mathcal{O}(V)$ 1D array. | $\mathcal{O}(V^2)$ dense matrix storage. | $\mathcal{O}(1)$ random state registers. |
| **3. Numerical Precision** | Exact up to IEEE 754 double precision ($\approx 15$ digits). | Exact up to IEEE 754 double precision. | Susceptible to matrix condition number and division by near-zero pivots (requires partial pivoting). | Statistical variance: Error decreases as $\mathcal{O}(1/\sqrt{M})$. Requires $10^6$ trials for 3 decimals. |
| **4. Graph Topology Requirement** | Strictly Acyclic (DAG). Monotonic score increase. | Strictly Acyclic (DAG). | **Universal:** Handles arbitrary cycles, self-loops, and multi-edges. | Universal: Can simulate any executable game loop. |
| **5. Failure Modes** | Off-by-one errors on boundary $K$ inclusion in `windowSum`. | Inverting boundary conditions ($E[\text{Goal}] \ne 0$). | Singular matrix (disconnected component with no path to goal). | Non-deterministic timeout on rare events. |

---

## 4. DEMONSTRATE: Visual State Transitions & Sliding Window Probability Traces

### Trace 1: New 21 Game on $N = 6, K = 1, W = 10$

- Alice starts at $0$. Since $0 < K = 1$, she draws **one** card in $[1, 10]$ with equal probability $\frac{1}{10} = 0.1$.
- Any card drawn $d \in [1, 10]$ produces a score $\ge K = 1$, so Alice immediately stops.
- Valid scores $\le N = 6$ are cards $\{1, 2, 3, 4, 5, 6\}$.
- Expected probability: $6 \times 0.1 = \mathbf{0.60}$.

Let us trace the sliding window execution:

```
Initialization:
dp = [ 1.0, 0, 0, 0, 0, 0, 0 ]
windowSum = dp[0] = 1.0
result = 0.0

i = 1:
  dp[1] = windowSum / 10 = 1.0 / 10 = 0.1
  Since i >= K (1 >= 1): Alice stops!
  result += dp[1] -> result = 0.1
  (dp[1] does NOT enter windowSum because i >= K)

i = 2:
  dp[2] = windowSum / 10 = 1.0 / 10 = 0.1
  2 >= K -> result += 0.1 -> result = 0.2

i = 3:
  dp[3] = 0.1 -> result = 0.3

i = 4, 5, 6:
  Each receives dp[i] = 0.1 -> result accumulates to 0.60!

FINAL ANSWER: 0.60 (Exact match!).
```

---

### Trace 2: Gaussian Elimination on a 3-State Cyclic Random Walk

Consider a random walk on three states $\{0, 1, 2\}$:
- State 2 is the **absorbing goal**: $E[2] = 0$.
- State 0 transitions to State 1 with probability $1.0$:
  $$E[0] = 1 + E[1]$$
- State 1 transitions to State 0 with probability $0.5$, and to Goal State 2 with probability $0.5$:
  $$E[1] = 1 + 0.5 \cdot E[0] + 0.5 \cdot E[2] = 1 + 0.5 \cdot E[0] + 0$$

```
System of 2 Linear Equations:
Eq 1:   1.0 * E[0] - 1.0 * E[1] = 1.0
Eq 2:  -0.5 * E[0] + 1.0 * E[1] = 1.0

Matrix Representation [ A | b ]:
[  1.0   -1.0  |  1.0 ]
[ -0.5    1.0  |  1.0 ]

Forward Elimination (Row 2 += 0.5 * Row 1):
[  1.0   -1.0  |  1.0 ]
[  0.0    0.5  |  1.5 ]

Back Substitution:
From Row 2: 0.5 * E[1] = 1.5  ===>  E[1] = 3.0 steps
From Row 1: E[0] - 3.0 = 1.0  ===>  E[0] = 4.0 steps!
```

---

## 5. PRACTICE: Canonical Probability Problems & Comparative Solutions

### Problem 1: New 21 Game ([LeetCode 837] - Medium)

- **Problem Description:** Alice plays a game starting with 0 points. She draws uniformly from $[1, \text{maxPts}]$ while score $< k$. Return the probability that she has $\le n$ points when she stops.
- **Complexity:** $\mathcal{O}(N + \text{maxPts})$ time, $\mathcal{O}(N + \text{maxPts})$ space.

```csharp
public double New21Game(int n, int k, int maxPts) 
{
    if (k == 0 || n >= k + maxPts) return 1.0;

    double[] dp = new double[n + 1];
    dp[0] = 1.0;
    double windowSum = 1.0, res = 0.0;

    for (int i = 1; i <= n; i++) 
    {
        dp[i] = windowSum / maxPts;

        if (i < k) windowSum += dp[i];
        else res += dp[i];

        if (i >= maxPts && i - maxPts < k) 
        {
            windowSum -= dp[i - maxPts];
        }
    }
    return res;
}
```

---

### Problem 2: Knight Probability in Chessboard ([LeetCode 688] - Medium)

- **Problem Description:** Probability a knight remains on an $N \times N$ chessboard after $K$ random moves.
- **Complexity:** $\mathcal{O}(K \cdot N^2)$ time, $\mathcal{O}(N^2)$ space.

```csharp
public double KnightProbability(int n, int k, int row, int column) 
{
    int[][] moves = new int[][]
    {
        new[] {-2,-1}, new[] {-2,1}, new[] {-1,-2}, new[] {-1,2},
        new[] {1,-2}, new[] {1,2}, new[] {2,-1}, new[] {2,1}
    };
    double[,] dp = new double[n, n];
    dp[row, column] = 1.0;

    for (int s = 0; s < k; s++) 
    {
        double[,] next = new double[n, n];
        for (int r = 0; r < n; r++) 
        {
            for (int c = 0; c < n; c++) 
            {
                if (dp[r, c] == 0) continue;
                double p = dp[r, c] / 8.0;
                foreach (var m in moves) 
                {
                    int nr = r + m[0], nc = c + m[1];
                    if (nr >= 0 && nr < n && nc >= 0 && nc < n) 
                    {
                        next[nr, nc] += p;
                    }
                }
            }
        }
        dp = next;
    }

    double total = 0;
    for (int r = 0; r < n; r++)
        for (int c = 0; c < n; c++)
            total += dp[r, c];

    return total;
}
```

---

## 6. CONNECT: Network Packet Retransmission Backoff & Distributed Consensus Rounds

### 1. Network Packet Retransmission & Exponential Backoff (Wi-Fi 802.11 CSMA/CA)

In computer networking and wireless communications (Ethernet CSMA/CD, Wi-Fi 802.11):
- When two transmitters broadcast simultaneously, packet collision occurs with probability $p$.
- Transmitters apply **Binary Exponential Backoff**:
  - Attempt 1: Wait random slots in $[0, 2^1 - 1]$.
  - Attempt $k$: Wait random slots in $[0, 2^k - 1]$.
  - Max retries: 16 (after which packet is dropped).
- Network protocol engineers model this exact problem as **Expected Value Dynamic Programming on a Markov Chain**:
  - What is the expected latency to successfully deliver a frame?
  - What is the expected packet drop rate under traffic density $\lambda$?
  - Because backoff stages form an absorbing Markov chain, firmware network controllers calculate optimal contention window sizes using expected value recursions.

```
PACKET RETRANSMISSION MARKOV STAGE:
Stage 0 (CW=16) --[p]--> Stage 1 (CW=32) --[p]--> Stage 2 (CW=64) ... --> Dropped
   | (1-p)                  | (1-p)                  | (1-p)
   v                        v                        v
 Success (Latency 0)      Success (Latency 1)      Success (Latency 2)
Expected Delay = sum_k ( p^k * (1 - p) * ExpectedWait(k) )
```

---

### 2. Distributed Consensus Leader Election (Raft & Paxos Stochastic Quorum)

In distributed consensus algorithms (Raft, Multi-Paxos, etcd):
- When a cluster leader fails, multiple follower nodes wake up and initiate split-vote election rounds.
- Each candidate chooses a randomized election timeout $\tau \in [150\text{ ms}, 300\text{ ms}]$.
- Under network packet jitter and packet loss probability $q$:
  - What is the probability of a split-vote stalemate?
  - What is the **expected number of election rounds** before a unique leader wins a quorum of votes?
- Distributed systems architects use Expected Value DP to tune heartbeat intervals and election timeout bounds, guaranteeing that clusters achieve quorum within 1–2 rounds with $99.999\%$ probability.

---

## 7. CHECKPOINT: Comprehensive Self-Assessment & Mastery Key

### Technical Verification Questions

#### Question 1
What is the mathematical definition of the expected number of steps $E[u]$ to reach a terminal goal from non-terminal state $u$?
- **A)** $E[u] = \max_{v} E[v]$
- **B)** $E[u] = 1 + \sum_{v} P(u \to v) \cdot E[v]$
- **C)** $E[u] = \prod_{v} P(u \to v)$
- **D)** $E[u] = \frac{1}{E[u-1]}$

#### Question 2
What is the base condition for the terminal goal state $G$ in an expected steps dynamic program?
- **A)** $E[G] = 1$
- **B)** $E[G] = 0$
- **C)** $E[G] = \infty$
- **D)** $E[G] = -1$

#### Question 3
How do you determine whether an expected value problem can be solved using standard backward dynamic programming or requires Gaussian elimination?
- **A)** If the number of states is greater than 100, use DP.
- **B)** If the state transition graph is a Directed Acyclic Graph (DAG), use topological DP; if the graph contains cycles or revisitable states, formulate a system of linear equations and solve via Gaussian Elimination.
- **C)** Gaussian elimination is only used for sorting.
- **D)** Dynamic programming is only used when probabilities are integers.

#### Question 4
In [LeetCode 837] (New 21 Game), why does naive dynamic programming take $\mathcal{O}(K \cdot W)$ time, and how does sliding window optimization improve it?
- **A)** Naive DP uses recursion; sliding window converts it to binary search.
- **B)** Naive DP recalculates the sum of the previous $W$ terms in $\mathcal{O}(W)$ operations per step; sliding window maintains a running scalar sum, adding the newest term and subtracting the oldest in $\mathcal{O}(1)$ time, yielding $\mathcal{O}(N + W)$ total time.
- **C)** Naive DP runs on the GPU.
- **D)** Sliding window eliminates probability division.

#### Question 5
In [LeetCode 837], why are values $\text{dp}[i]$ where $i \ge K$ excluded from entering `windowSum`?
- **A)** Because scores $\ge K$ cause array out-of-bounds errors.
- **B)** Because Alice stops drawing the moment her score reaches or exceeds $K$; no future card draws can ever originate from a score $\ge K$.
- **C)** Because scores $\ge K$ are negative.
- **D)** Because cards cannot have values greater than $K$.

#### Question 6
In Reachability Probability problems, why does probability mass flow forward from source to target, while in Expected Steps problems, values flow backward from target to source?
- **A)** Because probability is always positive and expected value is always negative.
- **B)** In probability reachability, the initial condition is known at the starting state ($P[\text{start}] = 1$); in expected steps, the boundary condition is known at the target goal ($E[\text{Goal}] = 0$), requiring backward induction.
- **C)** Because forward DP runs in $\mathcal{O}(N)$ while backward DP runs in $\mathcal{O}(N^2)$.
- **D)** It is a convention with no mathematical difference.

#### Question 7
In Gaussian Elimination for a cyclic Markov chain with $V$ states, what is the computational time complexity?
- **A)** $\mathcal{O}(V)$
- **B)** $\mathcal{O}(V \log V)$
- **C)** $\mathcal{O}(V^2)$
- **D)** $\mathcal{O}(V^3)$

#### Question 8
What does Partial Pivoting prevent during Gaussian Elimination on a Markov matrix?
- **A)** It prevents dividing by zero or very small numbers, avoiding severe numerical instability and floating-point roundoff amplification.
- **B)** It sorts the matrix in alphabetical order.
- **C)** It reduces memory consumption to $\mathcal{O}(1)$.
- **D)** It guarantees the matrix has only positive integers.

#### Question 9
In [LeetCode 688] (Knight Probability), how is the knight falling off the chessboard modeled?
- **A)** By throwing an exception.
- **B)** By letting the probability mass of moves landing off the board disappear from the DP table (absorbed by an implicit terminal loss state).
- **C)** By wrapping the knight around to the opposite side of the board.
- **D)** By bouncing the knight back to its previous position.

#### Question 10
In wireless networking (Wi-Fi CSMA/CA), how is Expected Value DP used in protocol design?
- **A)** To encrypt passwords over WPA3.
- **B)** To calculate the expected frame transmission delay and collision rates across exponential backoff contention windows, optimizing channel throughput.
- **C)** To compress video streams over HTTP.
- **D)** To allocate IP addresses via DHCP.

---

### Mastery Key & Detailed Explanations

1. **B is correct.** Linearity of Expectation states that the expected cost from $u$ is the immediate cost (1 step) plus the probability-weighted sum of the expected costs from all accessible neighbors $v$.
2. **B is correct.** When you are already standing at the destination, zero additional steps are required to reach the destination ($E[\text{Goal}] = 0$).
3. **B is correct.** DAGs possess an intrinsic topological ordering allowing linear DP passes. Cycles create recursive self-dependencies ($E[u]$ depends on $E[v]$ and vice versa) that require solving an $N \times N$ linear system via Gaussian Elimination.
4. **B is correct.** At each step, the transition is the average of the last $W$ probabilities. A sliding window adds $\text{dp}[i-1]$ and subtracts $\text{dp}[i-W-1]$ in $\mathcal{O}(1)$ time.
5. **B is correct.** The rules specify that the game terminates when points reach $K$. A score $\ge K$ can never be the departure point for another draw.
6. **B is correct.** Initial conditions dictate propagation direction: known starting probabilities push forward, while known target zero-costs pull backward.
7. **D is correct.** Forward elimination on an augmented $V \times (V+1)$ matrix performs $\approx \frac{V^3}{3}$ multiplications and subtractions, giving $\mathcal{O}(V^3)$ complexity.
8. **A is correct.** Dividing by near-zero pivot elements causes catastrophic floating-point cancellation. Swapping with the largest magnitude row in the column ensures numerical stability.
9. **B is correct.** Any knight move that lands outside $[0, n-1] \times [0, n-1]$ is simply not added to `nextDp`. The total probability remaining in the matrix represents the probability of survival.
10. **B is correct.** Network firmware calculates expected backoff delay across stochastic collision probabilities to select minimum and maximum contention window sizes that balance throughput and latency.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 250 (Week 36)` |
| **Title** | Week 36 — Day 250: Probability & Expected Value DP: DAG Markov Transitions & Expected Steps to Goal |
| **Phase / Week** | Phase 08 Dynamic Programming — Week 36 Bitmask Dp Tree Dp Digit Dp |
| **Direct Prerequisite** | [day-249-counting-dp-catalan-numbers-unique-bsts-modular](day-249-counting-dp-catalan-numbers-unique-bsts-modular.md) |
| **Primary Concrete Artifacts** | `ProbabilityDpEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `ProbabilityDpEngine`.
- **Prerequisite Math & Syntax Refresher:** Optimal substructure, overlapping subproblems, DAG topological evaluation order, Bellman recurrence equations, and state-space compression (rolling 1D rows).
- **In Scope:** 1D/2D/string/knapsack/interval/bitmask/tree/digit/probability DP, top-down memoization vs bottom-up tabulation, and solution reconstruction.
- **Out of Scope:** Convex-hull / Knuth / Aliens DP optimizations (covered in Phase 14).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** optimal value (or count/probability) over a finite state DAG; **Interface:** `Solve(input)`, `ReconstructPath()`; **Representation:** memo table (`dp[]` / `dp[,]`) or rolling rows (`prev[]`, `curr[]`) + parent pointers; **Implementation:** topological nested loops with explicit base cases.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: subproblem dependency graph must be acyclic (DAG). Distinguish `UNVISITED` sentinel from valid `0` or negative optimal values; specify `INF`/`-INF` sentinels that cannot overflow when incremented.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Time = $(\#\text{states}) \times (\text{avg transitions per state})$. Explicitly flag **pseudopolynomial** complexity (e.g., $O(nW)$ in 0/1 Knapsack is exponential in the bit-length $\log_2 W$ of capacity $W$) and separate table space from rolling-array auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small $4 \times 5$ DP table (e.g., 4 items, capacity 5, or 2 short strings) filled cell-by-cell with transition arrows. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty input, capacity $W = 0$, unreachable target state (`INF`), and all-negative values in Kadane/path DP. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | 0/1 Knapsack iterated forward instead of backward in 1D rolling array (counterexample turning 0/1 into Unbounded Knapsack by reusing an item twice) and large $W = 10^9$ blowing up pseudopolynomial $O(nW)$ memory. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Tabulation invariant: before computing `dp[s]`, every predecessor state `dp[s']` on which `s` depends has already been finalized to its true optimal value.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** No DP framework in .NET BCL; relies on flat `T[]` arrays, `Span<T>`, and `ArrayPool<T>` for rolling-buffer allocation.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Array.cs` (`Array.Fill`, `Array.Copy` for rolling-row resets)
- **Runtime Guarantees, Optimizations & Limitations:** Top-down `Dictionary<State, long>` memoization incurs hashing and boxing overhead; bottom-up flat 1D arrays (`dp[i * stride + j]`) or rolling rows (`prev`/`curr`) eliminate GC allocations and enable hardware prefetching.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Random weights/strings, worst-case full-table evaluation, and sparse reachable states (comparing memoization vs tabulation). |
| **Scaling Sizes (`n`)** | $N \in \{10^2, 10^3, 5 \times 10^3\}$ (or $N \in \{12, 16, 20\}$ for $O(2^N)$ bitmask DP). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `ProbabilityDpEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Flatten 2D `dp[,]` into 1D `T[]`, apply rolling-row space reduction (from $O(NM)$ to $O(\min(N, M))$) when reconstruction isn't needed, and keep inner loops sequential in memory.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
