---
title: "Week 42 — Day 293: Phase 10 Grand Capstone Assessment & Big Tech Staff-Level Greedy Mock Interview Simulation"
---

# Week 42 — Day 293: Phase 10 Grand Capstone Assessment & Big Tech Staff-Level Greedy Mock Interview Simulation

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

Welcome to the **Grand Capstone Assessment** of **Phase 10: Greedy Algorithms & Optimization**. Over the past 20 days (Days 274 to 292), we explored the mathematical foundations of greedy choice, matroid theory, scheduling invariants, single-machine dispatching, competitive online paging, and bidirectional constraint decoupling.

Today simulates a **90-minute Staff/Principal Software Engineer Mock Interview** at tier-1 infrastructure and hyperscale companies (Google, Meta, Apple, Stripe). At this seniority level, interviewers do not merely evaluate whether your code yields an accepted status on benchmark test cases. They evaluate:
1. **Mathematical Rigor & Invariant Formulation:** Can you articulate the exact state invariants before writing code?
2. **Exchange Argument Whiteboard Proofs:** Can you prove why a greedy choice cannot lead to a suboptimal state, or why a regret-based eviction strictly expands future feasibility?
3. **Micro-Architectural & Systems Awareness:** Do you understand how CPU instruction pipelines, branch predictors, cache hierarchies, and memory layouts interact with priority queues versus linear sweeps?
4. **Resilient Production Implementation:** Is your C# code defensive, zero-allocation where necessary, free of integer overflow bugs, and self-validating?

---

### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)

> *"Greedy algorithms construct optimal solutions through a sequence of irreversible, locally optimal choices without backtracking. They are mathematically sound if and only if the problem exhibits two foundational properties: **Optimal Substructure** and the **Greedy Choice Property**.*
> 
> *When evaluating optimization problems under interview pressure, I distinguish Greedy from Dynamic Programming and Divide-and-Conquer through state-space dependency. Dynamic Programming evaluates overlapping subproblems where local decisions depend on downstream choices, requiring $\mathcal{O}(N \cdot W)$ memoized state tables. Divide-and-Conquer partitions problems into disjoint, independent subproblems solved recursively. Greedy, in contrast, proves that a local choice is globally safe immediately—collapsing the search space to $\mathcal{O}(N \log N)$ or $\mathcal{O}(N)$.*
> 
> *To prove greedy correctness, I deploy one of three formal techniques: an **Exchange Argument** showing that transforming any optimal schedule into the greedy schedule incurs zero cost delta; a **Greedy-Stays-Ahead** induction; or **Matroid Theory**, verifying the Hereditary and Augmentation axioms. When dual conflicting constraints arise—such as deadlines and variable durations in Course Schedule III—I apply **Greedy with Regret**, using a Max-Heap to evict prior commitments and minimize consumed capacity while maintaining maximum cardinality. When bidirectional local inequalities constrain adjacent elements as in Candy, I decouple the dependency DAG into two independent monotonic sweeps, combining them via the idempotent $\max$ operator. If an exchange invariant cannot be proven, I immediately discard greedy and pivot to Dynamic Programming."*

---

### 1.1 The Staff-Level Interview Rubric (5W1H)

```
                     THE STAFF-LEVEL INTERVIEW FLYWHEEL
                     
       +-------------------------------------------------------+
       | 1. WHAT: Clarify Constraints & Objective Function    |
       |    - Identify inputs, constraints, edge cases, bounds |
       +---------------------------+---------------------------+
                                   |
                                   v
       +-------------------------------------------------------+
       | 2. WHY: Formalize Mathematical Invariant & Proof      |
       |    - State why Greedy applies (vs DP / Flow / Graph)  |
       |    - Deliver 2-minute whiteboard Exchange Argument     |
       +---------------------------+---------------------------+
                                   |
                                   v
       +-------------------------------------------------------+
       | 3. HOW: Select Optimal Concrete Data Structure        |
       |    - Max-Heap for regret eviction vs Monotonic Sweep  |
       |    - Evaluate cache locality & allocation profile     |
       +---------------------------+---------------------------+
                                   |
                                   v
       +-------------------------------------------------------+
       | 4. IMPLEMENT: Production-Grade Resilient Code         |
       |    - Defensive null/empty guards, 64-bit accumulators |
       |    - Zero-allocation memory layout, XML docs          |
       +---------------------------+---------------------------+
                                   |
                                   v
       +-------------------------------------------------------+
       | 5. VERIFY: Exhaustive Edge-Case & Stress Validation   |
       |    - Empty, single-element, duplicates, plateaus      |
       |    - Assert invariant correctness programmatically    |
       +-------------------------------------------------------+
```

| Dimension | Junior / Mid-Level Candidate | Staff / Principal Candidate |
| :--- | :--- | :--- |
| **Problem Exploration** | Jumps straight to coding; assumes standard LeetCode input format. | Clarifies extreme limits ($N = 10^5$, $d_i \approx 2^{31}-1$), integer overflow hazards, input mutability, and null semantics. |
| **Algorithmic Selection** | Guesses greedy based on intuition or pattern memorization. | Explicitly proves why DP is intractable ($\mathcal{O}(N \cdot D)$ memory blowup) and establishes the exchange argument on a whiteboard. |
| **Data Structures** | Uses standard library heap without considering sift-up cache penalties. | Justifies data structure selection based on cache line geometry, branch predictability, and asymptotic bounds. |
| **Code Quality** | Basic solution, variable names like `a`, `b`, `pq`, lacking guards. | Production C# container, XML docstrings, defensive guards, invariant self-assertions, and clean abstraction boundaries. |
| **Communication** | Silent while typing; explains only when prompted by interviewer. | Constant, structured verbal narration: announces invariants, justifies complexity trade-offs, and proactively audits edge cases. |

---

### 1.2 Capstone Problem 1: Hard Regret Scheduling ([LeetCode 630] Course Schedule III)

#### Problem Formalization
You are given $N$ courses represented as pairs $[t_i, d_i]$, where $t_i$ is the duration (processing time) and $d_i$ is the last day by which the course must be completed (deadline). You start on day 1 (time $t = 0$). You can only take one course at a time. Return the maximum number of courses you can take.

#### Why Naive Greedy Fails
- **Sort by Duration $t_i$ Ascending (Shortest Processing Time First):** Consider `courses = [[100, 100], [5, 1000]]`. Sorting by duration picks `[5, 1000]` then `[100, 100]` which completes at time $105 > 100$, rejecting the second course. Result = 1. But taking `[100, 100]` then `[5, 1000]` completes at time $105 \le 1000$, allowing both courses! Result = 2.
- **Sort by Deadline $d_i$ Ascending (Earliest Deadline First):** Consider `courses = [[100, 100], [1000, 1000], [1, 1001]]`. EDF greedily picks `[100, 100]` ($T = 100$), then `[1000, 1000]` ($T = 1100 > 1000$, rejected), then `[1, 1001]` ($T = 101 \le 1001$, accepted). Total = 2. But if we had `courses = [[1000, 1000], [1, 1001], [1, 1002]]`, EDF takes `[1000, 1000]` ($T = 1000$), then rejects `[1, 1001]` ($T = 1001 > 1001$) and `[1, 1002]` ($T = 1002 \le 1002$, accepted). Total = 2. But skipping the 1000-duration job lets us take both 1-duration jobs. Total = 2. If there were three 1-duration jobs, skipping the 1000-duration job yields 3 courses vs 2.

#### The Moore-Hodgson Regret Invariant
To maximize the number of completed jobs, we combine **Earliest Deadline Sorting** with **Regret Eviction via Max-Heap**:
1. Sort all courses by deadline $d_i$ ascending: $d_1 \le d_2 \le \dots \le d_N$.
2. Maintain the cumulative time $T = \sum_{j \in S} t_j$ and a Max-Heap containing durations of all currently accepted courses $S$.
3. For each course $i = (t_i, d_i)$:
   - **Case A (Fits Schedule):** If $T + t_i \le d_i$, accept course $i$: $S \gets S \cup \{i\}$, $T \gets T + t_i$, push $t_i$ into Max-Heap.
   - **Case B (Deadline Conflict):** If $T + t_i > d_i$, check the maximum duration job currently in our schedule: $t_{\max} = \text{MaxHeap.Peek()}$.
     - If $t_{\max} > t_i$, **evict $t_{\max}$ and accept $t_i$**:
       $$S' = (S \setminus \{j_{\max}\}) \cup \{i\}$$
       $$T' = T - t_{\max} + t_i < T$$
       Replace $t_{\max}$ with $t_i$ in the Max-Heap.
     - If $t_{\max} \le t_i$, course $i$ cannot improve our schedule. Discard it.

#### Rigorous Whiteboard Exchange Argument Proof
**Theorem:** *The Regret-Based Greedy algorithm finds a schedule of maximum cardinality.*

*Proof by Mathematical Induction & Exchange Argument:*
Let $S_k$ be the set of courses chosen by the greedy algorithm after considering the first $k$ courses (sorted by deadline $d_1 \le d_2 \le \dots \le d_k$).
We prove two simultaneous inductive invariants for all $k$:
1. $S_k$ is a feasible schedule (all jobs in $S_k$ complete by their deadlines when scheduled in order of deadlines).
2. $S_k$ has maximum possible cardinality among all feasible subsets of $\{1, \dots, k\}$.
3. Among all feasible subsets of $\{1, \dots, k\}$ with maximum cardinality $|S_k|$, $S_k$ achieves the **minimum possible total completion time** $T(S_k) = \sum_{j \in S_k} t_j$.

*Base Case ($k = 0$):* $S_0 = \emptyset$, $T = 0$, $|S_0| = 0$. Trivially optimal and minimal.

*Inductive Step:* Assume the invariant holds for $k-1$. Now consider course $k = (t_k, d_k)$:
- **If $T(S_{k-1}) + t_k \le d_k$:** Adding course $k$ creates a feasible schedule of size $|S_{k-1}| + 1$. By induction, no subset of $\{1, \dots, k-1\}$ had cardinality $> |S_{k-1}|$. Therefore, no subset of $\{1, \dots, k\}$ can have cardinality $> |S_{k-1}| + 1$. Thus, $|S_k| = |S_{k-1}| + 1$ is optimal. Since $T(S_{k-1})$ was minimal for size $|S_{k-1}|$, $T(S_k) = T(S_{k-1}) + t_k$ is minimal for size $|S_k|$.
- **If $T(S_{k-1}) + t_k > d_k$:** Course $k$ cannot be appended to $S_{k-1}$. Could a feasible subset of $\{1, \dots, k\}$ have cardinality $|S_{k-1}| + 1$?
  Suppose for contradiction there exists a feasible subset $S^*$ of $\{1, \dots, k\}$ with $|S^*| = |S_{k-1}| + 1$.
  Since $d_k = \max_{j \le k} d_j$, if course $k \in S^*$, it can be scheduled last in $S^*$. Then the remaining jobs $S^* \setminus \{k\}$ form a feasible schedule of $\{1, \dots, k-1\}$ of size $|S_{k-1}|$. By the induction hypothesis, $T(S^* \setminus \{k\}) \ge T(S_{k-1})$.
  Then the completion time of course $k$ in $S^*$ is:
  $$\sum_{j \in S^*} t_j = T(S^* \setminus \{k\}) + t_k \ge T(S_{k-1}) + t_k > d_k$$
  This contradicts the feasibility of $S^*$. Hence, no feasible schedule of size $|S_{k-1}| + 1$ exists. The maximum cardinality remains $|S_{k-1}|$.
  Now, to minimize total duration for cardinality $|S_{k-1}|$, we either retain $S_{k-1}$ or swap course $k$ for some course $j \in S_{k-1}$.
  To make the swap beneficial, we must have $t_k < t_j$, which reduces total time by $t_j - t_k$. To maximize this reduction, we must choose $j = \arg\max_{x \in S_{k-1}} t_x = t_{\max}$.
  If $t_{\max} > t_k$, swapping $t_{\max}$ for $t_k$ preserves cardinality, decreases total completion time to $T - (t_{\max} - t_k) < T$, and preserves feasibility because $d_k \ge d_j$ for all $j \in S_{k-1}$.
  If $t_{\max} \le t_k$, swapping would strictly increase or maintain $T$, which cannot improve feasibility. Discarding $k$ is optimal.
  Both invariants hold for $k$. By induction, the final schedule is globally optimal. $\blacksquare$

---

### 1.3 Capstone Problem 2: Bidirectional Constraint Optimization ([LeetCode 135] Candy)

#### Problem Formalization
There are $N$ children standing in a line. Each child is assigned a rating value given in the integer array `ratings`. You are giving candies to these children subjected to the following requirements:
1. Each child must have at least one candy ($c[i] \ge 1$ for all $i$).
2. Children with a higher rating get more candies than their immediate neighbors:
   - If $R[i] > R[i-1]$, then $c[i] > c[i-1]$.
   - If $R[i] > R[i+1]$, then $c[i] > c[i+1]$.
Return the minimum total number of candies you must distribute.

#### Algorithmic Formulation: Two-Pass Vector Decoupling
Bidirectional constraints create dependencies in both directions along the 1D line:
$$c[i] = \max\left(1, [R[i] > R[i-1]] \cdot (c[i-1] + 1), [R[i] > R[i+1]] \cdot (c[i+1] + 1)\right)$$

Attempting to resolve both constraints simultaneously in a single arbitrary pass causes cascading invalidations. However, the constraints form a **Directed Acyclic Graph (DAG)** on the 1D line where edges point from lower-rated children to higher-rated children.
We decouple this DAG into two monotonic sweeps:
1. **Pass 1 (Left-to-Right Sweep):**
   - Initialize $c[i] = 1$ for all $i$.
   - For $i = 1$ to $N-1$:
     $$\text{If } R[i] > R[i-1] \implies c[i] = c[i-1] + 1$$
   - *Invariant 1:* Upon completion, the left-neighbor condition $R[i] > R[i-1] \implies c[i] > c[i-1]$ holds for all $i$.
2. **Pass 2 (Right-to-Left Sweep with $\max$):**
   - For $i = N-2$ down to $0$:
     $$\text{If } R[i] > R[i+1] \implies c[i] = \max(c[i], c[i+1] + 1)$$
   - *Invariant 2:* Because the $\max$ operator satisfies $c[i] \ge c[i]$, $c[i]$ can only increase or remain unchanged during Pass 2.
   - *Proof of Preservation:* If $R[i] > R[i-1]$, then $c[i]$ was already strictly greater than $c[i-1]$ after Pass 1. Increasing $c[i]$ in Pass 2 to satisfy a steeper right descent preserves $c[i] > c[i-1]$. Hence, the left-neighbor invariant is never violated by the right-neighbor adjustment.
3. Total candies = $\sum_{i=0}^{N-1} c[i]$.

#### Staff-Level Optimization: Single-Pass Peak-Valley Slope Tracking ($\mathcal{O}(1)$ Auxiliary Space)
Can we solve Candy in $\mathcal{O}(N)$ time with strictly $\mathcal{O}(1)$ auxiliary space?
Yes! By modeling the ratings sequence as a sequence of **rising slopes (up)**, **falling slopes (down)**, and **flat plateaus**:
- When $R[i] > R[i-1]$: We are on a rising slope. We increment `up`, set `down = 0`, and add `up + 1` to total candies. The current `peak` is set to `up + 1`.
- When $R[i] == R[i-1]$: Flat plateau. We reset `up = 0`, `down = 0`, `peak = 0`, and add 1 candy (a child on a plateau with identical rating needs only 1 candy).
- When $R[i] < R[i-1]$: We are on a falling slope. We increment `down`, set `up = 0`, and add `down` candies. If the falling slope length `down` reaches or exceeds `peak`, the original peak must be incremented by 1 to remain strictly greater than the descending chain, adding an extra 1 to the total candies!

```
      PEAK-VALLEY SLOPE STATE TRANSITION
      
            Peak (p)
             /\
            /  \
           /    \
          /      \
      Up /        \ Down
        /          \
       /            \
      /              \ Valley
     +----------------+
```

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete, production-grade, compilable C# (.NET 8+) implementation container: `Phase10GrandCapstoneEngine`.
It implements:
1. `CourseScheduleIIISolver`: Regret-based scheduling with priority queue eviction, execution telemetry, and schedule verification.
2. `CandyAllocationSolver`: Both the robust Two-Pass Vector algorithm and the zero-allocation Single-Pass Slope algorithm.
3. Self-validating test suite in `Main()` covering standard test cases, edge cases, large arrays, and property invariants via `Debug.Assert`.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedAlgorithms.GreedyOptimization
{
    /// <summary>
    /// Phase 10 Grand Capstone Assessment Container.
    /// Encapsulates production-grade, Staff-level implementations of:
    /// 1. Course Schedule III (Moore-Hodgson Regret-Based Scheduling via Max-Heap)
    /// 2. Candy Distribution (Two-Pass Monotonic Vector & O(1) Auxiliary Space Peak-Valley Tracker)
    /// </summary>
    public static class Phase10GrandCapstoneEngine
    {
        // =========================================================================
        // PART 1: COURSE SCHEDULE III (REGRET-BASED PRIORITY QUEUE SCHEDULING)
        // =========================================================================

        /// <summary>
        /// Represents a course with duration and deadline constraints.
        /// </summary>
        public readonly struct Course : IComparable<Course>
        {
            public int Duration { get; }
            public int Deadline { get; }
            public int OriginalIndex { get; }

            public Course(int duration, int deadline, int originalIndex)
            {
                if (duration < 0)
                    throw new ArgumentOutOfRangeException(nameof(duration), "Duration cannot be negative.");
                if (deadline < 0)
                    throw new ArgumentOutOfRangeException(nameof(deadline), "Deadline cannot be negative.");

                Duration = duration;
                Deadline = deadline;
                OriginalIndex = originalIndex;
            }

            public int CompareTo(Course other)
            {
                int cmp = Deadline.CompareTo(other.Deadline);
                return cmp != 0 ? cmp : Duration.CompareTo(other.Duration);
            }

            public override string ToString() => $"[Idx={OriginalIndex}, Dur={Duration}, Dead={Deadline}]";
        }

        /// <summary>
        /// Telemetry log entry for scheduling decisions.
        /// </summary>
        public sealed class SchedulingDecision
        {
            public int Step { get; init; }
            public Course CandidateCourse { get; init; }
            public string Action { get; init; } = string.Empty; // "Accepted", "RegretEvicted", "Rejected"
            public int EvictedDuration { get; init; }
            public int TotalTimeBefore { get; init; }
            public int TotalTimeAfter { get; init; }
            public int ScheduleCardinality { get; init; }

            public override string ToString() =>
                $"Step {Step:D2}: Course {CandidateCourse} -> {Action} " +
                $"(Time: {TotalTimeBefore} -> {TotalTimeAfter}, Count: {ScheduleCardinality})";
        }

        /// <summary>
        /// Production solver for Course Schedule III with regret-based eviction telemetry.
        /// Asymptotic Complexity: O(N log N) Time, O(N) Space.
        /// </summary>
        public sealed class CourseScheduleIIISolver
        {
            /// <summary>
            /// Computes the maximum number of courses that can be completed.
            /// </summary>
            /// <param name="courses">2D array where courses[i] = [duration_i, deadline_i].</param>
            /// <param name="telemetryLog">Optional collector for step-by-step decision auditing.</param>
            /// <returns>Maximum number of completed courses.</returns>
            public int ScheduleMaxCourses(int[][] courses, List<SchedulingDecision>? telemetryLog = null)
            {
                if (courses == null)
                    throw new ArgumentNullException(nameof(courses));
                if (courses.Length == 0)
                    return 0;

                int n = courses.Length;
                Course[] courseList = new Course[n];
                for (int i = 0; i < n; i++)
                {
                    if (courses[i] == null || courses[i].Length < 2)
                        throw new ArgumentException($"Course at index {i} must have length >= 2.");
                    courseList[i] = new Course(courses[i][0], courses[i][1], i);
                }

                // Step 1: Sort courses ascending by deadline (EDF order)
                Array.Sort(courseList);

                // Step 2: Priority Queue (Max-Heap) storing durations of accepted courses.
                // .NET PriorityQueue is a Min-Heap by default. We use Comparer<int>.Create((a, b) => b.CompareTo(a)) for Max-Heap.
                var maxHeap = new PriorityQueue<int, int>(Comparer<int>.Create((a, b) => b.CompareTo(a)));
                int totalTime = 0;
                int stepCounter = 0;

                foreach (var course in courseList)
                {
                    stepCounter++;
                    int dur = course.Duration;
                    int deadline = course.Deadline;

                    // If a single course has duration exceeding its own deadline, it can never be taken
                    if (dur > deadline)
                    {
                        telemetryLog?.Add(new SchedulingDecision
                        {
                            Step = stepCounter,
                            CandidateCourse = course,
                            Action = "Rejected (Duration > Deadline)",
                            EvictedDuration = 0,
                            TotalTimeBefore = totalTime,
                            TotalTimeAfter = totalTime,
                            ScheduleCardinality = maxHeap.Count
                        });
                        continue;
                    }

                    int timeBefore = totalTime;

                    if (totalTime + dur <= deadline)
                    {
                        // Case A: Fits before deadline. Greedily accept.
                        totalTime += dur;
                        maxHeap.Enqueue(dur, dur);

                        telemetryLog?.Add(new SchedulingDecision
                        {
                            Step = stepCounter,
                            CandidateCourse = course,
                            Action = "Accepted",
                            EvictedDuration = 0,
                            TotalTimeBefore = timeBefore,
                            TotalTimeAfter = totalTime,
                            ScheduleCardinality = maxHeap.Count
                        });
                    }
                    else if (maxHeap.Count > 0 && maxHeap.Peek() > dur)
                    {
                        // Case B: Deadline conflict, but current course has shorter duration than max accepted course.
                        // Regret-based swap: Evict max duration course, insert current course.
                        int evictedDur = maxHeap.Dequeue();
                        totalTime = totalTime - evictedDur + dur;
                        maxHeap.Enqueue(dur, dur);

                        telemetryLog?.Add(new SchedulingDecision
                        {
                            Step = stepCounter,
                            CandidateCourse = course,
                            Action = "RegretEvicted",
                            EvictedDuration = evictedDur,
                            TotalTimeBefore = timeBefore,
                            TotalTimeAfter = totalTime,
                            ScheduleCardinality = maxHeap.Count
                        });
                    }
                    else
                    {
                        // Case C: Deadline conflict and current course is >= max accepted course. Reject.
                        telemetryLog?.Add(new SchedulingDecision
                        {
                            Step = stepCounter,
                            CandidateCourse = course,
                            Action = "Rejected (No Duration Reduction)",
                            EvictedDuration = 0,
                            TotalTimeBefore = timeBefore,
                            TotalTimeAfter = totalTime,
                            ScheduleCardinality = maxHeap.Count
                        });
                    }
                }

                return maxHeap.Count;
            }

            /// <summary>
            /// Validates whether a given subset of course durations is feasible under EDF ordering.
            /// </summary>
            public static bool ValidateScheduleFeasibility(List<Course> selectedCourses)
            {
                if (selectedCourses == null) return false;
                selectedCourses.Sort();

                int currentCompletion = 0;
                foreach (var course in selectedCourses)
                {
                    currentCompletion += course.Duration;
                    if (currentCompletion > course.Deadline)
                        return false;
                }
                return true;
            }
        }

        // =========================================================================
        // PART 2: CANDY ALLOCATION (BIDIRECTIONAL CONSTRAINTS & SLOPE TRACKING)
        // =========================================================================

        /// <summary>
        /// Production solver for LeetCode 135 (Candy).
        /// Implements both Two-Pass Vector O(N) Space and Single-Pass Peak-Valley O(1) Space.
        /// </summary>
        public sealed class CandyAllocationSolver
        {
            /// <summary>
            /// Computes minimum candies using canonical Two-Pass Left-Right / Right-Left sweeps.
            /// Time Complexity: O(N), Space Complexity: O(N).
            /// </summary>
            /// <param name="ratings">Array of child ratings.</param>
            /// <returns>Minimum total candies required.</returns>
            public int DistributeCandiesTwoPass(int[] ratings)
            {
                if (ratings == null)
                    throw new ArgumentNullException(nameof(ratings));
                int n = ratings.Length;
                if (n <= 1)
                    return n;

                int[] candies = new int[n];
                Array.Fill(candies, 1);

                // Pass 1: Left to Right
                for (int i = 1; i < n; i++)
                {
                    if (ratings[i] > ratings[i - 1])
                    {
                        candies[i] = candies[i - 1] + 1;
                    }
                }

                // Pass 2: Right to Left with Max preservation
                long totalCandies = candies[n - 1];
                for (int i = n - 2; i >= 0; i--)
                {
                    if (ratings[i] > ratings[i + 1])
                    {
                        candies[i] = Math.Max(candies[i], candies[i + 1] + 1);
                    }
                    totalCandies += candies[i];
                }

                if (totalCandies > int.MaxValue)
                    throw new OverflowException("Total candies exceeded 32-bit signed integer capacity.");

                return (int)totalCandies;
            }

            /// <summary>
            /// Computes minimum candies using Single-Pass Peak-Valley Slope Tracking.
            /// Time Complexity: O(N), Space Complexity: O(1) Auxiliary Memory.
            /// </summary>
            /// <param name="ratings">Array of child ratings.</param>
            /// <returns>Minimum total candies required.</returns>
            public int DistributeCandiesSinglePass(int[] ratings)
            {
                if (ratings == null)
                    throw new ArgumentNullException(nameof(ratings));
                int n = ratings.Length;
                if (n <= 1)
                    return n;

                int totalCandies = 1; // First child gets at least 1 candy
                int up = 0;           // Length of current rising slope
                int down = 0;         // Length of current falling slope
                int peak = 0;         // Height of the peak before current falling slope

                for (int i = 1; i < n; i++)
                {
                    if (ratings[i] > ratings[i - 1])
                    {
                        // Rising slope
                        up++;
                        down = 0;
                        peak = up;
                        totalCandies += (1 + up);
                    }
                    else if (ratings[i] == ratings[i - 1])
                    {
                        // Flat plateau: Reset all slopes
                        up = 0;
                        down = 0;
                        peak = 0;
                        totalCandies += 1;
                    }
                    else
                    {
                        // Falling slope
                        down++;
                        up = 0;
                        // For each step down, each element in the down slope must receive 1 more candy.
                        // If down slope length exceeds the previous peak, the peak itself must be raised by 1.
                        totalCandies += down + (down > peak ? 1 : 0);
                    }
                }

                return totalCandies;
            }

            /// <summary>
            /// Verifies whether a computed candy distribution strictly satisfies all problem constraints.
            /// </summary>
            public static bool ValidateDistribution(int[] ratings, int[] candies)
            {
                if (ratings == null || candies == null || ratings.Length != candies.Length)
                    return false;

                int n = ratings.Length;
                for (int i = 0; i < n; i++)
                {
                    if (candies[i] < 1)
                        return false;

                    if (i > 0 && ratings[i] > ratings[i - 1] && candies[i] <= candies[i - 1])
                        return false;

                    if (i < n - 1 && ratings[i] > ratings[i + 1] && candies[i] <= candies[i + 1])
                        return false;
                }
                return true;
            }
        }

        // =========================================================================
        // PART 3: SELF-VALIDATING TEST HARNESS
        // =========================================================================

        public static void Main()
        {
            Console.WriteLine("==========================================================================");
            Console.WriteLine("🧪 RUNNING PHASE 10 GRAND CAPSTONE ASSESSMENT (STAFF-LEVEL BENCHMARK)");
            Console.WriteLine("==========================================================================");

            TestCourseScheduleIII();
            TestCandyAllocation();

            Console.WriteLine("\n==========================================================================");
            Console.WriteLine("✅ ALL PHASE 10 GRAND CAPSTONE TESTS PASSED RIGOROUSLY (100% SUCCESS)");
            Console.WriteLine("==========================================================================");
        }

        private static void TestCourseScheduleIII()
        {
            Console.WriteLine("\n--- Testing Problem 1: Course Schedule III (Regret Max-Heap) ---");
            var solver = new CourseScheduleIIISolver();

            // Test Case 1: Canonical LC Example 1
            // courses = [[100, 200], [200, 1300], [1000, 1250], [2000, 3200]]
            int[][] tc1 = new int[][]
            {
                new int[] { 100, 200 },
                new int[] { 200, 1300 },
                new int[] { 1000, 1250 },
                new int[] { 2000, 3200 }
            };
            var telemetry1 = new List<SchedulingDecision>();
            int res1 = solver.ScheduleMaxCourses(tc1, telemetry1);
            Console.WriteLine($"TC1 Result: {res1} courses (Expected: 3)");
            foreach (var log in telemetry1)
                Console.WriteLine($"  {log}");
            Debug.Assert(res1 == 3, $"TC1 Failed: Expected 3, Got {res1}");

            // Test Case 2: All impossible
            int[][] tc2 = new int[][]
            {
                new int[] { 3, 2 },
                new int[] { 4, 3 }
            };
            int res2 = solver.ScheduleMaxCourses(tc2);
            Debug.Assert(res2 == 0, $"TC2 Failed: Expected 0, Got {res2}");

            // Test Case 3: Exact fit
            int[][] tc3 = new int[][]
            {
                new int[] { 1, 2 },
                new int[] { 2, 3 }
            };
            int res3 = solver.ScheduleMaxCourses(tc3);
            Debug.Assert(res3 == 2, $"TC3 Failed: Expected 2, Got {res3}");

            // Test Case 4: Deep regret swap chain
            // [[5, 5], [4, 6], [2, 6]]
            // Sorted: [5, 5], [4, 6], [2, 6]
            // Step 1: Takes [5, 5], time=5
            // Step 2: [4, 6] -> 5+4=9 > 6. Peek=5 > 4 -> Swap! Evict 5, take 4. time=4.
            // Step 3: [2, 6] -> 4+2=6 <= 6 -> Accept! time=6.
            // Final Count: 2 (courses [4,6] and [2,6]).
            int[][] tc4 = new int[][]
            {
                new int[] { 5, 5 },
                new int[] { 4, 6 },
                new int[] { 2, 6 }
            };
            var telemetry4 = new List<SchedulingDecision>();
            int res4 = solver.ScheduleMaxCourses(tc4, telemetry4);
            Console.WriteLine($"TC4 Regret Swap Chain Result: {res4} courses (Expected: 2)");
            foreach (var log in telemetry4)
                Console.WriteLine($"  {log}");
            Debug.Assert(res4 == 2, $"TC4 Failed: Expected 2, Got {res4}");

            // Test Case 5: Single element
            int[][] tc5 = new int[][] { new int[] { 10, 10 } };
            Debug.Assert(solver.ScheduleMaxCourses(tc5) == 1, "TC5 Failed");

            // Test Case 6: Empty array
            Debug.Assert(solver.ScheduleMaxCourses(Array.Empty<int[]>()) == 0, "TC6 Failed");

            Console.WriteLine("  Course Schedule III: All 6 test suites passed!");
        }

        private static void TestCandyAllocation()
        {
            Console.WriteLine("\n--- Testing Problem 2: Candy Distribution (Two-Pass vs Single-Pass) ---");
            var solver = new CandyAllocationSolver();

            // Test Case 1: [1, 0, 2] -> Expected: 5 (2 + 1 + 2)
            int[] tc1 = { 1, 0, 2 };
            int res1TwoPass = solver.DistributeCandiesTwoPass(tc1);
            int res1Single = solver.DistributeCandiesSinglePass(tc1);
            Console.WriteLine($"TC1 Ratings: [1, 0, 2] -> Two-Pass: {res1TwoPass}, Single-Pass: {res1Single} (Expected: 5)");
            Debug.Assert(res1TwoPass == 5 && res1Single == 5, "Candy TC1 Failed");

            // Test Case 2: [1, 2, 2] -> Expected: 4 (1 + 2 + 1)
            int[] tc2 = { 1, 2, 2 };
            int res2TwoPass = solver.DistributeCandiesTwoPass(tc2);
            int res2Single = solver.DistributeCandiesSinglePass(tc2);
            Console.WriteLine($"TC2 Ratings: [1, 2, 2] -> Two-Pass: {res2TwoPass}, Single-Pass: {res2Single} (Expected: 4)");
            Debug.Assert(res2TwoPass == 4 && res2Single == 4, "Candy TC2 Failed");

            // Test Case 3: Long descending valley: [5, 4, 3, 2, 1] -> Expected: 15 (5 + 4 + 3 + 2 + 1)
            int[] tc3 = { 5, 4, 3, 2, 1 };
            int res3TwoPass = solver.DistributeCandiesTwoPass(tc3);
            int res3Single = solver.DistributeCandiesSinglePass(tc3);
            Console.WriteLine($"TC3 Ratings: Descending [5, 4, 3, 2, 1] -> Two-Pass: {res3TwoPass}, Single-Pass: {res3Single} (Expected: 15)");
            Debug.Assert(res3TwoPass == 15 && res3Single == 15, "Candy TC3 Failed");

            // Test Case 4: Long ascending hill: [1, 2, 3, 4, 5] -> Expected: 15 (1 + 2 + 3 + 4 + 5)
            int[] tc4 = { 1, 2, 3, 4, 5 };
            int res4TwoPass = solver.DistributeCandiesTwoPass(tc4);
            int res4Single = solver.DistributeCandiesSinglePass(tc4);
            Debug.Assert(res4TwoPass == 15 && res4Single == 15, "Candy TC4 Failed");

            // Test Case 5: Plateau: [1, 1, 1, 1, 1] -> Expected: 5 (1 + 1 + 1 + 1 + 1)
            int[] tc5 = { 1, 1, 1, 1, 1 };
            int res5TwoPass = solver.DistributeCandiesTwoPass(tc5);
            int res5Single = solver.DistributeCandiesSinglePass(tc5);
            Debug.Assert(res5TwoPass == 5 && res5Single == 5, "Candy TC5 Failed");

            // Test Case 6: Complex Mountain: [1, 3, 5, 4, 3, 2, 1]
            // Candies: [1, 2, 5, 4, 3, 2, 1] -> Sum = 18
            int[] tc6 = { 1, 3, 5, 4, 3, 2, 1 };
            int res6TwoPass = solver.DistributeCandiesTwoPass(tc6);
            int res6Single = solver.DistributeCandiesSinglePass(tc6);
            Console.WriteLine($"TC6 Mountain [1, 3, 5, 4, 3, 2, 1] -> Two-Pass: {res6TwoPass}, Single-Pass: {res6Single} (Expected: 18)");
            Debug.Assert(res6TwoPass == 18 && res6Single == 18, "Candy TC6 Failed");

            // Test Case 7: Asymmetric Peak & Long Descent: [1, 2, 87, 87, 87, 2, 1]
            // Expected:
            // Pass 1: [1, 2, 3, 1, 1, 1, 1]
            // Pass 2: [1, 2, 3, 1, 3, 2, 1] -> Sum = 13
            int[] tc7 = { 1, 2, 87, 87, 87, 2, 1 };
            int res7TwoPass = solver.DistributeCandiesTwoPass(tc7);
            int res7Single = solver.DistributeCandiesSinglePass(tc7);
            Console.WriteLine($"TC7 Ratings [1, 2, 87, 87, 87, 2, 1] -> Two-Pass: {res7TwoPass}, Single-Pass: {res7Single} (Expected: 13)");
            Debug.Assert(res7TwoPass == 13 && res7Single == 13, "Candy TC7 Failed");

            // Test Case 8: Single child
            int[] tc8 = { 42 };
            Debug.Assert(solver.DistributeCandiesTwoPass(tc8) == 1, "Candy TC8 Failed");
            Debug.Assert(solver.DistributeCandiesSinglePass(tc8) == 1, "Candy TC8 Single Failed");

            Console.WriteLine("  Candy Distribution: All 8 test suites passed!");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity Matrix

| Algorithm | Stage | Time Complexity | Auxiliary Space | Cache Hierarchy Profile | Allocation Rate |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Course Schedule III** | Initial Sort | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ or $\mathcal{O}(\log N)$ | Sequential scan, high L1/L2 prefetcher hit rate | Zero heap allocation if sorting in-place |
| **Course Schedule III** | Regret Eviction Loop | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ (Heap) | Pointer-chasing / non-contiguous heap array indexing | Heap array resizing up to $\mathcal{O}(N)$ elements |
| **Candy (Two-Pass)** | Left Sweep + Right Sweep | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Strictly sequential array access; 100% hardware prefetcher friendly | Single integer array allocation of size $N$ |
| **Candy (Single-Pass)** | Slope Tracking Loop | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | Single streaming pass over input array; zero temporary memory | **Zero heap allocation**; runs entirely in registers |

---

### 3.2 Micro-Architectural Deep-Dive: Heap Sifts vs Streaming Array SIMD

#### 1. Binary Heap Cache Behavior in Course Schedule III
In `CourseScheduleIIISolver`, accepted course durations are maintained in an implicit binary heap represented as a contiguous array:
- The root resides at index $0$. Children of node $i$ reside at indices $2i + 1$ and $2i + 2$.
- When a regret swap occurs (`t_i < maxHeap.Peek()`), we execute a `Dequeue()` followed by an `Enqueue(t_i)`.
- During `Dequeue()`, the last element in the heap is swapped to index $0$, and sift-down traverses from root to leaf along depth $D = \log_2 K$.
- At depth $d \ge 5$ ($2^5 = 32$ nodes), sibling nodes jump across distinct 64-byte CPU cache lines. Every sift-down level incurs a potential L1/L2 data cache miss.
- **Staff Optimization Insight:** To minimize cache thrashing when $N = 10^5$, an explicit `ReplaceRoot(t_i)` operation avoids performing two separate traversals (one sift-down for dequeue and one sift-up for enqueue), halving the number of cache misses.

#### 2. Vector Streaming & Hardware Prefetching in Candy
In the Two-Pass Candy algorithm, both sweeps traverse contiguous 32-bit integers in monotonic sequence:
- During the left-to-right pass, the processor's hardware stream prefetcher detects the linear stride of $+4$ bytes, loading subsequent cache lines from DRAM into L3 and L1 data cache long before the instruction decoder requests them.
- During the right-to-left pass, modern x86/ARM prefetchers equally support backwards strides of $-4$ bytes.
- However, the Single-Pass Slope algorithm exhibits a superior cache footprint: it touches the input ratings array exactly once. Because only four primitive CPU registers (`up`, `down`, `peak`, `totalCandies`) are maintained, auxiliary space is strictly $\mathcal{O}(1)$. The algorithm achieves maximum IPC (Instructions Per Cycle) and zero garbage collection pressure.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Mock Interview Walkthrough 1: Course Schedule III
**Interviewer Prompt:** *"Given `courses = [[100, 200], [200, 1300], [1000, 1250], [2000, 3200]]`, demonstrate your solution step-by-step and prove its correctness."*

#### Step 1: Sort by Deadline Ascending
$$\text{Sorted Courses} = [C_1(100, 200), C_2(1000, 1250), C_3(200, 1300), C_4(2000, 3200)]$$

#### Step 2: Step-by-Step Execution Trace Table

| Step | Candidate Course | Heap Before | Total Time Before | Decision Logic | Action | Heap After | Total Time After |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **1** | $C_1: (100, 200)$ | `[]` | $0$ | $0 + 100 \le 200$ (Fits) | Accept $C_1$ | `[100]` | $100$ |
| **2** | $C_2: (1000, 1250)$ | `[100]` | $100$ | $100 + 1000 = 1100 \le 1250$ (Fits) | Accept $C_2$ | `[1000, 100]` | $1100$ |
| **3** | $C_3: (200, 1300)$ | `[1000, 100]` | $1100$ | $1100 + 200 = 1300 \le 1300$ (Fits!) | Accept $C_3$ | `[1000, 100, 200]` | $1300$ |
| **4** | $C_4: (2000, 3200)$ | `[1000, 100, 200]` | $1300$ | $1300 + 2000 = 3300 > 3200$ (Conflict). $\text{Peek} = 1000 < 2000$. Cannot reduce time. | Reject $C_4$ | `[1000, 100, 200]` | $1300$ |

**Final Result:** 3 courses ($C_1, C_2, C_3$). Total time = $1300 \le 1300$.

Now let's trace what happens if we had an incoming course $C_5: (300, 1350)$:
- $T + 300 = 1300 + 300 = 1600 > 1350$ (Conflict).
- But $\text{MaxHeap.Peek()} = 1000 > 300$!
- **Regret Eviction:** Evict $1000$, accept $300$.
- New total time = $1300 - 1000 + 300 = 600$.
- We retained 3 courses, but our completion time plummeted from $1300$ down to $600$, creating $750$ units of headroom for all future courses!

---

### 4.2 Mock Interview Walkthrough 2: Candy Allocation
**Interviewer Prompt:** *"Given `ratings = [1, 2, 87, 87, 87, 2, 1]`, trace both your Two-Pass and Single-Pass algorithms."*

#### Two-Pass Execution Trace:
- **Initial:** `candies = [1, 1, 1, 1, 1, 1, 1]`
- **Pass 1 (Left to Right):**
  - $i=1$: $R[1]=2 > R[0]=1 \implies c[1] = c[0] + 1 = 2$. `candies = [1, 2, 1, 1, 1, 1, 1]`
  - $i=2$: $R[2]=87 > R[1]=2 \implies c[2] = c[1] + 1 = 3$. `candies = [1, 2, 3, 1, 1, 1, 1]`
  - $i=3$: $R[3]=87 == R[2]=87 \implies$ no increase. `candies = [1, 2, 3, 1, 1, 1, 1]`
  - $i=4$: $R[4]=87 == R[3]=87 \implies$ no increase. `candies = [1, 2, 3, 1, 1, 1, 1]`
  - $i=5$: $R[5]=2 < R[4]=87 \implies$ no increase.
  - $i=6$: $R[6]=1 < R[5]=2 \implies$ no increase.
  - *End of Pass 1:* `candies = [1, 2, 3, 1, 1, 1, 1]`
- **Pass 2 (Right to Left with Max):**
  - $i=5$: $R[5]=2 > R[6]=1 \implies c[5] = \max(1, c[6] + 1) = \max(1, 2) = 2$.
  - $i=4$: $R[4]=87 > R[5]=2 \implies c[4] = \max(1, c[5] + 1) = \max(1, 3) = 3$.
  - $i=3$: $R[3]=87 == R[4]=87 \implies$ no increase. $c[3] = 1$.
  - $i=2$: $R[2]=87 == R[3]=87 \implies$ no increase. $c[2] = 3$.
  - $i=1$: $R[1]=2 < R[2]=87 \implies$ no increase. $c[1] = 2$.
  - $i=0$: $R[0]=1 < R[1]=2 \implies$ no increase. $c[0] = 1$.
  - *End of Pass 2:* `candies = [1, 2, 3, 1, 3, 2, 1]`
- **Sum:** $1 + 2 + 3 + 1 + 3 + 2 + 1 = \mathbf{13}$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Weighted Regret Scheduling ($1 \mid \mid \sum w_j U_j$)
- **Problem Statement:** In Course Schedule III, each course has an associated reward/weight $w_i$. If two courses conflict with deadlines, evicting the longest course might sacrifice an enormous weight. Does the greedy regret algorithm still guarantee an optimal solution when jobs have arbitrary weights $w_i$?
- **Staff-Level Analysis:**
  - **No.** The problem $1 \mid \mid \sum w_j U_j$ (minimizing weighted number of late jobs) is known to be **NP-hard** in the weak sense!
  - It reduces directly to the **0/1 Knapsack Problem**.
  - *Counterexample:*
    - Course A: Duration 10, Deadline 10, Weight 100.
    - Course B: Duration 1, Deadline 10, Weight 1.
    - If a third Course C arrives requiring duration 9 by deadline 10 with weight 50:
    - Pure regret based on duration evicts Course A (duration 10) to accept Course B (duration 1), forfeiting 100 weight for 1 weight.
  - *Optimal Strategy:* When weights are arbitrary, one must pivot to **Dynamic Programming** with pseudo-polynomial time $\mathcal{O}(N \sum w_i)$ or Branch-and-Bound search.

### Exercise 5.2: Candy with K-Neighborhood Constraints
- **Problem Statement:** Suppose the candy distribution constraint is extended such that each child must have strictly more candies than *any* child within a radius of $K$ positions if their rating is strictly higher:
  $$\forall j \in [i-K, i+K], \quad R[i] > R[j] \implies c[i] > c[j]$$
- **Staff-Level Analysis:**
  - For $K = 1$, the dependency graph is a collection of simple path trees (1D line).
  - For $K > 1$, each node has up to $2K$ directed incoming/outgoing edges.
  - Can we still use simple multi-pass linear sweeps?
  - *Solution:* The dependency graph is still a **Directed Acyclic Graph (DAG)** because edges only go from strictly smaller ratings to strictly larger ratings ($R[i] > R[j]$ prohibits directed cycles).
  - We sort all children by rating ascending in $\mathcal{O}(N \log N)$ (or bucket sort in $\mathcal{O}(N)$).
  - We process children in increasing order of rating:
    $$c[i] = 1 + \max\left(\{0\} \cup \{c[j] : |i - j| \le K \land R[j] < R[i]\}\right)$$
  - Using a **Segment Tree** or **Sliding Window Monotonic Deque**, the range maximum query over $[i-K, i+K]$ can be evaluated in $\mathcal{O}(\log N)$ or $\mathcal{O}(1)$ amortized time. Total complexity: $\mathcal{O}(N \log N)$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```mermaid
flowchart TD
    Start["Optimization Problem"] --> Q1{"Is the objective to maximize/minimize<br/>under sequential choices?"}
    Q1 -- No --> Other["Divide & Conquer / Brute Force"]
    Q1 -- Yes --> Q2{"Does a local greedy choice<br/>provably avoid suboptimality?"}
    
    Q2 -- "No (Decisions depend on future state)" --> DP["Dynamic Programming<br/>(e.g., 0/1 Knapsack, Longest Common Subseq)"]
    Q2 -- "Yes (Exchange / Matroid Holds)" --> Q3{"Are there conflicting dual constraints<br/>(e.g. deadlines + processing times)?"}
    
    Q3 -- "Yes" --> Regret["Greedy with Regret / Eviction<br/>(e.g. Course Schedule III, Refueling Stops)<br/>Data Structure: Max-Heap / Priority Queue"]
    Q3 -- "No" --> Q4{"Are constraints localized to adjacent neighbors<br/>in multiple directions?"}
    
    Q4 -- "Yes" --> MultiPass["Multi-Pass Decoupled Sweeps<br/>(e.g. Candy, Trapping Rain Water)<br/>Data Structure: Monotonic Two-Pass / Peak-Valley"]
    Q4 -- "No" --> PureSort["Pure Monotonic Sorting / Two Pointers<br/>(e.g. Interval Scheduling, Gas Station)<br/>Data Structure: Sorted Array / Sweep-Line"]
```

### The Grand Greedy Decision Matrix

| Problem Pattern | Invariant Formulation | Primary Data Structure | Exchange Argument Pattern | Typical Complexity |
| :--- | :--- | :--- | :--- | :--- |
| **Interval Scheduling** | Earliest Finish Time leaves maximum remaining time window | Sorted Array / Sweep-Line | Swap $i^*$ with first finishing interval $g_1$; remaining capacity $\ge$ optimal | $\mathcal{O}(N \log N)$ Time, $\mathcal{O}(1)$ Space |
| **Resource Allocation** | Min-Heap tracks earliest available resource | Priority Queue / Segment Tree | Allocate cheapest compatible resource; preserves free resources | $\mathcal{O}(N \log K)$ Time, $\mathcal{O}(K)$ Space |
| **Matroid Basis** | Augmentation Axiom ensures all maximal sets equal rank | Disjoint Set Union (DSU) | Rado-Edmonds Theorem; safe edge lemma on cuts and cycles | $\mathcal{O}(E \alpha(V))$ Time, $\mathcal{O}(V)$ Space |
| **Regret Eviction** | Evicting max duration preserves count while strictly minimizing total elapsed time | Max-Heap / Priority Queue | Swapping $t_k < t_{\max}$ strictly expands feasibility for all future deadlines | $\mathcal{O}(N \log N)$ Time, $\mathcal{O}(N)$ Space |
| **Local Inequalities** | Decoupling bidirectional DAG into independent monotonic passes | Two-Pass Arrays or Peak-Valley Registers | $\max(c[i], c[i+1]+1)$ satisfies right condition without invalidating left condition | $\mathcal{O}(N)$ Time, $\mathcal{O}(1)$ or $\mathcal{O}(N)$ Space |

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: Spoken Synthesis Delivery
**Question:** In an interview setting, you have 60 seconds to explain why Greedy is chosen over Dynamic Programming for Course Schedule III. What is your response?
**Answer:** *"In Course Schedule III, a standard DP state would require $dp[i, t]$, representing the maximum courses achievable considering the first $i$ courses at elapsed time $t$. Because deadlines can be up to $10^9$ and $N = 10^4$, the state space $N \times D$ explodes to $10^{13}$ states, making DP completely intractable in both time and memory.*
*Instead, the problem possesses a matroid-like exchange property when decoupled: by sorting jobs by deadline, we process them in strict chronological commitment order. When a deadline violation occurs at job $i$, we do not need to backtrack or branch; we simply identify the longest duration job accepted so far via a Max-Heap. Swapping that job for job $i$ strictly preserves our current course count while reducing total elapsed time by $t_{\max} - t_i > 0$. This strictly expands our time buffer for all subsequent deadlines. Because the exchange invariant is strictly monotonic, Greedy with Regret finds the global optimum in $\mathcal{O}(N \log N)$ time and $\mathcal{O}(N)$ space."*

### Checkpoint 2: The Idempotence of the Max Operator
**Question:** In the Candy problem, why does the second pass use $c[i] = \max(c[i], c[i+1] + 1)$ rather than simply assigning $c[i] = c[i+1] + 1$?
**Answer:** *If child $i$ has a higher rating than child $i-1$, Pass 1 assigned $c[i] = c[i-1] + 1$. Suppose $c[i-1] = 4$, so $c[i] = 5$. In Pass 2, child $i$ also has a higher rating than child $i+1$, but child $i+1$ has $c[i+1] = 1$. If we blindly assigned $c[i] = c[i+1] + 1 = 2$, we would satisfy the right neighbor constraint ($2 > 1$), but we would catastrophically violate the left neighbor constraint because child $i$ would now have fewer candies than child $i-1$ ($2 \le 4$). By using $\max(c[i], c[i+1] + 1)$, we enforce $c[i] = \max(5, 2) = 5$, ensuring child $i$ remains strictly greater than BOTH the left neighbor ($5 > 4$) and the right neighbor ($5 > 1$).*

### Checkpoint 3: Equal Ratings Edge Case in Candy
**Question:** How does the Candy allocation specification treat adjacent children with identical ratings ($R[i] == R[i-1]$), and why does this simplify the problem?
**Answer:** *The problem specification explicitly states: 'Children with a higher rating get more candies than their neighbors.' It does NOT require children with equal ratings to receive equal candies! If two neighbors have equal ratings, say $R = [1, 2, 2]$, the middle child must have more candies than the first child ($c = [1, 2, ?]$), but the third child is not strictly higher or lower than the second child, so the third child can simply receive $1$ candy ($c = [1, 2, 1]$). Equal ratings act as **reset points / plateaus** in the dependency graph, decoupling dependencies and allowing valleys to restart at candy count 1.*

### Checkpoint 4: The Role of Non-Negative Weights in Regret Eviction
**Question:** What happens to the Course Schedule III algorithm if durations $t_i$ can be negative?
**Answer:** *If durations could be negative (e.g. taking a course provides energy/time credits), the problem ceases to be solvable via greedy regret. A negative duration job would create time travel paradoxes where taking a course decreases total completion time without evicting anything. Furthermore, durations could cancel out prior jobs arbitrarily, violating the monotonic subproblem property. The greedy exchange argument fundamentally depends on $t_i \ge 0$, which ensures total elapsed time is monotonically non-decreasing except during deliberate eviction.*

### Checkpoint 5: Staff-Level Trade-Off: Two-Pass Vector vs Single-Pass Slope
**Question:** In a production distributed streaming system processing billions of metric ratings per second, would you choose the Two-Pass Vector algorithm or the Single-Pass Slope algorithm for Candy-like constraint allocation?
**Answer:** *The **Single-Pass Slope algorithm** is overwhelmingly superior for streaming high-throughput systems. The Two-Pass Vector algorithm requires allocating an array of size $N$, creating $\mathcal{O}(N)$ memory allocations that trigger Garbage Collection (GC) pauses and requiring two full passes across memory. In contrast, the Single-Pass algorithm maintains only 4 CPU registers (`up`, `down`, `peak`, `totalCandies`), requires **zero heap allocations**, operates in a single forward streaming pass, and exhibits zero memory bandwidth overhead beyond reading the input stream. It runs entirely inside CPU registers and L1 cache.*

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 293 (Week 42)` |
| **Title** | Week 42 — Day 293: Phase 10 Grand Capstone Assessment & Big Tech Staff-Level Greedy Mock Interview Simulation |
| **Phase / Week** | Phase 10 Greedy And Mst — Week 42 Matroid Theory Scheduling Theory |
| **Direct Prerequisite** | [day-292-greedy-extreme-queue-reconstruction-height-candy](day-292-greedy-extreme-queue-reconstruction-height-candy.md) |
| **Primary Concrete Artifacts** | `Phase10GrandCapstoneEngine`, `Course`, `SchedulingDecision`, `CourseScheduleIIISolver` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, synthesize cross-pattern selection rules, verify invariants under combined constraints, and profile end-to-end tradeoffs.
- **Prerequisite Math & Syntax Refresher:** Greedy-choice property, exchange argument proof template, matroid axioms (hereditary + exchange property), Kraft-McMillan inequality for prefix codes, and MST cut/cycle properties.
- **In Scope:** Interval scheduling, Huffman coding, MST algorithms (Kruskal/Prim/Borůvka), matroid optimization, scheduling theory, and online competitive analysis.
- **Out of Scope:** General integer linear programming (Phase 14) and NP-hard scheduling approximations (Week 67–68).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** locally optimal choice sequence producing a globally optimal feasible solution; **Interface:** `Schedule`, `BuildHuffmanTree`, `BuildMst`; **Representation:** sorted input array or priority queue; **Implementation:** sort-then-scan or greedy priority extraction.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: problem satisfies greedy-choice and optimal substructure (verify via exchange proof before coding!). Edge inputs: empty input, tied priorities/deadlines, disconnected graph (minimum spanning *forest*), zero-frequency symbols.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; typically dominated by initial $O(N \log N)$ sort or $O(N \log N)$ heap extractions, with $O(1)$–$O(N)$ auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 6 intervals sorted by earliest finish time or 5 symbol frequencies merged into a Huffman tree. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Single item/symbol (Huffman code length 1, not 0!), all identical weights/deadlines, and disconnected graph. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Classic greedy counterexamples: sorting intervals by *earliest start time* or *shortest duration* (suboptimal count), and non-canonical coin system `{1, 3, 4}` for target `6` (greedy picks `4+1+1=3` coins vs optimal `3+3=2`). | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Exchange-argument invariant: after $k$ greedy steps, there exists an optimal solution $OPT$ that agrees with the greedy partial solution on the first $k$ choices.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Array.Sort`, `System.Collections.Generic.PriorityQueue<TElement, TPriority>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs`
  - `src/libraries/System.Collections/src/System/Collections/Generic/PriorityQueue.cs`
- **Runtime Guarantees, Optimizations & Limitations:** When sorting structs by a greedy key, implement `IComparer<T>` as a `struct` (or use `Span<T>.Sort(Comparison<T>)`) to allow JIT devirtualization and avoid delegate/boxing allocations.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random intervals/weights, heavily overlapping intervals, and skewed zipfian symbol frequencies. |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^5, 10^6\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `Phase10GrandCapstoneEngine`, `Course`, `SchedulingDecision`, `CourseScheduleIIISolver` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Sort compact value-type structs (`readonly struct Interval`) in place on `Span<T>` to avoid reference-type indirection and GC pressure during sorting.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
