# 📘 MASTER STUDY PLAN: WEEKS 31–36 — DYNAMIC PROGRAMMING MASTERY (Days 211 to 252)

> **Goal:** Master systematic search over subproblem Directed Acyclic Graphs (DAGs), Bellman's Principle of Optimality, state space representation, top-down memoization, bottom-up topological tabulation, rolling array space optimization ($O(N) \to O(1)$ and $O(M \times N) \to O(N)$), Kadane's running extremes, Longest Increasing Subsequence (LIS) with $O(N \log N)$ Patience Sorting, 2D Grid DP & Dungeon Game backward induction, multi-agent state compression, String DP & Levenshtein alignment grids, the complete Knapsack family (0/1 backward sweep, unbounded forward sweep, bounded binary grouping, multi-dimensional), Interval DP with length-based loops and inverse thinking (Burst Balloons), Bitmask DP ($N \le 20$), Tree DP with postorder aggregation, Digit DP with $(idx, tight, leadingZero)$ states, Counting DP & Catalan numbers, and Probability / Expected Value DP.
> **Target Track:** Big Tech Interview Prep (Senior / Staff Software Engineer, C# / .NET CLR & Systems Architecture)
> **Daily Commitment:** ~90–120 minutes per day (42 Days total: Day 211 to Day 252)

---

## 🧭 The 5W1H Master Pedagogical Framework

Every daily session and algorithmic container in this study plan is mastered across all six dimensions of the **5W1H Framework**:
1. **WHO:**
   - *The Candidate:* Articulating state definitions, recurrence relations, base cases, and space optimization guarantees in crisp 20–30s verbal scripts.
   - *The Interviewer:* Evaluating whether the candidate identifies optimal substructure, avoids redundant subproblem computation, chooses the right loop traversal direction, and eliminates memory bloat.
   - *The CLR Runtime / Hardware:* L1/L2 cache locality in row-major vs. column-major iterations, memory compaction from 2D matrices (`int[,]` / `int[][]`) to 1D rolling arrays (`int[]`), avoiding heap allocation thrashing inside inner DP loops, and CPU branch prediction in tight state transitions.
2. **WHAT:**
   - Algorithmic Primitives: Top-Down Memoization, Bottom-Up Tabulation, Rolling Array Reduction, Kadane's Extremes, Patience Sorting Binary Search, Levenshtein Alignment, 0/1 Backward Capacity Sweep, Unbounded Forward Sweep, Interval Length Loops, Bitmask Coordinate Compression, Tree Postorder State Tuples, and Digit DP State Automata.
   - Structural Invariants: Bellman's Principle of Optimality, Subproblem DAG Topological Ordering, Temporal Layering Invariant in Knapsack sweeps, Monotonicity Invariant in LIS `tails[]`, Sub-interval Length Invariant in Interval DP, and Tight Bound Invariant in Digit DP.
   - Misconception Checks: Why DP is NOT just recursion with a cache; why greedy choices fail when local optima do not compose globally; why forward sweep in 0/1 Knapsack causes multiple item use; why looping $i$ then $j$ in Interval DP accesses uncomputed states; why Patience Sorting `tails` array does NOT store the actual LIS subsequence.
3. **WHEN:**
   - **When to Choose:** Problem exhibits **Optimal Substructure** (an optimal solution to the problem contains optimal solutions to subproblems) and **Overlapping Subproblems** (the recursive tree visits identical states repeatedly).
   - **When to Avoid / Failure Modes:** Independent subproblems with zero overlap (use Divide and Conquer, e.g., Merge Sort); problem exhibits the greedy-choice property (greedy algorithm suffices and runs faster); state space is cyclic (requires Gaussian elimination or graph shortest-path algorithms); state dimension is too vast for memory ($W > 10^{12}$ without branch-and-bound relaxation).
4. **WHERE:**
   - **Physical Memory:** Contiguous stack-allocated spans (`Span<int>`), 1D cache-friendly heap arrays vs. multi-dimensional jagged arrays (`int[][]`), bitmask integer registers (`int`, `ulong`) for $O(1)$ state representation.
   - **Production Systems Design:** Relational query planner join-order optimization (System R dynamic programming), text diff tools (Myers diff algorithm / git diff), bioinformatics genomic sequence alignment (Needleman-Wunsch / Smith-Waterman), speech recognition (Viterbi decoding / Hidden Markov Models), network routing (Bellman-Ford distance vector), and financial portfolio asset allocation.
5. **WHY:**
   - Core motivation: Collapsing exponential $O(2^N)$ or $O(k^N)$ search trees into polynomial $O(N^k)$ state lattices by memoizing subproblems.
   - Complexity derivations: Cut-and-paste proofs for optimal substructure; proving why backward sweep in 0/1 Knapsack maintains $O(W)$ space; proving why interval DP requires $O(N^3)$ work over $O(N^2)$ states.
6. **HOW:**
   - Standard 5-Step DP Formulation:
     1. Define State Variables $\vec{S}$ clearly.
     2. Identify Base Cases & Boundary Guards.
     3. Derive State Transition Recurrence Equation.
     4. Determine Computation Order (Topological sorting of the DAG).
     5. Apply Space Compression (Rolling variables or arrays).
   - From-scratch C# containers with invariant proofs and automated self-validating tests in `Main()`.

---

## 📋 Standard 7-Section Daily Study Guide Structure

Every daily study guide file adheres strictly to these seven instructional sections:
1. `🧠 TEACH: Concept, Invariants & Memory Architecture` (5W1H Executive Architecture Blueprint + Core Operations 5-Dimension Standard)
2. `⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)` *(for data_structure / algorithm topics)*
3. `🔬 ANALYZE: Mathematical & Systems Complexity` (Proofs, memory locality, GC allocations)
4. `🎬 DEMONSTRATE: Canonical Problem Walkthroughs` (Brute force to optimal progression, visual transition tables)
5. `🏋️ PRACTICE: Guided Exercises & Problem Set` (2–3 targeted practice problems)
6. `🔗 CONNECT: The Pattern Decision Bridge` (Real-world systems design integration)
7. `🎯 Daily Checkpoint Questions` (Diagnostic questions to test conceptual depth)

---

## 🎙️ The 20–30 Second Interview Spoken Drill Protocol

Every daily module equips the learner with a concise verbal articulation script answering:
> *"What is this dynamic programming formulation, what invariant guarantees its correctness, and how does it optimize time and space complexity?"*

### 🎤 Multi-Topic Synthesis Interview Drills (Weeks 31–36 Milestones)

Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill 1: Top-Down Memoization vs. Bottom-Up Tabulation & Space Optimization (Week 31 Milestone)
- **Interviewer Trigger:** *"When would you choose Top-Down Memoization over Bottom-Up Tabulation, and how do you achieve $O(1)$ space in 1D DP?"*
- **Top-Down Memoization:** Natural recursive formulation that explores only reachable states. Ideal when the total state space is sparse or when calculating states on demand saves substantial work. Incurs function call stack frame overhead ($O(N)$ auxiliary stack space) and potential hash table overhead.
- **Bottom-Up Tabulation:** Iterative evaluation in topological order over the subproblem DAG. Eliminates call stack overhead, exhibits near-perfect CPU cache line locality, and enables **State Space Compression**:
- **Space Reduction Invariant:** When state `dp[i]` depends strictly on a constant number of immediately preceding states (e.g. `dp[i-1]` and `dp[i-2]`), we discard the full array and maintain two scalar registers (`prev2`, `prev1`), reducing space from $O(N)$ to strictly $O(1)$!

#### Synthesis Drill 2: 2D Grid Path DP vs. Reverse Dynamic Programming (Week 32 Milestone)
- **Interviewer Trigger:** *"How do you decide between forward DP and reverse backward-induction DP in 2D grid problems?"*
- **Forward Grid DP (e.g. Unique Paths, Min Path Sum):** Subproblem optimal value at $(r, c)$ depends only on paths starting from the origin $(0, 0)$ and reaching $(r, c)$. The future choices do not alter the validity of past costs.
- **Reverse DP / Backward Induction (e.g. Dungeon Game):** When the feasibility of entering a cell depends on constraints downstream (e.g., knight health must stay $\ge 1$ until the princess is reached), forward DP fails because optimal substructure is violated.
- **The Reverse Invariant:** Define `dp[r][c]` as the minimum health required *upon entering cell $(r, c)$* to successfully reach the destination. Subproblems now satisfy Bellman's Principle of Optimality: `dp[r][c] = max(1, min(dp[r+1][c], dp[r][c+1]) - dungeon[r][c])`.

#### Synthesis Drill 3: Sequence Alignment: LCS vs. Levenshtein Edit Distance (Week 33 Milestone)
- **Interviewer Trigger:** *"What structural invariants differentiate Longest Common Subsequence from Edit Distance?"*
- **Longest Common Subsequence (LCS):** Evaluates shared characters without modification. When characters match ($s_1[i-1] == s_2[j-1]$), we strictly advance diagonally: `1 + dp[i-1][j-1]`. When they mismatch, we branch on deleting from $s_1$ or $s_2$: `max(dp[i-1][j], dp[i][j-1])`.
- **Edit Distance (Levenshtein):** Measures transformation cost under three primitive operations: Insertion, Deletion, and Substitution. When characters match, cost is `dp[i-1][j-1]`. When they mismatch, we take `1 + min(replace, delete, insert)`.
- **Space Optimization Invariant:** Both 2D tables can be compressed to $O(\min(M, N))$ space using a 1D rolling array, maintaining a single scalar variable `diagonal` to preserve the overwritten top-left cell `dp[i-1][j-1]`.

#### Synthesis Drill 4: Knapsack Directionality: 0/1 Backward Sweep vs. Unbounded Forward Sweep (Week 34 Milestone)
- **Interviewer Trigger:** *"Why does the loop traversal direction dictate whether a knapsack DP is 0/1 or Unbounded?"*
- **0/1 Knapsack (Single Use per Item):** We must iterate capacity **BACKWARD** from $W$ down to $w_i$. Because index $w - w_i$ is smaller than $w$, `dp[w - w_i]` has not been modified in the current item's loop; it still stores the optimal value from the previous item $i-1$, strictly preventing item $i$ from being selected multiple times.
- **Unbounded Knapsack (Infinite Use per Item):** We must iterate capacity **FORWARD** from $w_i$ up to $W$. Because `dp[w - w_i]` is updated before `dp[w]` in the current pass, `dp[w]` can build upon a state that already included item $i$, naturally permitting unlimited reuse.
- **The Temporal Invariant:** Sweeping backward preserves the boundary between time step $i-1$ and time step $i$ within a single 1D array.

#### Synthesis Drill 5: Interval DP Split Optimization & Inverse Thinking (Week 35 Milestone)
- **Interviewer Trigger:** *"What is the core structural invariant of Interval DP, and how does 'Inverse Thinking' solve Burst Balloons?"*
- **Interval DP Invariant:** States are defined over continuous subarrays $[i \dots j]$. The outer loop **MUST** iterate over interval length $L = 2 \dots N$. This guarantees all sub-intervals of length $< L$ are solved before evaluating interval $[i \dots j]$, preserving the bottom-up topological dependency order.
- **The Burst Balloons Inverse Breakthrough:** Choosing the *first* balloon to burst creates coupled subproblems because bursting balloon $k$ connects $k-1$ and $k+1$.
- **Inverse Invariant:** We choose the **LAST** balloon to burst in interval $(i \dots j)$. Because balloon $k$ is the last survivor, sub-intervals $(i \dots k)$ and $(k \dots j)$ are completely independent, and balloon $k$ is strictly multiplied by the fixed boundaries $nums[i] \cdot nums[k] \cdot nums[j]$!

#### Synthesis Drill 6: State-Compressed DP: Bitmask vs. Tree vs. Digit DP (Week 36 Milestone)
- **Interviewer Trigger:** *"How do you approach non-linear state spaces like graphs, trees, and numeric digit ranges?"*
- **Bitmask DP:** Compresses subset inclusion into an integer bitmask ($N \le 20$). Formulates Traveling Salesperson Problem (TSP) in $O(N^2 \cdot 2^N)$ rather than $O(N!)$, using bitwise operators (`mask | (1 << i)`) for $O(1)$ state transitions.
- **Tree DP:** Exploits the acyclic property of trees. Uses DFS postorder traversal to aggregate child state tuples $\langle \text{include}, \text{exclude} \rangle$ into parent nodes in $O(V + E)$ without visited arrays.
- **Digit DP:** Solves range counting queries for $R \le 10^{18}$ via $\text{Count}(R) - \text{Count}(L-1)$. Deploys a 3-state tuple $(idx, tight, leadingZero)$ where the `tight` flag indicates whether digit choices are constrained by the upper bound $R$.

---

## 📐 5W1H Taxonomy: Dynamic Programming & Optimal Substructure

- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definitions:*
    - **Dynamic Programming:** An algorithmic paradigm that solves complex problems by breaking them down into simpler subproblems, solving each subproblem once, and storing their solutions using a memory-based data structure (table or cache).
    - **Bellman's Principle of Optimality:** An optimal policy has the property that whatever the initial state and initial decision are, the remaining decisions must constitute an optimal policy with regard to the state resulting from the first decision.
    - **Optimal Substructure:** A problem exhibits optimal substructure if an optimal solution to the problem contains within it optimal solutions to subproblems.
    - **Overlapping Subproblems:** A recursive decomposition that contains a small number of distinct subproblems that are solved repeatedly.
  - *Misconceptions:*
    - *Misconception 1:* "Every recursive problem with memoization is dynamic programming." **False!** If the subproblem graph contains cycles, memoization can enter infinite recursion or fail without topological ordering or relaxation.
    - *Misconception 2:* "Bottom-up tabulation is always faster than top-down memoization." **Not necessarily!** If only a small fraction of the total state space is reachable, top-down computes only reachable states, whereas tabulation might evaluate all $M \times N$ states.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Eliminates the catastrophic exponential $O(2^N)$ explosion of naive recursion by storing computed sub-solutions, reducing time complexity to the product of state space size and transition cost ($O(|\text{States}| \times |\text{Transitions}|)$).
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Optimization (min/max), Counting (total ways modulo $10^9+7$), Feasibility (can reach target), Subsequences, Partitioning.
  - *Signal Words:* "Minimum cost to reach...", "Maximum profit from...", "Number of distinct ways to...", "Longest valid subsequence".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Memory Models:* CLR Managed Heap 1D/2D arrays, stack-allocated `Span<T>` for zero-allocation hot paths, primitive bitmask integers in CPU registers (`uint`, `ulong`).
  - *Production Systems:* SQL join order optimizers, git Myers diff engine, HMM speech recognition decoders, genome alignment pipelines, AWS routing engines.
- **5. WHO (20–30s Interview Spoken Drill Script):**
  - *Spoken Script:* "I identify that this problem exhibits optimal substructure and overlapping subproblems. I formulate the state space as a directed acyclic graph, define base cases at the boundary, and derive the recurrence relation. By applying bottom-up tabulation, I evaluate states in topological order and compress the auxiliary space to $O(1)$ or $O(N)$ using rolling registers."
- **6. HOW (Operations, Implementation & State Trace):**
  - *Complexity Profile:* 1D DP: $O(N)$ time, $O(1)$ space; 2D Grid/String: $O(M \cdot N)$ time, $O(\min(M, N))$ space; Knapsack: $O(N \cdot W)$ time, $O(W)$ space; Interval DP: $O(N^3)$ time, $O(N^2)$ space; Bitmask DP: $O(N^2 \cdot 2^N)$ time, $O(N \cdot 2^N)$ space.

---

## ⚖️ Architectural Comparison: Dynamic Programming Family Matrix

| DP Family | State Representation | Transition Mechanics | Time Complexity | Auxiliary Space (Naive) | Auxiliary Space (Optimized) | Canonical Archetypes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1D Linear DP** | `dp[i]` | Depends on $k$ immediate neighbors | $O(N)$ | $O(N)$ | $\mathbf{O(1)}$ | House Robber, Climbing Stairs |
| **Running Extremes** | `currMax`, `currMin` | Dual tracking with sign flip | $O(N)$ | $O(N)$ | $\mathbf{O(1)}$ | Kadane, Max Product Subarray |
| **Patience Sorting** | `tails[len]` | Binary search replacement | $\mathbf{O(N \log N)}$ | $O(N)$ | $O(N)$ | Longest Increasing Subsequence |
| **2D Grid DP** | `dp[r][c]` | Cell + min/max of adjacent | $O(M \times N)$ | $O(M \times N)$ | $\mathbf{O(N)}$ | Min Path Sum, Unique Paths |
| **Reverse Grid DP** | `dp[r][c]` | Backward induction from exit | $O(M \times N)$ | $O(M \times N)$ | $\mathbf{O(N)}$ | Dungeon Game |
| **Multi-Agent Grid**| `dp[t][c1][c2]` | Step-synchronized traversal | $O(N^3)$ | $O(N^3)$ | $O(N^2)$ | Cherry Pickup I & II |
| **String Alignment**| `dp[i][j]` | Match: diag; Mismatch: branch | $O(M \times N)$ | $O(M \times N)$ | $\mathbf{O(\min(M, N))}$ | LCS, Edit Distance |
| **0/1 Knapsack** | `dp[w]` | Backward capacity sweep | $O(N \cdot W)$ | $O(N \cdot W)$ | $\mathbf{O(W)}$ | Partition Equal Subset Sum |
| **Unbounded Knapsack**| `dp[w]` | Forward capacity sweep | $O(N \cdot W)$ | $O(N \cdot W)$ | $\mathbf{O(W)}$ | Coin Change I & II |
| **Bounded Knapsack**| `dp[w]` | Binary grouping decomposition | $O(W \sum \log C_i)$ | $O(N \cdot W)$ | $\mathbf{O(W)}$ | Resource Allocation |
| **Interval DP** | `dp[i][j]` | Loop by length; split at $k$ | $O(N^3)$ | $O(N^2)$ | $O(N^2)$ | Burst Balloons, Matrix Chain |
| **Bitmask DP** | `dp[mask][u]` | Next node bitwise inclusion | $O(N^2 \cdot 2^N)$ | $O(N \cdot 2^N)$ | $O(N \cdot 2^N)$ | Traveling Salesperson (TSP) |
| **Tree DP** | `dp[u] = <inc, exc>`| Postorder DFS aggregation | $O(V + E)$ | $O(H)$ stack | $O(H)$ stack | Binary Tree Max Path Sum |
| **Digit DP** | `dp[idx][tight][zero]`| DFS digit placement bound | $O(D \cdot 10 \cdot 2)$ | $O(D)$ table | $O(D)$ table | Numbers With Repeated Digits |

---

## 📅 The 6-Week / 42-Day Execution Roadmap (Days 211 to 252)

---

### 🟢 WEEK 31: 1D Linear Dynamic Programming & Kadane's Variants (Days 211–217)
*Theme: Overlapping subproblems, state space reduction, running extremes, and patience sorting.*

#### Day 211: 1D Dynamic Programming Foundations: Memoization vs. Tabulation & State Space Reduction
- [x] **Theory:** The Foundational DP Axioms:
  - Optimal Substructure: Cut-and-paste proof.
  - Overlapping Subproblems: Counting repeated tree evaluations in naive Fibonacci ($2^N \to N$).
  - Bellman's Principle of Optimality: Sub-decisions must be optimal regardless of prior states.
  - Top-down memoization (recursion + memo table) vs. Bottom-up tabulation (iterative array).
  - **State Space Reduction:** Converting $O(N)$ memory arrays to $O(1)$ scalar rolling registers (`prev2`, `prev1`, `curr`).
- [x] **From-Scratch Container:** `LinearDpEngine<TState, TResult>` benchmarking top-down vs bottom-up vs $O(1)$ memory.
- [x] **Core Problems:**
  - [LeetCode 70] Climbing Stairs (Easy)
  - [LeetCode 746] Min Cost Climbing Stairs (Easy)
- [x] **Daily Checkpoint:** Prove via mathematical induction why Fibonacci/Climbing Stairs only requires two prior states, reducing auxiliary space from $O(N)$ to $O(1)$.

#### Day 212: Classic Recurrences: House Robber I & II, Non-Adjacent States & Circular Ring Topologies
- [x] **Theory:** Non-Adjacent State Transitions:
  - Recurrence: `dp[i] = max(dp[i-1], dp[i-2] + nums[i])`.
  - Circular Array De-coupling: In a circular street ([LC 213]), houses 0 and $N-1$ are adjacent.
  - The Decoupling Proof: The optimal solution either excludes house 0 (range $[1 \dots N-1]$) or excludes house $N-1$ (range $[0 \dots N-2]$).
  - Solving two independent linear DP subproblems yields the exact circular optimum without circular recursion.
- [x] **From-Scratch Container:** `HouseRobberEngine` with linear and circular solvers and path reconstruction.
- [x] **Core Problems:**
  - [LeetCode 198] House Robber (Medium)
  - [LeetCode 213] House Robber II (Medium)
- [x] **Daily Checkpoint:** Why can a circular array DP problem always be decomposed into two independent linear DP subproblems?

#### Day 213: Kadane's Algorithm Masterclass: Maximum Subarray, Minimum Subarray & Circular Invariants
- [x] **Theory:** Contiguous Subarray Optimization:
  - Kadane's Invariant: The maximum subarray ending at $i$ either extends the subarray ending at $i-1$ or starts fresh at $i$:
    $$\text{currentMax} = \max(\text{nums}[i], \text{currentMax} + \text{nums}[i])$$
  - Circular Subarray Sum ([LC 918]):
    - Case 1: Max subarray does not wrap (standard Kadane `maxSum`).
    - Case 2: Max subarray wraps across boundaries $\implies \text{totalSum} - \text{minSubarraySum}$.
  - The All-Negative Trap: If all numbers are negative, `totalSum == minSum`, which makes `totalSum - minSum == 0` (empty subarray). Returning `maxSum` is mandatory.
- [x] **From-Scratch Container:** `KadaneVariantsEngine` computing max subarray, min subarray, circular max, and bounded-length subarray.
- [x] **Core Problems:**
  - [LeetCode 53] Maximum Subarray (Medium)
  - [LeetCode 918] Maximum Sum Circular Subarray (Medium)
- [x] **Daily Checkpoint:** Explain the mathematical proof showing why `totalSum - minSubarraySum` yields the maximum wrapping circular subarray.

#### Day 214: Maximum Product Subarray: Tracking Dual Running Extremes (Min & Max with Sign Flips)
- [x] **Theory:** Non-Monotonic Multiplicative Transitions:
  - Why standard Kadane fails: Multiplying a large negative number by a negative number yields a large positive number.
  - The Dual Running Extremes Invariant: Maintain both `currentMax` and `currentMin` simultaneously at every index $i$:
    $$\text{newMax} = \max(x, \text{prevMax} \cdot x, \text{prevMin} \cdot x)$$
    $$\text{newMin} = \min(x, \text{prevMax} \cdot x, \text{prevMin} \cdot x)$$
  - Handling zeros: Zeros reset running products to zero, allowing fresh subarrays to start at $i+1$.
- [x] **From-Scratch Container:** `DualExtremeProductEngine` with full path reconstruction.
- [x] **Core Problems:**
  - [LeetCode 152] Maximum Product Subarray (Medium)
- [x] **Daily Checkpoint:** Why does the standard single-variable Kadane algorithm fail on product subarrays, and what invariant guarantees correctness when tracking both running min and max?

#### Day 215: Longest Increasing Subsequence (LIS): O(N²) DP Recurrence vs. O(N log N) Patience Sorting
- [x] **Theory:** Subsequence Monotonicity:
  - Quadratic DP: `dp[i] = 1 + max_{j < i, nums[j] < nums[i]}(dp[j])` in $O(N^2)$ time.
  - Aldous & Diaconis's Patience Sorting card game algorithm ($O(N \log N)$):
  - Maintain array `tails[]` where `tails[len - 1]` stores the smallest ending element of all increasing subsequences of length `len`.
  - Proof of Monotonicity: `tails[]` is strictly increasing, allowing binary search (`Array.BinarySearch` / `lower_bound`) in $O(\log N)$ per element.
  - The Subsequence Trap: Why `tails[]` gives the exact length of the LIS, but does NOT contain the actual subsequence elements.
- [x] **From-Scratch Container:** `LongestIncreasingSubsequenceSolver` implementing both $O(N^2)$ and $O(N \log N)$ with subsequence reconstruction.
- [x] **Core Problems:**
  - [LeetCode 300] Longest Increasing Subsequence (Medium)
- [x] **Daily Checkpoint:** Prove why the `tails` array in Patience Sorting is always strictly sorted, and explain why the elements in `tails` do NOT necessarily form a valid LIS.

#### Day 216: Russian Doll Envelopes & Advanced LIS Reductions (Multi-Dimensional Coordinate Sorting)
- [x] **Theory:** Multi-Dimensional Nesting Reductions:
  - Russian Doll Envelopes ([LC 354]): Envelope $(w_1, h_1)$ fits in $(w_2, h_2) \iff w_1 < w_2 \land h_1 < h_2$.
  - The Sorting Invariant:
    1. Sort width ascending: $w_1 \le w_2 \le \dots \le w_N$.
    2. For equal widths ($w_i == w_j$), sort height **descending**: $h_i \ge h_j$!
  - Why descending height? Guarantees that at most one envelope of a given width can be selected in 1D LIS, enforcing the strict inequality $w_1 < w_2$ without multi-dimensional segment trees!
- [x] **From-Scratch Container:** `RussianDollEnvelopeSolver` reducing 2D nesting to 1D Patience Sorting.
- [x] **Core Problems:**
  - [LeetCode 354] Russian Doll Envelopes (Hard)
  - [LeetCode 673] Number of Longest Increasing Subsequences (Medium)
- [x] **Daily Checkpoint:** Why does sorting equal-width envelopes in descending order of height allow us to directly apply 1D LIS on heights without violating the strict width inequality?

#### Day 217: Week 31 Synthesis, Jump Game Series & 45-Minute Timed Interview Drill
- [x] 🎙️ **Multi-Topic Spoken Synthesis Drill (≤ 60s):** Comparing Memoization vs. Tabulation, Kadane's Extremes, and LIS Patience Sorting.
- [x] **Timed Practice Drill (45 Mins):**
  - Challenge A (20 Mins): [LeetCode 45] Jump Game II (Medium - Greedy BFS vs DP)
  - Challenge B (25 Mins): [LeetCode 91] Decode Ways (Medium - 1D DP with valid digit ranges)
- [x] **Systems Architecture:**
  - Designing a distributed rate-limiter sliding window using 1D rolling array accumulators.
- [x] **Daily Checkpoint:** In Jump Game II, contrast the $O(N)$ greedy range-expansion approach with the $O(N^2)$ dynamic programming recurrence.

---

### 🟢 WEEK 32: 2D Grid & Matrix Path Dynamic Programming (Days 218–224)
*Theme: Multi-dimensional state spaces, boundary conditions, directionality, and spatial memory compression.*

#### Day 218: 2D Grid DP Foundations: Unique Paths, Obstacle Grids & Directional DAGs
- [x] **Theory:** 2D Lattices as Directed Acyclic Graphs:
  - State Definition: `dp[r][c] = dp[r-1][c] + dp[r][c-1]`.
  - Boundary Conditions: Initializing row 0 and col 0; handling obstacle grids where `grid[r][c] == 1 \implies dp[r][c] = 0`.
  - Space Optimization: Reducing 2D grid $O(M \times N)$ to 1D rolling array $O(N)$ via `dp[c] = dp[c] + dp[c-1]`.
- [x] **From-Scratch Container:** `GridPathEngine` supporting obstacles and 1D space compression.
- [x] **Core Problems:**
  - [LeetCode 62] Unique Paths (Medium)
  - [LeetCode 63] Unique Paths II (Medium)
- [x] **Daily Checkpoint:** Write the exact 1D rolling array loop that computes Unique Paths in $O(N)$ auxiliary memory and explain what `dp[c]` and `dp[c-1]` represent before the assignment.

#### Day 219: Minimum / Maximum Path Sum: Boundary Conditions, In-Place Matrix DP & Space Reduction
- [x] **Theory:** Additive Path Optimization:
  - Recurrence: `dp[r][c] = grid[r][c] + min(dp[r-1][c], dp[r][c-1])`.
  - In-Place Matrix Mutation: Mutating `grid[r][c]` directly to achieve $O(1)$ auxiliary space when caller permits.
  - Cache Locality: Row-major iteration (`for r ... for c`) vs Column-major iteration in CLR managed 2D arrays (`int[,]` vs `int[][]`).
- [x] **From-Scratch Container:** `MinPathSumSolver` supporting immutable rolling-array and in-place modes.
- [x] **Core Problems:**
  - [LeetCode 64] Minimum Path Sum (Medium)
- [x] **Daily Checkpoint:** Contrast the cache line utilization of jagged arrays (`int[][]`) versus rectangular 2D arrays (`int[,]`) in .NET CLR when running 2D grid DP.

#### Day 220: Dungeon Game & Reverse-Direction Dynamic Programming (Knight's Health Invariants)
- [x] **Theory:** Backward Induction / Reverse Dynamic Programming:
  - Forward DP Failure: Starting from $(0, 0)$ and tracking maximum remaining health violates optimal substructure because future survival depends on current health.
  - Reverse DP: Defining state from destination $(M-1, N-1)$ backward to entrance $(0, 0)$:
    $$\text{dp}[r][c] = \max(1, \min(\text{dp}[r+1][c], \text{dp}[r][c+1]) - \text{dungeon}[r][c])$$
  - Boundary Guards: Setting dummy outer boundary cells to $\infty$ except target exit.
- [x] **From-Scratch Container:** `ReverseGridDpEngine` solving Dungeon Game with full health trajectory backtracking.
- [x] **Core Problems:**
  - [LeetCode 174] Dungeon Game (Hard)
- [x] **Daily Checkpoint:** Formally prove why standard forward DP from $(0, 0)$ fails for Dungeon Game, and why backward induction from $(M-1, N-1)$ satisfies Bellman's Principle of Optimality.

#### Day 221: Maximal Square & Maximal Rectangle: DP Sub-Square Expansion vs. Monotonic Stack
- [x] **Theory:** Geometric Sub-matrix Expansion:
  - Sub-Square Invariant: A square of size $k$ ending at $(r, c)$ requires squares of size $k-1$ at $(r-1, c)$, $(r, c-1)$, and $(r-1, c-1)$:
    $$\text{dp}[r][c] = 1 + \min(\text{dp}[r-1][c], \text{dp}[r][c-1], \text{dp}[r-1][c-1])$$
  - Maximal Rectangle ([LC 85]): Compressing matrix rows into histogram bar heights and applying Monotonic Stack ([LC 84]) to achieve $O(M \times N)$ total time.
- [x] **From-Scratch Container:** `MaximalGeometrySolver` implementing square DP and histogram reduction rectangle solver.
- [x] **Core Problems:**
  - [LeetCode 221] Maximal Square (Medium)
  - [LeetCode 85] Maximal Rectangle (Hard)
- [x] **Daily Checkpoint:** Prove geometrically why the minimum of top, left, and top-left neighbor square sizes determines the maximum square ending at $(r, c)$.

#### Day 222: Multi-Agent Grid DP: Cherry Pickup I & II (Simultaneous Traversal State Compression)
- [x] **Theory:** Dual-Path Simultaneous Traversal:
  - Greedy Sequential Failure: Running path 1 then path 2 greedily fails because path 1 choices destroy optimal opportunities for path 2.
  - Step Synchronization: Both agents advance synchronously at step $t$:
    $$r_1 + c_1 = r_2 + c_2 = t \implies c_2 = r_1 + c_1 - r_2$$
  - Compressing 4D state $(r_1, c_1, r_2, c_2)$ into 3D state $(t, c_1, c_2)$ or $(r_1, c_1, r_2)$.
  - Single Cherry Collection: When $r_1 == r_2 \land c_1 == c_2$, add cherry value once only.
- [x] **From-Scratch Container:** `MultiAgentGridDpEngine` supporting Cherry Pickup I & II.
- [x] **Core Problems:**
  - [LeetCode 741] Cherry Pickup (Hard)
  - [LeetCode 1463] Cherry Pickup II (Hard)
- [x] **Daily Checkpoint:** Explain how step synchronization ($t = r_1 + c_1 = r_2 + c_2$) eliminates one entire dimension from the multi-agent state space.

#### Day 223: Triangle, Minimum Falling Path Sum & Rolling Array Memory Optimizations
- [x] **Theory:** Variable-Width Grid Lattices:
  - Bottom-Up reduction: Merging leaf rows upward into the root: `dp[r][c] = triangle[r][c] + min(dp[r+1][c], dp[r+1][c+1])`.
  - In-place row compression: Mutating the bottom row upwards eliminates all auxiliary space ($O(1)$ space).
  - Minimum Falling Path Sum ([LC 931]): Left, middle, right parent branches.
- [x] **From-Scratch Container:** `TriangularGridSolver` with bottom-up in-place reduction.
- [x] **Core Problems:**
  - [LeetCode 120] Triangle (Medium)
  - [LeetCode 931] Minimum Falling Path Sum (Medium)
- [x] **Daily Checkpoint:** Why is bottom-up DP structurally cleaner than top-down DP for triangle path problems?

#### Day 224: Week 32 Synthesis, 2D Grid State Transition Matrix & 45-Minute Timed Interview Drill
- [x] 🎙️ **Multi-Topic Spoken Synthesis Drill (≤ 60s):** Comparing Forward Grid DP, Reverse Health DP, and Multi-Agent Simultaneous State Compression.
- [x] **Timed Practice Drill (45 Mins):**
  - Challenge A (20 Mins): [LeetCode 64] Minimum Path Sum (Medium)
  - Challenge B (25 Mins): [LeetCode 174] Dungeon Game (Hard)
- [x] **Systems Architecture:**
  - Spatial cost routing in microservice delivery lattices (robot path planning on warehouse grids).
- [x] **Daily Checkpoint:** How do you mathematically guarantee that in-place grid mutation does not overwrite cells needed by future state transitions in the same row?

---

### 🟢 WEEK 33: String DP, Longest Common Subsequence & Edit Distance (Days 225–231)
*Theme: Sequence alignment, dual-index transitions, string transformations, and non-deterministic matching.*

#### Day 225: Longest Common Subsequence (LCS): 2D State Space, Match/Mismatch Recurrences & Path Reconstruction
- [x] **Theory:** Dual-Sequence Character Matching:
  - Recurrence:
    $$\text{dp}[i][j] = \begin{cases} 1 + \text{dp}[i-1][j-1], & \text{if } s_1[i-1] == s_2[j-1] \\ \max(\text{dp}[i-1][j], \text{dp}[i][j-1]), & \text{otherwise} \end{cases}$$
  - Boundary Invariants: Row 0 and Col 0 represent empty prefix strings ($\text{dp}[0][j] = \text{dp}[i][0] = 0$).
  - Full Subsequence Reconstruction: Backtracking from $(M, N)$ along choice gradients in $O(M + N)$.
- [x] **From-Scratch Container:** `LongestCommonSubsequenceEngine` with tabular solver, rolling array solver, and backtracking string builder.
- [x] **Core Problems:**
  - [LeetCode 1143] Longest Common Subsequence (Medium)
  - [LeetCode 583] Delete Operation for Two Strings (Medium)
- [x] **Daily Checkpoint:** Why do matching characters only look at the diagonal `dp[i-1][j-1]` while non-matching characters take the maximum of up and left?

#### Day 226: Edit Distance (Levenshtein Distance): Insert, Delete, Replace Mechanics & Alignment Visualizations
- [x] **Theory:** Levenshtein Transformation Metric:
  - Recurrence:
    $$\text{dp}[i][j] = \begin{cases} \text{dp}[i-1][j-1], & s_1[i-1] == s_2[j-1] \\ 1 + \min(\text{dp}[i-1][j-1] \text{ [replace]}, \text{dp}[i-1][j] \text{ [delete]}, \text{dp}[i][j-1] \text{ [insert]}), & \text{mismatch} \end{cases}$$
  - Rolling Array Space Optimization: Preserving the top-left diagonal cell using a single temporary variable `diag`.
- [x] **From-Scratch Container:** `LevenshteinDistanceEngine` with full edit script generation (diff viewer: Insert, Delete, Retain, Replace).
- [x] **Core Problems:**
  - [LeetCode 72] Edit Distance (Medium/Hard)
  - [LeetCode 161] One Edit Distance (Medium)
- [x] **Daily Checkpoint:** In 1D rolling array space optimization for Edit Distance, why is a temporary scalar variable required to hold the previous diagonal value?

#### Day 227: Distinct Subsequences & String Interleaving: 2D Matching Invariants & Boundary Guards
- [x] **Theory:** Subsequence Counting & String Merging:
  - Distinct Subsequences ([LC 115]): Counting occurrences of $t$ in $s$:
    $$\text{dp}[i][j] = \text{dp}[i-1][j] + (s[i-1] == t[j-1] ? \text{dp}[i-1][j-1] : 0)$$
  - Interleaving String ([LC 97]): Verifying if $s_3$ is an interleaving of $s_1$ and $s_2$ under the $i + j == k$ invariant.
  - Overflow handling using 64-bit unsigned integers (`ulong`).
- [x] **From-Scratch Container:** `StringSequenceCountingEngine` supporting distinct subsequences and interleaving validation.
- [x] **Core Problems:**
  - [LeetCode 115] Distinct Subsequences (Hard)
  - [LeetCode 97] Interleaving String (Medium)
- [x] **Daily Checkpoint:** In Distinct Subsequences, explain why the term `dp[i-1][j]` is always included regardless of whether $s[i-1] == t[j-1]$.

#### Day 228: Palindromic Substrings & Longest Palindromic Subsequence (LPS): Center Expansion vs. 2D DP
- [x] **Theory:** Palindrome Structure:
  - Substring DP: `isPal[i][j] = (s[i] == s[j]) && (j - i < 2 || isPal[i+1][j-1])` ($O(N^2)$ space, or $O(1)$ space with Center Expansion).
  - Subsequence DP: `dp[i][j] = (s[i] == s[j]) ? dp[i+1][j-1] + 2 : max(dp[i+1][j], dp[i][j-1])`.
  - LPS as LCS Reduction: Proving $\text{LPS}(s) \equiv \text{LCS}(s, \text{Reverse}(s))$.
- [x] **From-Scratch Container:** `PalindromicSequenceSolver` implementing 2D interval DP, center expansion, and LCS reduction.
- [x] **Core Problems:**
  - [LeetCode 5] Longest Palindromic Substring (Medium)
  - [LeetCode 516] Longest Palindromic Subsequence (Medium)
  - [LeetCode 647] Palindromic Substrings (Medium)
- [x] **Daily Checkpoint:** Prove why the Longest Palindromic Subsequence of string $s$ equals the Longest Common Subsequence of $s$ and its reverse.

#### Day 229: Wildcard Matching & Regular Expression Matching: Non-Deterministic State Transitions with '*' and '.'
- [x] **Theory:** Non-Deterministic Finite Automata (NFA) via 2D DP:
  - Wildcard Matching ([LC 44]): `*` matches any sequence:
    $$\text{dp}[i][j] = \text{dp}[i-1][j] \text{ (1+ chars)} \lor \text{dp}[i][j-1] \text{ (empty)}$$
  - Regular Expression Matching ([LC 10]): `*` matches 0+ preceding elements:
    $$\text{dp}[i][j] = \text{dp}[i][j-2] \lor (\text{match}(s[i-1], p[j-2]) \land \text{dp}[i-1][j])$$
  - Boundary Initialization with empty string matching.
- [x] **From-Scratch Container:** `RegexDynamicProgrammingEngine` supporting Wildcard and Regex matching.
- [x] **Core Problems:**
  - [LeetCode 44] Wildcard Matching (Hard)
  - [LeetCode 10] Regular Expression Matching (Hard)
- [x] **Daily Checkpoint:** Detail the exact difference in state transitions between the `*` wildcard in [LC 44] and the `*` quantifier in [LC 10].

#### Day 230: Shortest Common Supersequence & Advanced String Reductions
- [x] **Theory:** Supersequence Optimality:
  - Length Formula: $|\text{SCS}(s_1, s_2)| = |s_1| + |s_2| - |\text{LCS}(s_1, s_2)|$.
  - String Construction: Backtracking through the LCS matrix: emitting matches once, emitting non-matches from respective strings.
- [x] **From-Scratch Container:** `ShortestCommonSupersequenceEngine` computing SCS length and constructing optimal strings.
- [x] **Core Problems:**
  - [LeetCode 1092] Shortest Common Supersequence (Hard)
- [x] **Daily Checkpoint:** Prove that the length of the Shortest Common Supersequence equals $|s_1| + |s_2| - |\text{LCS}(s_1, s_2)|$.

#### Day 231: Week 33 Synthesis, String DP Transition Decision Matrix & 45-Minute Timed Interview Drill
- [x] 🎙️ **Multi-Topic Spoken Synthesis Drill (≤ 60s):** Comparing LCS vs Levenshtein vs Regex Non-Deterministic DP transitions.
- [x] **Timed Practice Drill (45 Mins):**
  - Challenge A (20 Mins): [LeetCode 1143] Longest Common Subsequence (Medium)
  - Challenge B (25 Mins): [LeetCode 72] Edit Distance (Hard)
- [x] **Systems Architecture:**
  - Designing a genomic sequence alignment pipeline (Needleman-Wunsch algorithm) for distributed DNA database queries.
- [x] **Daily Checkpoint:** Formally compare the space-time trade-offs of Hirshberg's divide-and-conquer algorithm with standard 2D LCS table reconstruction.

---

### 🟢 WEEK 34: Knapsack DP Architectures (0/1, Unbounded & Multi-Dimensional) (Days 232–238)
*Theme: Capacity constraints, subset selection, sweep direction proofs, and capacity dimensionality.*

#### Day 232: 0/1 Knapsack Masterclass: State Definition, Proof of Backward Sweep & 1D Space Optimization
- [x] **Theory:** Single-Choice Resource Allocation:
  - 2D Recurrence: `dp[i][w] = max(dp[i-1][w], dp[i-1][w - w_i] + v_i)`.
  - The Backward Sweep Invariant:
    - Iterating capacity backward: `for (int w = W; w >= weight[i]; w--)`.
    - Mathematical Proof: In backward iteration, `dp[w - weight[i]]` has not yet been modified during the current item's loop; it strictly contains values from the $(i-1)$-th item prefix, guaranteeing that item $i$ is chosen at most once.
- [x] **From-Scratch Container:** `ZeroOneKnapsackEngine` with 2D table, 1D rolling array, and item set reconstruction.
- [x] **Core Problems:**
  - Classic 0/1 Knapsack, Subset Weight Capacity.
- [x] **Daily Checkpoint:** Show with a concrete numeric trace why looping forward in 0/1 Knapsack erroneously uses an item multiple times.

#### Day 233: Partition Equal Subset Sum & Target Sum: Exact Subset Sum Formulations & Offset Shifting
- [x] **Theory:** Target Sum Reductions:
  - Partition Equal Subset Sum ([LC 416]): Target capacity is $\sum \text{nums} / 2$.
  - Target Sum ([LC 494]): Positive subset $P$, negative subset $N$.
    $$P - N = \text{target} \land P + N = \text{totalSum} \implies P = (\text{target} + \text{totalSum}) / 2$$
  - Offset bias handling for negative intermediate values.
- [x] **From-Scratch Container:** `SubsetSumEngine` solving partition, exact sum, and count of subset sums.
- [x] **Core Problems:**
  - [LeetCode 416] Partition Equal Subset Sum (Medium)
  - [LeetCode 494] Target Sum (Medium)
- [x] **Daily Checkpoint:** Derive the mathematical reduction transforming the Target Sum problem ($P - N = \text{target}$) into a standard non-negative subset sum problem.

#### Day 234: Unbounded Knapsack & Coin Change I & II: Forward Sweep Proof, Minimum Coins vs. Number of Ways
- [x] **Theory:** Infinite Resource Reuse:
  - Forward Sweep Invariant: `for (int w = weight[i]; w <= W; w++)`.
  - Because `dp[w - weight[i]]` has been updated in the current outer loop, it incorporates choices of item $i$, naturally allowing infinite reuse.
  - Optimization vs Counting:
    - Coin Change I ([LC 322]): Minimum coins (`min(dp[w], dp[w - coin] + 1)`).
    - Coin Change II ([LC 518]): Combinations (Outer = coins) vs Permutations (Outer = amount).
- [x] **From-Scratch Container:** `CoinChangeEngine` supporting min coins, combination counting, and permutation counting.
- [x] **Core Problems:**
  - [LeetCode 322] Coin Change (Medium)
  - [LeetCode 518] Coin Change II (Medium)
- [x] **Daily Checkpoint:** Why does swapping the nested order of the coin loop and the amount loop transform Coin Change II from generating combinations to generating permutations?

#### Day 235: Bounded Knapsack: Binary Grouping Optimization (1, 2, 4, ... 2^k, R) & Large Capacity Handling
- [x] **Theory:** Bounded Item Selection:
  - Splitting item of count $c_i$ into powers of two: $1, 2, 4, \dots, 2^k, R$.
  - Any integer $x \in [0, c_i]$ can be uniquely represented as a subset sum of these binary chunks!
  - Shrinks number of items from $c_i$ to $O(\log c_i)$, reducing complexity from $O(W \cdot \sum c_i)$ to $O(W \cdot \sum \log c_i)$.
- [x] **From-Scratch Container:** `BoundedKnapsackEngine` with binary grouping transformation.
- [x] **Core Problems:**
  - Bounded Item Selection, Resource Allocation with Multiplicities.
- [x] **Daily Checkpoint:** Prove that any integer $x$ in the range $[0, c]$ can be represented as a combination of binary parts $\{1, 2, 4, \dots, 2^k, R\}$.

#### Day 236: Multi-Dimensional Knapsack: Multi-Constraint Capacity (Ones and Zeroes, Profitable Schemes)
- [x] **Theory:** Vector Capacity Constraints:
  - Capacity vector $\vec{W} = \langle W_1, W_2, \dots, W_k \rangle$.
  - Ones and Zeroes ([LC 474]): Constraints on count of 0s ($M$) and 1s ($N$):
    $$\text{for } m = M \dots \text{zeros}: \text{for } n = N \dots \text{ones}: \text{dp}[m][n] = \max(\text{dp}[m][n], \text{dp}[m - \text{zeros}][n - \text{ones}] + 1)$$
  - Backward sweeps across all constraint dimensions.
- [x] **From-Scratch Container:** `MultiDimensionalKnapsackEngine` solving multi-capacity constraints.
- [x] **Core Problems:**
  - [LeetCode 474] Ones and Zeroes (Medium)
  - [LeetCode 879] Profitable Schemes (Hard)
- [x] **Daily Checkpoint:** Why must all constraint dimensions be swept backward when applying 1D/2D space optimization to multi-dimensional knapsack problems?

#### Day 237: Grouped Knapsack & Knapsack with Dependency Constraints
- [x] **Theory:** Mutually Exclusive Groups:
  - Items partitioned into groups $G_1, G_2, \dots, G_k$; at most one item chosen per group.
  - Recurrence Loop Ordering:
    - Loop groups $g \in G$:
      - Loop capacity $w = W \dots 0$:
        - Loop items $i \in g$: `dp[w] = max(dp[w], dp[w - weight[i]] + value[i])`.
  - Iterating capacity outside the items loop guarantees at most one item from the group is chosen.
- [x] **From-Scratch Container:** `GroupedKnapsackEngine` supporting mutually exclusive item sets.
- [x] **Core Problems:**
  - Grouped Knapsack, Menu Selection with Mutually Exclusive Categories.
- [x] **Daily Checkpoint:** Explain why placing the item loop inside the capacity loop guarantees that at most one item per group is selected.

#### Day 238: Week 34 Synthesis, The Knapsack Decision Tree & 45-Minute Timed Interview Drill
- [x] 🎙️ **Multi-Topic Spoken Synthesis Drill (≤ 60s):** Comparing 0/1 Backward Sweep vs Unbounded Forward Sweep vs Bounded Binary Grouping.
- [x] **Timed Practice Drill (45 Mins):**
  - Challenge A (20 Mins): [LeetCode 416] Partition Equal Subset Sum (Medium)
  - Challenge B (25 Mins): [LeetCode 322] Coin Change (Medium)
- [x] **Systems Architecture:**
  - Real-time ad-budget allocation and server capacity provisioning modeled as multi-dimensional knapsacks.
- [x] **Daily Checkpoint:** Provide a definitive algorithmic flowchart that guides a candidate to select the correct knapsack variation based on problem constraints.

---

### 🟢 WEEK 35: Interval DP & Matrix Chain Multiplication (Days 239–245)
*Theme: Sub-interval ordering, optimal split search, inverse thinking, and boundary contractions.*

#### Day 239: Interval DP Foundations: Sub-interval Ordering Invariant (Looping by Length L = 2 ... N)
- [x] **Theory:** The Interval DP Paradigm:
  - Subproblems defined over continuous subarrays $[i \dots j]$.
  - The Sub-interval Dependency Trap: Why iterating $i$ then $j$ fails in bottom-up DP (accesses uncomputed states).
  - **The Length-Based Iteration Invariant:**
    - Outer loop advances interval length: `for (int len = 2; len <= N; len++)`.
    - Inner loop sweeps start indices: `for (int i = 0; i <= N - len; i++) { int j = i + len - 1; }`.
    - Guarantees all smaller sub-intervals are resolved before evaluating larger intervals.
- [x] **From-Scratch Container:** `IntervalDpTemplateEngine` standardizing the interval length state machine.
- [x] **Core Problems:**
  - Minimum Cost to Merge Stones (Introduction), Longest Palindromic Subsequence revisited via Interval DP.
- [x] **Daily Checkpoint:** Prove why standard nested loops `for i ... for j` violate bottom-up dependency ordering in interval DP, while looping by length `len` preserves it.

#### Day 240: Matrix Chain Multiplication: Associative Parenthesization & Optimal Split Search
- [x] **Theory:** Associative Evaluation Chains:
  - Recurrence:
    $$\text{dp}[i][j] = \min_{i \le k < j} \{\text{dp}[i][k] + \text{dp}[k+1][j] + p_{i-1} \cdot p_k \cdot p_j\}$$
  - Time Complexity: $O(N^3)$; Space Complexity: $O(N^2)$.
  - Optimal Parenthesization Tree Reconstruction: Using split matrix `s[i, j] = k` to reconstruct the exact string `((A1 A2) (A3 A4))`.
- [x] **From-Scratch Container:** `MatrixChainMultiplicationEngine` computing minimum scalar cost and printing parenthesized string.
- [x] **Core Problems:**
  - Matrix Chain Multiplication, Minimum Cost Polygon Triangulation ([LC 1039]).
- [x] **Daily Checkpoint:** Explain how the split matrix `s[i, j]` is used to recursively construct the full optimal parenthesization string.

#### Day 241: Burst Balloons: The Inverse Thinking Breakthrough (Choosing the Last Balloon to Burst)
- [x] **Theory:** Decoupling Subproblems via Inverse Choice:
  - Forward Thinking Pitfall: Choosing the *first* balloon to burst couples the left and right subarrays.
  - The Inverse Thinking Breakthrough: Choose the **LAST** balloon $k$ to burst in interval $(i \dots j)$.
  - Subproblems $(i \dots k)$ and $(k \dots j)$ become completely independent:
    $$\text{coins} = \text{nums}[i] \cdot \text{nums}[k] \cdot \text{nums}[j]$$
- [x] **From-Scratch Container:** `BurstBalloonsSolver` with step-by-step inverse decision trace.
- [x] **Core Problems:**
  - [LeetCode 312] Burst Balloons (Hard)
- [x] **Daily Checkpoint:** Formally explain why choosing the *last* balloon to burst makes the left and right subproblems independent, whereas choosing the *first* balloon couples them.

#### Day 242: Minimum Cost Tree from Leaf Values & Merge Stones (Multi-way Interval Partitioning)
- [x] **Theory:** Non-Binary Interval Merging:
  - Merging $K$ piles of stones into 1 pile ([LC 1000]).
  - Feasibility Invariant: Solvable $\iff (N - 1) \pmod{K - 1} == 0$.
  - State Split: Branching $k$ in steps of $K - 1$: `for (int k = i; k < j; k += K - 1)`.
  - Minimum Cost Tree from Leaf Values ([LC 1130]): DP recurrence vs Monotonic Stack greedy optimization ($O(N^3) \to O(N)$).
- [x] **From-Scratch Container:** `MergeStonesSolver` implementing multi-way step-partitioned interval DP.
- [x] **Core Problems:**
  - [LeetCode 1000] Minimum Cost to Merge Stones (Hard)
  - [LeetCode 1130] Minimum Cost Tree From Leaf Values (Medium)
- [x] **Daily Checkpoint:** Why can stones only be merged in steps of $k += K - 1$ instead of $k++$ in [LC 1000]?

#### Day 243: Palindrome Partitioning II & Minimum Cuts via Interval DP Precomputations
- [x] **Theory:** Two-Stage DP Architecture:
  - Stage 1 (Interval DP): Precompute boolean table `isPal[i, j]` in $O(N^2)$ time.
  - Stage 2 (1D Linear DP): Compute minimum cuts `minCuts[i] = min_{j < i, isPal[j+1, i]}(minCuts[j] + 1)` in $O(N^2)$ time.
  - Combined Time Complexity: $O(N^2)$ with $O(N^2)$ space (vs naive backtracking exponential $O(2^N)$).
- [x] **From-Scratch Container:** `PalindromeCutSolver` with two-stage precomputation pipeline.
- [x] **Core Problems:**
  - [LeetCode 132] Palindrome Partitioning II (Hard)
- [x] **Daily Checkpoint:** How does precomputing the 2D boolean palindrome table reduce the overall cut optimization from exponential to $O(N^2)$?

#### Day 244: Strange Printer & Remove Boxes: Non-Local Interval Contraction & State Augmentation
- [x] **Theory:** Non-Local Subproblem Coupling:
  - Strange Printer ([LC 664]): When characters match (`s[i] == s[k]`), printing $s[i]$ covers $s[k]$:
    $$\text{dp}[i][j] = \min(\text{dp}[i][j-1], \min_{i \le k < j, s[k] == s[j]} \{\text{dp}[i][k] + \text{dp}[k+1][j-1]\})$$
  - State Augmentation in Remove Boxes ([LC 546]): Augmenting 2D interval state to 3D: `dp[i][j][k]` representing max points in range $[i \dots j]$ with $k$ adjacent boxes to the right sharing color $s[j]$.
- [x] **From-Scratch Container:** `StrangePrinterSolver` and `RemoveBoxesSolver`.
- [x] **Core Problems:**
  - [LeetCode 664] Strange Printer (Hard)
  - [LeetCode 546] Remove Boxes (Hard)
- [x] **Daily Checkpoint:** Explain why Remove Boxes requires an augmented 3D state `dp[i][j][k]` rather than a standard 2D interval state `dp[i][j]`.

#### Day 245: Week 35 Synthesis, Interval DP Split Invariants & 45-Minute Timed Interview Drill
- [x] 🎙️ **Multi-Topic Spoken Synthesis Drill (≤ 60s):** Comparing MCM Split Optimization, Burst Balloons Inverse Thinking, and Augmented Interval States.
- [x] **Timed Practice Drill (45 Mins):**
  - Challenge A (20 Mins): [LeetCode 1039] Minimum Score Triangulation of Polygon (Medium)
  - Challenge B (25 Mins): [LeetCode 312] Burst Balloons (Hard)
- [x] **Systems Architecture:**
  - Optimizing query parse-trees and relational join sequences in database query engines via MCM interval dynamic programming.
- [x] **Daily Checkpoint:** Write down the formal 5W1H mental checklist for identifying if an interview problem is an Interval DP candidate.

---

### 🟢 WEEK 36: Bitmask DP, Tree DP, Digit DP, Probability DP & Phase 8 Capstone (Days 246–252)
*Theme: Compressed state spaces, hierarchical trees, digit-constrained search, stochastic processes, and Staff-level mastery.*

#### Day 246: Bitmask DP Foundations: State Compression for N ≤ 20, Hamiltonian Paths & Traveling Salesperson (TSP)
- [x] **Theory:** Integer Bitmask State Compression:
  - Bit flags in primitive integers (`int` for $N \le 31$, `long` for $N \le 63$).
  - Held-Karp Algorithm for Traveling Salesperson Problem (TSP):
    $$\text{dp}[\text{mask}][u] = \min_{v \in \text{mask}, v \neq u} \{\text{dp}[\text{mask} \setminus \{u\}][v] + \text{dist}[v][u]\}$$
  - Shrinking TSP complexity from factorial $O(N!)$ to exponential $O(N^2 \cdot 2^N)$.
- [x] **From-Scratch Container:** `BitmaskTspEngine` solving exact TSP for $N \le 20$ in milliseconds.
- [x] **Core Problems:**
  - [LeetCode 847] Shortest Path Visiting All Nodes (Hard)
  - [LeetCode 943] Find the Shortest Superstring (Hard)
- [x] **Daily Checkpoint:** Prove why the state space size of Held-Karp is $O(N \cdot 2^N)$ and state the number of transitions per state.

#### Day 247: Tree DP Foundations: Postorder Subtree Aggregation, Tree Diameter, Maximum Path Sum & House Robber III
- [x] **Theory:** Dynamic Programming on Trees:
  - Tree acyclicity provides natural topological order via DFS postorder traversal.
  - State Tuples: Returning multi-dimensional state from children to parents without global state pollution.
  - Independent Set on Trees (House Robber III [LC 337]):
    $$\text{state}(u) = \langle \text{rob}(u), \text{notRob}(u) \rangle$$
    $$\text{rob}(u) = \text{val}[u] + \sum \text{notRob}(v), \quad \text{notRob}(u) = \sum \max(\text{rob}(v), \text{notRob}(v))$$
- [x] **From-Scratch Container:** `TreeDpEngine` supporting tree diameter, maximum path sum, and independent sets.
- [x] **Core Problems:**
  - [LeetCode 124] Binary Tree Maximum Path Sum (Hard)
  - [LeetCode 337] House Robber III (Medium)
  - [LeetCode 543] Diameter of Binary Tree (Easy)
- [x] **Daily Checkpoint:** Why does Tree DP naturally avoid visited arrays and cycle detection checks that are required in general graph DP?

#### Day 248: Digit DP Foundations: Count Numbers in Range [L, R] with Constraints via (idx, tight, leadingZero)
- [x] **Theory:** High-Range Digit Counting ($R \le 10^{18}$):
  - Range Query Prefix Subtraction: $\text{Count}([L, R]) = \text{Count}([0, R]) - \text{Count}([0, L - 1])$.
  - The Canonical 3-State Digit DP Tuple:
    1. `idx`: Current digit position being placed (MSB to LSB).
    2. `isTight`: Boolean flag indicating if current digit is bounded above by $R$'s digit.
    3. `isLeadingZero`: Boolean flag indicating if all previous digits were zero.
- [x] **From-Scratch Container:** `DigitDpEngine` counting numbers with specific digit properties in $[0, 10^{18}]$.
- [x] **Core Problems:**
  - [LeetCode 233] Number of Digit One (Hard)
  - [LeetCode 1012] Numbers With Repeated Digits (Hard)
- [x] **Daily Checkpoint:** Explain the role of the `isTight` boolean flag in Digit DP and describe when it transitions from `true` to `false`.

#### Day 249: Counting DP, Catalan Numbers, Unique BSTs & Modular Arithmetic (10^9 + 7)
- [x] **Theory:** Counting DP vs Optimization DP:
  - Summing valid configurations rather than taking min/max.
  - Catalan Numbers: $C_N = \sum_{i=0}^{N-1} C_i \cdot C_{N-1-i} = \frac{1}{N+1}\binom{2N}{N}$.
  - Unique BSTs ([LC 96]), valid parenthesizations, non-crossing chords.
  - Modular Arithmetic Invariants: Addition $(a + b) \pmod M$, Multiplication $(a \cdot b) \pmod M$, and Fermat's Little Theorem for division.
- [x] **From-Scratch Container:** `CountingDpCatalanEngine` with modular arithmetic helper and unique BST generator.
- [x] **Core Problems:**
  - [LeetCode 96] Unique Binary Search Trees (Medium)
  - [LeetCode 688] Knight Probability in Chessboard (Medium)
- [x] **Daily Checkpoint:** State the recursive formula for the $N$-th Catalan number and explain why it models the count of structurally unique BSTs with $N$ nodes.

#### Day 250: Probability & Expected Value DP: DAG Markov Transitions & Expected Steps to Goal
- [x] **Theory:** Stochastic Processes & Markov Chains on DAGs:
  - Expected Value Definition: $E[u] = 1 + \sum_{v} P(u \to v) \cdot E[v]$.
  - Distinguishing DAGs from Cyclic Graphs: When state graph is a DAG, expected values are evaluated via topological DP; when cycles exist, systems of linear equations must be solved (Gaussian Elimination).
- [x] **From-Scratch Container:** `ProbabilityDpEngine` solving random walk expectations on grid and graph states.
- [x] **Core Problems:**
  - [LeetCode 688] Knight Probability in Chessboard (Medium)
  - [LeetCode 837] New 21 Game (Medium)
- [x] **Daily Checkpoint:** How do you identify whether an expected value problem can be solved with standard dynamic programming or requires Gaussian elimination?

#### Day 251: Week 36 Synthesis & Extreme DP Timed Drill: Super Egg Drop & Multi-Dimension Optimization
- [x] 🎙️ **Multi-Topic Spoken Synthesis Drill (≤ 60s):** Comparing Bitmask DP vs Tree DP vs Digit DP vs Expected Value DP.
- [x] **Extreme Timed Practice Drill (60 Mins):**
  - Challenge A (35 Mins): [LeetCode 887] Super Egg Drop (Hard - $O(K \cdot N^2) \to O(K \cdot N \log N) \to O(K \log N)$ or Inverse DP: moves + eggs $\to$ floors)
  - Challenge B (25 Mins): [LeetCode 464] Can I Win (Medium - Bitmask Minimax DP)
- [x] **Daily Checkpoint:** Explain the inverse DP reformulation of Super Egg Drop where the state is `dp[moves][eggs]` representing the maximum number of floors that can be checked.

#### Day 252: Phase 8 Grand Capstone Assessment & Big Tech Staff-Level DP Mock Interview Simulation (90 Mins)
- [x] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Full Mock Interview Simulation (90 Mins Total):**
  - Problem 1 (2D String Alignment / Interval DP, 45 min): [LeetCode 10] Regular Expression Matching or [LeetCode 312] Burst Balloons.
  - Problem 2 (State-Compressed Bitmask / Digit DP, 45 min): [LeetCode 847] Shortest Path Visiting All Nodes or [LeetCode 1012] Numbers With Repeated Digits.
- [x] **Phase 8 Grand Retrospective (Days 211 to 252):**
  - Master 42-Day Dynamic Programming State Transition Cheat Sheet.
  - 20 Spaced Repetition Active Recall Flashcards across all 6 DP weeks.
  - Final readiness evaluation for **Phase 9: Divide & Conquer Mastery (Weeks 37 to 39, Days 253 to 273)**!

---

## 🎯 Verification Plan & Quality Rubric

Every file generated in Weeks 31 through 36 must satisfy:
1. **Size Requirement:** Markdown file size must strictly be $\ge 25\text{ KB}$ with dense, high-signal explanations and complete production code.
2. **YAML Frontmatter:** Every daily file begins with:
   ```yaml
   ---
   title: "Week XX — Day YYY: <Full Topic Title>"
   ---
   ```
3. **7 Canonical Sections:**
   - `🧠 TEACH: Concept, Invariants & Memory Architecture`
   - `⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)`
   - `🔬 ANALYZE: Mathematical & Systems Complexity`
   - `🎬 DEMONSTRATE: Canonical Problem Walkthroughs`
   - `🏋️ PRACTICE: Guided Exercises & Problem Set`
   - `🔗 CONNECT: The Pattern Decision Bridge`
   - `🎯 Daily Checkpoint Questions`
4. **Milestone Synthesis Drill:** Milestone days (Days 217, 224, 231, 238, 245, 252) must feature `### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)` right after Section 1 intro.
5. **No Banned Tokens:** Zero occurrences of tutoring tokens (`[hint]`, `[explain]`, `Grade A`, `Grade B`, `Grade C`).
6. **Compilable C# (.NET 8+):** All code snippets inside ```csharp blocks must be fully compilable, self-contained containers with XML docstrings and self-verifying `Debug.Assert` validation tests in `Main()`.
