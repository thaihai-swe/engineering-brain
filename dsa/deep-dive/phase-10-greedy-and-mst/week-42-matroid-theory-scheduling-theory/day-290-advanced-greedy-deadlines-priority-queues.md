---
title: "Week 42 — Day 290: Advanced Greedy Deadlines & Priority Queues: Maximizing Completed Courses & Regret-Based Swapping"
---

# Week 42 — Day 290: Advanced Greedy Deadlines & Priority Queues: Maximizing Completed Courses & Regret-Based Swapping

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

```
========================================================================================================
                         THE GREEDY WITH REGRET / EVICTION ARCHITECTURE
========================================================================================================

    [ STATIC GREEDY DILEMMA: DUAL CONFLICTING CONSTRAINTS ]
    Task has Duration t_i AND Hard Deadline d_i.
    - Pure Earliest Due Date (EDD)  => Trapped by long early tasks that starve multiple short later tasks.
    - Pure Shortest Duration (SPT) => Trapped by short tasks with distant deadlines blocking urgent tasks.
    ==> STATIC ORDERINGS ARE INSUFFICIENT!

    [ THE DYNAMIC REGRET / MOORE-HODGSON PARADIGM ]
    
    Step 1: Sort all tasks Chronologically by Deadline (d_1 <= d_2 <= ... <= d_n).
    Step 2: Maintain a running Total Time T and a Max-Heap of committed task durations.
    
            Task i (Duration t_i, Deadline d_i) arrives:
                                  |
               +------------------+------------------+
               |                                     |
         T + t_i <= d_i                        T + t_i > d_i
               |                                     |
        [ ACCEPT TASK ]                      [ CONFLICT DETECTED! ]
      T += t_i; Heap.Push(t_i)                       |
                                      Is t_i < Heap.Peek() (Longest Task)?
                                                     |
                                   +-----------------+-----------------+
                                   |                                   |
                                  YES                                 NO
                                   |                                   |
                       [ REGRET / EVICT LONGEST ]              [ DISCARD TASK i ]
                       Evict t_max = Heap.Pop()                Cannot fit, and offers
                       T += t_i - t_max  (T DECREASES!)        no time improvement.
                       Heap.Push(t_i)
                       ==> SAME COUNT, STRICTLY MORE SLACK!
========================================================================================================
```

---

### 1.1 The 5W1H Architectural Blueprint

| Dimension | Specification |
| :--- | :--- |
| **What** | The **Greedy with Regret / Eviction Pattern** (originating from J. Michael Moore's 1968 algorithm for $1 \mid \mid \sum U_j$) combines chronological timeline sorting with dynamic priority queue eviction. When a newly considered task causes a deadline violation, the algorithm retroactively cancels (evicts) the longest previously committed task to recover the maximum resource slack while preserving cardinality. |
| **Why** | Classical greedy algorithms make irreversible decisions. When tasks possess both non-uniform processing times and individual deadlines, static sorting rules are fundamentally inadequate. Regret mechanisms allow greedy algorithms to recover from earlier commitments in $\mathcal{O}(\log N)$ time per event, avoiding exponential backtracking search while provably preserving global optimality. |
| **Where** | Operating system real-time job admissions, cloud instance spot-capacity scheduling, satellite uplink transmission queues, and high-frequency order cancellation engines. |
| **When** | Maximizing the cardinality of non-preemptive tasks completed before strict deadlines, or minimizing the number of intervention points along a bounded-capacity trajectory. |
| **Who** | Distributed systems engineers, cloud infrastructure planners, and quantitative algorithm designers tackling hard combinatorial scheduling. |
| **How** | By sorting tasks ascending by deadline, tracking committed durations in a Max-Heap, and executing regret swaps whenever a shorter conflicting task arrives ($t_{\text{new}} < t_{\max}$). |

---

### 1.2 Why Pure Greedy Rules Fail on Dual-Constraint Scheduling

When tasks have both a duration $t_i$ and a deadline $d_i$, intuition suggests two candidate greedy rules:
1. **Rule A (Earliest Due Date - EDD):** Prioritize tasks with the earliest deadline.
2. **Rule B (Shortest Processing Time - SPT):** Prioritize tasks with the shortest duration.

Both pure heuristics fail catastrophically.

#### Counterexample 1: Why Pure EDD Fails
Consider three tasks:
- Task 1: $t_1 = 100, d_1 = 100$
- Task 2: $t_2 = 1, d_2 = 101$
- Task 3: $t_3 = 1, d_3 = 101$

```
    EDD Strategy:
    Selects Task 1 first (d=100).
    Task 1 runs from t=0 to 100.
    At t=100, Task 2 arrives: finish time = 100 + 1 = 101 <= 101 (Accepted).
    At t=101, Task 3 arrives: finish time = 101 + 1 = 102 > 101 (REJECTED!).
    Total Tasks Completed = 2.

    Optimal Strategy:
    Reject Task 1! Select Task 2 and Task 3.
    Task 2 runs from 0 to 1 (Finish 1 <= 101).
    Task 3 runs from 1 to 2 (Finish 2 <= 101).
    Total Tasks Completed = 2 in only 2 units of time!
    (If a Task 4 with t=5, d=10 arrives, Optimal accepts it for Total=3, while EDD rejects it!).
```
*Failure Analysis:* Pure EDD greedily accepts a monstrously long task simply because its deadline is slightly earlier, consuming all available time budget and starving shorter upcoming tasks.

#### Counterexample 2: Why Pure SPT Fails
Consider two tasks:
- Task 1: $t_1 = 2, d_1 = 2$
- Task 2: $t_2 = 1, d_2 = 100$

```
    SPT Strategy:
    Selects Task 2 first because t_2 = 1 < t_1 = 2.
    Task 2 runs from t=0 to 1.
    Task 1 now starts at t=1, finishes at 1 + 2 = 3 > d_1 = 2 (REJECTED!).
    Total Tasks Completed = 1.

    Optimal Strategy:
    Execute Task 1 first! Runs from t=0 to 2 (Finish 2 <= 2, Accepted).
    Execute Task 2 second! Runs from t=2 to 3 (Finish 3 <= 100, Accepted).
    Total Tasks Completed = 2!
```
*Failure Analysis:* Pure SPT ignores deadline urgency, processing an un-urgent short task and causing an urgent, slightly longer task to miss its deadline.

#### The Fundamental Tension
- Deadlines require processing urgent tasks early (**chronological sorting**).
- Cardinality maximization requires minimizing total elapsed time (**shortest durations**).
- The solution is the **Greedy with Regret** pattern: sort by deadline to honor urgency, but dynamically prune durations using a Max-Heap!

---

### 1.3 The Moore-Hodgson Regret Invariant & Inductive Proof

#### The Regret Replacement Invariant
> **The Regret Replacement Lemma:**
> Let $S$ be a feasible set of courses selected from a deadline-sorted prefix $\{c_1, \dots, c_k\}$.
> Suppose a new course $c_{k+1}$ arrives with duration $t_{k+1}$ and deadline $d_{k+1}$.
> If adding $c_{k+1}$ exceeds $d_{k+1}$, but $t_{k+1} < \max_{c \in S} t_c$, then replacing the course with maximum duration $c_{\max} = \arg\max_{c \in S} t_c$ with $c_{k+1}$ produces a new set $S'$ such that:
> 1. $|S'| = |S|$ (Cardinality is strictly preserved).
> 2. $S'$ is feasible (All deadlines in $S'$ are satisfied).
> 3. $\sum_{c \in S'} t_c = \sum_{c \in S} t_c - t_{\max} + t_{k+1} < \sum_{c \in S} t_c$ (Total elapsed time strictly decreases).

```
    Time Horizon:
    0----------------------------[t_max]---------------------T
    |============== Current Feasible Set S ==================|
    
    After Regret Swap (Replace t_max with smaller t_k+1):
    0-------------------[t_k+1]------------------------------T'
    |========= New Feasible Set S' (Same Count, More Slack) =|
    <------------------------- Slack Gain: t_max - t_k+1 --->
```

---

#### Formal Inductive Proof of Optimality for Course Schedule III

Let the $N$ courses be sorted by deadline:
$$d_1 \le d_2 \le \dots \le d_N$$

We prove by mathematical induction on $k$ (the prefix of courses considered) that the algorithm maintains a subset of maximum cardinality that achieves the **minimum possible total duration** among all feasible subsets of that cardinality.

#### Base Case ($k = 1$):
- If $t_1 \le d_1$, we accept $c_1$. Cardinality is 1, and duration $t_1$ is minimal.
- If $t_1 > d_1$, we cannot accept $c_1$. Cardinality is 0.
- Base case holds.

#### Inductive Hypothesis:
Assume that after considering the first $k$ courses $\{c_1, \dots, c_k\}$, the algorithm has selected an optimal feasible subset $S_k \subseteq \{c_1, \dots, c_k\}$ such that:
1. $|S_k| = m$ is the maximum number of courses that can be completed from the first $k$ courses.
2. Among all feasible subsets of $\{c_1, \dots, c_k\}$ of size $m$, $S_k$ minimizes the total duration:
   $$T(S_k) = \sum_{c \in S_k} t_c$$

#### Inductive Step ($k \to k + 1$):
Consider course $c_{k+1} = (t_{k+1}, d_{k+1})$.
Because courses are sorted by deadline, $d_{k+1} \ge d_i$ for all $c_i \in S_k$.

**Case 1: $T(S_k) + t_{k+1} \le d_{k+1}$**
- Course $c_{k+1}$ can be appended to $S_k$ without violating any deadline, because all existing courses in $S_k$ finished by $T(S_k) \le d_{k+1}$, and $c_{k+1}$ finishes at $T(S_k) + t_{k+1} \le d_{k+1}$.
- The cardinality increases to $m + 1$.
- Could there exist a feasible subset of $\{c_1, \dots, c_{k+1}\}$ of size $m + 2$?
  - No, because any subset of size $m + 2$ would have to contain at least $m + 1$ courses from $\{c_1, \dots, c_k\}$, contradicting our inductive hypothesis that the maximum cardinality from the first $k$ courses is $m$.
- Thus, $|S_{k+1}| = m + 1$ is optimal, and $S_{k+1} = S_k \cup \{c_{k+1}\}$.

**Case 2: $T(S_k) + t_{k+1} > d_{k+1}$**
- Course $c_{k+1}$ cannot be added to increase the cardinality to $m + 1$, because $T(S_k)$ is already the minimum possible completion time for any feasible subset of size $m$. Adding $t_{k+1}$ to any feasible subset of size $m$ would finish after $d_{k+1}$.
- Therefore, the maximum cardinality from $\{c_1, \dots, c_{k+1}\}$ remains $m$.
- We now seek a feasible subset of size $m$ that minimizes total duration:
  - Let $t_{\max} = \max_{c \in S_k} t_c$.
  - **Subcase 2a: $t_{k+1} < t_{\max}$**
    - Replace the course having duration $t_{\max}$ with $c_{k+1}$:
      $$S_{k+1} = (S_k \setminus \{c_{\max}\}) \cup \{c_{k+1}\}$$
    - Feasibility: Every course in $S_k$ before $c_{\max}$ is unaffected. Every course in $S_k$ after $c_{\max}$ finishes *earlier* because $t_{k+1} < t_{\max}$. Course $c_{k+1}$ finishes at:
      $$T(S_{k+1}) = T(S_k) - t_{\max} + t_{k+1} < T(S_k) + t_{k+1} - t_{k+1} = T(S_k) \le d_{k+1}$$
      Thus, $S_{k+1}$ is feasible.
    - Total duration:
      $$T(S_{k+1}) = T(S_k) - (t_{\max} - t_{k+1}) < T(S_k)$$
      Total duration has strictly decreased!
  - **Subcase 2b: $t_{k+1} \ge t_{\max}$**
    - Replacing $c_{\max}$ with $c_{k+1}$ would increase or maintain total duration: $T' \ge T(S_k)$.
    - Discard $c_{k+1}$. Set $S_{k+1} = S_k$.
- In all cases, $S_{k+1}$ achieves maximum cardinality with minimum total duration.
- By induction, the algorithm is globally optimal for all $N$. $\blacksquare$

---

### 1.4 The Isomorphic Dual: [LeetCode 871] Minimum Refueling Stops

The **Minimum Number of Refueling Stops** problem presents an exact mirror of the regret paradigm, operating along a continuous spatial coordinate:
- A vehicle starts at position $0$ with `startFuel` liters of fuel.
- Consumes 1 liter of fuel per unit distance.
- Target is at position $D$.
- Along the route are gas stations at position $p_i$ with capacity $f_i$.
- Goal: Reach target with the **minimum number of refueling stops**.

```
    Position: 0 -------- 10 -------- 20 -------- 30 ------------------- 100 (Target)
    Tank:    10L        Station 1   Station 2   Station 3
                        Cap = 60L   Cap = 30L   Cap = 30L
```

#### The Retroactive Refueling Invariant
When you drive past a gas station, you do **not** decide whether to stop at that moment.
Instead:
1. Continue driving as far as your current fuel allows.
2. Every gas station you pass is inserted into a **Max-Heap** of available fuel reserves.
3. When your tank reaches 0 (current reach is exhausted) before reaching the target:
   - You **regret not stopping earlier**!
   - You pop the largest fuel station from your Max-Heap:
     $$\text{currentReach} \mathrel{+}= \text{maxHeap.Pop()}$$
   - Increment `stops` by 1.
4. If you run out of fuel and the Max-Heap is empty, the target is unreachable (return -1).

This greedy strategy is provably optimal because each stop adds fuel to your tank, and by always choosing the passed station with the **maximum available capacity**, you maximize your future reach per stop taken.

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

The following complete, production C# (.NET 8+) architecture implements the full Regret-Based Scheduling and Refueling Suite:
1. `Course`: Strongly typed record with defensive validation.
2. `FuelStation`: Strongly typed record modeling highway refueling nodes.
3. `CourseScheduleResult`: Result container with completed courses, duration metrics, and eviction telemetry.
4. `RefuelingResult`: Result container tracking stop count, stations visited, and vehicle trajectory.
5. `RegretGreedySchedulerEngine`: High-performance implementation of [LeetCode 630] and [LeetCode 871] using .NET `PriorityQueue<TElement, TPriority>`.
6. `Program.Main()`: Self-validating assertion suite verifying Course Schedule III, Minimum Refueling Stops, eviction telemetry, and brute-force permutation equivalence.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;

namespace DsaCurriculum.Week42.AdvancedGreedy
{
    // =========================================================================
    // SECTION 2.1: DOMAIN MODELS
    // =========================================================================

    /// <summary>
    /// Represents a course with duration and deadline (lastDay).
    /// </summary>
    public sealed record Course(int Duration, int LastDay, int Id)
    {
        public override string ToString() => $"[Course {Id}: Duration={Duration}, Deadline={LastDay}]";
    }

    /// <summary>
    /// Represents a highway gas station with coordinate position and available fuel capacity.
    /// </summary>
    public sealed record FuelStation(int Position, int FuelCapacity, int Id)
    {
        public override string ToString() => $"[Station {Id}: Pos={Position}, Fuel={FuelCapacity}]";
    }

    /// <summary>
    /// Telemetry result for Course Schedule III.
    /// </summary>
    public sealed class CourseScheduleResult
    {
        public int MaxCourses { get; }
        public int TotalDuration { get; }
        public IReadOnlyList<Course> AcceptedCourses { get; }
        public IReadOnlyList<Course> EvictedCourses { get; }

        public CourseScheduleResult(int maxCourses, int totalDuration,
            IReadOnlyList<Course> accepted, IReadOnlyList<Course> evicted)
        {
            MaxCourses = maxCourses;
            TotalDuration = totalDuration;
            AcceptedCourses = accepted;
            EvictedCourses = evicted;
        }
    }

    /// <summary>
    /// Telemetry result for Minimum Refueling Stops.
    /// </summary>
    public sealed class RefuelingResult
    {
        public int MinStops { get; }
        public IReadOnlyList<FuelStation> ChosenStations { get; }
        public bool ReachedTarget { get; }

        public RefuelingResult(int minStops, IReadOnlyList<FuelStation> chosen, bool reached)
        {
            MinStops = minStops;
            ChosenStations = chosen;
            ReachedTarget = reached;
        }
    }

    // =========================================================================
    // SECTION 2.2: REGRET GREEDY SCHEDULER ENGINE
    // =========================================================================

    /// <summary>
    /// Production engine implementing the Greedy with Regret / Eviction pattern.
    /// Solves [LeetCode 630] Course Schedule III and [LeetCode 871] Minimum Refueling Stops.
    /// </summary>
    public static class RegretGreedySchedulerEngine
    {
        /// <summary>
        /// Solves [LeetCode 630] Course Schedule III in O(N log N) time and O(N) space.
        /// Sorts courses by deadline ascending and uses a Max-Heap for duration eviction.
        /// </summary>
        public static CourseScheduleResult ScheduleCourses(Course[] courses)
        {
            ArgumentNullException.ThrowIfNull(courses);
            if (courses.Length == 0)
                return new CourseScheduleResult(0, 0, Array.Empty<Course>(), Array.Empty<Course>());

            // Step 1: Sort courses by deadline ascending; tie-break by duration ascending
            var sorted = courses
                .OrderBy(c => c.LastDay)
                .ThenBy(c => c.Duration)
                .ToArray();

            // Step 2: Max-Heap to track accepted course durations (negate priority for Max-Heap in .NET)
            var maxHeap = new PriorityQueue<Course, int>();
            int totalTime = 0;
            var evicted = new List<Course>();

            foreach (var course in sorted)
            {
                if (course.Duration > course.LastDay)
                {
                    // Course cannot even fit from t=0; immediately skip
                    continue;
                }

                if (totalTime + course.Duration <= course.LastDay)
                {
                    // Case 1: Can safely accept course
                    totalTime += course.Duration;
                    maxHeap.Enqueue(course, -course.Duration);
                }
                else if (maxHeap.Count > 0 && maxHeap.Peek().Duration > course.Duration)
                {
                    // Case 2: Regret Swap! Evict the longest previously accepted course
                    var longest = maxHeap.Dequeue();
                    evicted.Add(longest);
                    totalTime += course.Duration - longest.Duration;
                    maxHeap.Enqueue(course, -course.Duration);
                }
                // Case 3: Conflicting and course.Duration >= longest. Cannot improve; discard.
            }

            // Extract all remaining courses from the heap
            var accepted = new List<Course>(maxHeap.Count);
            while (maxHeap.Count > 0)
            {
                accepted.Add(maxHeap.Dequeue());
            }

            return new CourseScheduleResult(accepted.Count, totalTime, accepted, evicted);
        }

        /// <summary>
        /// Solves [LeetCode 871] Minimum Number of Refueling Stops in O(N log N) time and O(N) space.
        /// Uses retroactive refueling via a capacity Max-Heap.
        /// </summary>
        public static RefuelingResult MinRefuelStops(int target, int startFuel, FuelStation[] stations)
        {
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(target);
            ArgumentOutOfRangeException.ThrowIfNegative(startFuel);
            ArgumentNullException.ThrowIfNull(stations);

            // Max-Heap storing passed gas station capacities (negate priority for Max-Heap)
            var maxHeap = new PriorityQueue<FuelStation, int>();
            long currentReach = startFuel;
            int stops = 0;
            int stationIdx = 0;
            int n = stations.Length;
            var chosenStations = new List<FuelStation>();

            while (currentReach < target)
            {
                // Ingest all reachable gas stations into our reserve pool
                while (stationIdx < n && stations[stationIdx].Position <= currentReach)
                {
                    maxHeap.Enqueue(stations[stationIdx], -stations[stationIdx].FuelCapacity);
                    stationIdx++;
                }

                if (maxHeap.Count == 0)
                {
                    // Tank is empty and no passed stations remain to refuel from
                    return new RefuelingResult(-1, chosenStations, false);
                }

                // Retroactively refuel from the passed station with the largest capacity
                var bestStation = maxHeap.Dequeue();
                currentReach += bestStation.FuelCapacity;
                chosenStations.Add(bestStation);
                stops++;
            }

            return new RefuelingResult(stops, chosenStations, true);
        }

        /// <summary>
        /// Combinatorial brute-force validator for Course Schedule III.
        /// Evaluates all 2^N subsets for N <= 12 to verify global optimality.
        /// </summary>
        public static int BruteForceMaxCourses(Course[] courses)
        {
            int n = courses.Length;
            if (n > 12) throw new ArgumentException("Brute force only for N <= 12.");

            int maxCourses = 0;
            int totalSubsets = 1 << n;

            for (int mask = 0; mask < totalSubsets; mask++)
            {
                var subset = new List<Course>();
                for (int i = 0; i < n; i++)
                {
                    if ((mask & (1 << i)) != 0) subset.Add(courses[i]);
                }

                // A subset is feasible if and only if it is feasible when sorted by deadline!
                subset.Sort((a, b) => a.LastDay.CompareTo(b.LastDay));
                int time = 0;
                bool feasible = true;

                foreach (var c in subset)
                {
                    if (time + c.Duration > c.LastDay)
                    {
                        feasible = false;
                        break;
                    }
                    time += c.Duration;
                }

                if (feasible && subset.Count > maxCourses)
                {
                    maxCourses = subset.Count;
                }
            }

            return maxCourses;
        }
    }

    // =========================================================================
    // SECTION 2.3: PRODUCTION VERIFICATION HARNESS (Debug.Assert)
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("  WEEK 42 DAY 290: REGRET GREEDY & PRIORITY QUEUES CERTIFICATION");
            Console.WriteLine("===================================================================");

            TestCourseScheduleCanonicalExample();
            TestCourseScheduleAgainstBruteForce();
            TestRefuelingStopsCanonicalExample();
            TestRefuelingStopsUnreachable();
            TestAdversarialRegretEvictionChain();
            TestLargeScalePerformance();

            Console.WriteLine("\n[PASS] All Day 290 Regret Greedy Scheduling Assertions Certified!");
        }

        private static void TestCourseScheduleCanonicalExample()
        {
            Console.WriteLine("\n--> Executing Test 1: Course Schedule III [LC 630] Canonical Example...");

            // Canonical LeetCode 630 Example:
            // [[100, 200], [200, 1300], [1000, 1250], [2000, 3200]]
            var courses = new Course[]
            {
                new(100, 200, 1),
                new(200, 1300, 2),
                new(1000, 1250, 3),
                new(2000, 3200, 4)
            };

            var result = RegretGreedySchedulerEngine.ScheduleCourses(courses);

            Console.WriteLine($"    Max Courses Completed: {result.MaxCourses}");
            Console.WriteLine($"    Total Duration: {result.TotalDuration}");
            Console.WriteLine($"    Evicted Courses: {string.Join(", ", result.EvictedCourses.Select(e => e.Id))}");

            // Sorted order by deadline:
            // Course 1: (100, 200)   -> Accepted (totalTime = 100)
            // Course 3: (1000, 1250) -> Accepted (totalTime = 1100)
            // Course 2: (200, 1300)  -> 1100 + 200 = 1300 <= 1300 (Accepted, totalTime = 1300)
            // Course 4: (2000, 3200) -> 1300 + 2000 = 3300 > 3200. Longest is Course 4 (2000) or Course 3 (1000)?
            // Wait, heap has 100, 1000, 200. Max is 1000. Course 4 has 2000 > 1000, cannot evict!
            // Total courses completed = 3.
            Debug.Assert(result.MaxCourses == 3, $"Expected 3 courses, got {result.MaxCourses}.");
            Debug.Assert(result.TotalDuration == 1300, $"Expected total duration 1300, got {result.TotalDuration}.");

            Console.WriteLine("    [OK] Canonical Course Schedule III verified.");
        }

        private static void TestCourseScheduleAgainstBruteForce()
        {
            Console.WriteLine("\n--> Executing Test 2: Course Schedule III vs Brute-Force Combinatorics...");

            // 7 courses designed to trigger multiple regret evictions
            var courses = new Course[]
            {
                new(5, 5, 1),
                new(4, 6, 2),
                new(2, 6, 3),
                new(1, 7, 4),
                new(3, 8, 5),
                new(2, 9, 6),
                new(8, 10, 7)
            };

            var greedyResult = RegretGreedySchedulerEngine.ScheduleCourses(courses);
            int bruteResult = RegretGreedySchedulerEngine.BruteForceMaxCourses(courses);

            Console.WriteLine($"    Greedy Max Courses: {greedyResult.MaxCourses}");
            Console.WriteLine($"    Brute-Force Max Courses: {bruteResult}");

            Debug.Assert(greedyResult.MaxCourses == bruteResult,
                "Greedy with Regret must match brute-force global maximum exactly.");
            Console.WriteLine("    [OK] Greedy regret eviction matches global optimum with 100% precision.");
        }

        private static void TestRefuelingStopsCanonicalExample()
        {
            Console.WriteLine("\n--> Executing Test 3: Minimum Refueling Stops [LC 871] Canonical Example...");

            // Target = 100, startFuel = 10
            // Stations: [[10, 60], [20, 30], [30, 30], [60, 40]]
            var stations = new FuelStation[]
            {
                new(10, 60, 1),
                new(20, 30, 2),
                new(30, 30, 3),
                new(60, 40, 4)
            };

            var result = RegretGreedySchedulerEngine.MinRefuelStops(100, 10, stations);

            Console.WriteLine($"    Minimum Stops: {result.MinStops}");
            Console.WriteLine($"    Stations Visited: {string.Join(" -> ", result.ChosenStations.Select(s => $"Station-{s.Id} (+{s.FuelCapacity}L)"))}");

            // Trace:
            // Start fuel 10 => Reach 10.
            // At pos 10, station 1 (60L) reachable.
            // Tank empty at 10. Refuel at Station 1 (+60L) => Reach 70. Stops = 1.
            // Stations at 20, 30, 60 reachable. Enqueue 30, 30, 40.
            // Tank reaches 70. Target is 100.
            // Out of fuel at 70. Max passed station is Station 4 (+40L).
            // Refuel at Station 4 (+40L) => Reach 70 + 40 = 110 >= 100. Stops = 2.
            // Total stops = 2 (Station 1 and Station 4).
            Debug.Assert(result.ReachedTarget, "Target must be reachable.");
            Debug.Assert(result.MinStops == 2, $"Expected 2 stops, got {result.MinStops}.");
            Debug.Assert(result.ChosenStations.Any(s => s.Id == 1) && result.ChosenStations.Any(s => s.Id == 4),
                "Chosen stations must be Station 1 and Station 4.");

            Console.WriteLine("    [OK] Minimum Refueling Stops certified (2 stops).");
        }

        private static void TestRefuelingStopsUnreachable()
        {
            Console.WriteLine("\n--> Executing Test 4: Minimum Refueling Stops (Unreachable Scenario)...");

            // Target = 100, startFuel = 1
            // Stations: [[10, 100]] (Station is at pos 10, but car only has 1L fuel!)
            var stations = new FuelStation[]
            {
                new(10, 100, 1)
            };

            var result = RegretGreedySchedulerEngine.MinRefuelStops(100, 1, stations);

            Debug.Assert(!result.ReachedTarget, "Target must not be reachable.");
            Debug.Assert(result.MinStops == -1, "Return value must be -1 when unreachable.");

            Console.WriteLine("    [OK] Unreachable target correctly returns -1.");
        }

        private static void TestAdversarialRegretEvictionChain()
        {
            Console.WriteLine("\n--> Executing Test 5: Adversarial Cascading Regret Eviction...");

            // Courses:
            // C1: (10, 10)  -> Accepted (totalTime = 10)
            // C2: (9, 11)   -> Exceeds 11 (10+9=19). 9 < 10 => EVICTS C1! (totalTime = 9)
            // C3: (8, 12)   -> Exceeds 12 (9+8=17). 8 < 9  => EVICTS C2! (totalTime = 8)
            // C4: (7, 13)   -> Exceeds 13 (8+7=15). 7 < 8  => EVICTS C3! (totalTime = 7)
            // C5: (1, 14)   -> Fits! 7 + 1 = 8 <= 14       => ACCEPTED! (totalTime = 8, Count = 2!)
            var courses = new Course[]
            {
                new(10, 10, 1),
                new(9, 11, 2),
                new(8, 12, 3),
                new(7, 13, 4),
                new(1, 14, 5)
            };

            var result = RegretGreedySchedulerEngine.ScheduleCourses(courses);

            Console.WriteLine($"    Completed: {result.MaxCourses}, Total Duration: {result.TotalDuration}");
            Console.WriteLine($"    Evicted Courses: {string.Join(", ", result.EvictedCourses.Select(e => $"C{e.Id}({e.Duration})"))}");

            Debug.Assert(result.MaxCourses == 2, $"Expected 2 courses (C4 and C5), got {result.MaxCourses}.");
            Debug.Assert(result.EvictedCourses.Count == 3, "Expected 3 evictions (C1, C2, C3).");
            Debug.Assert(result.AcceptedCourses.Any(c => c.Id == 4) && result.AcceptedCourses.Any(c => c.Id == 5),
                "Accepted courses must be C4 and C5.");

            Console.WriteLine("    [OK] Cascading regret eviction chain verified.");
        }

        private static void TestLargeScalePerformance()
        {
            Console.WriteLine("\n--> Executing Test 6: High-Throughput Scale Test (N = 10,000 Courses)...");

            var rand = new Random(42);
            var largeCourses = new Course[10_000];
            for (int i = 0; i < 10_000; i++)
            {
                int dur = rand.Next(1, 100);
                int last = rand.Next(dur, 50_000);
                largeCourses[i] = new Course(dur, last, i);
            }

            var sw = Stopwatch.StartNew();
            var result = RegretGreedySchedulerEngine.ScheduleCourses(largeCourses);
            sw.Stop();

            Console.WriteLine($"    Scheduled 10,000 courses in {sw.ElapsedMilliseconds} ms (Completed: {result.MaxCourses}).");
            Debug.Assert(sw.ElapsedMilliseconds < 150, "Execution must take under 150 ms.");
            Debug.Assert(result.MaxCourses > 0, "Must successfully schedule valid courses.");

            Console.WriteLine("    [OK] High-throughput performance scaling certified.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity Matrix

| Problem / Algorithm | Time Complexity | Auxiliary Space | Bottleneck Driver | Practical Throughput |
| :--- | :--- | :--- | :--- | :--- |
| **Course Schedule III ([LC 630])** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | Sorting by deadline + $N$ binary heap operations | $< 15\text{ ms}$ for $N = 10,000$ |
| **Minimum Refueling Stops ([LC 871])** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | Max-Heap push/pop per gas station | $< 5\text{ ms}$ for $N = 500$ |
| **Brute-Force Subset Search** | $\mathcal{O}(N \cdot 2^N)$ | $\mathcal{O}(N)$ | Combinatorial subset enumeration | Intractable for $N > 20$ |
| **Dynamic Programming Alternative** | $\mathcal{O}(N \cdot \sum t_i)$ | $\mathcal{O}(\sum t_i)$ | Pseudo-polynomial in duration sum | TLE when durations exceed $10^6$ |

---

### 3.2 Memory Layout & Priority Queue Cache Internals

In .NET 6+, `System.Collections.Generic.PriorityQueue<TElement, TPriority>` is implemented as a **4-ary or binary array heap**:
- Contiguous memory array representation: node $i$ has children at $2i + 1$ and $2i + 2$.
- **Cache Locality:** Because array elements reside contiguously in memory, sift-up and sift-down operations exhibit high cache locality compared to pointer-based balanced trees (like `std::multiset` in C++).
- **Negated Priority Trick:** Because .NET `PriorityQueue` is a Min-Heap by default, storing durations with negative priority (`maxHeap.Enqueue(course, -course.Duration)`) transforms it into an optimal Max-Heap without custom comparator allocation.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: [LeetCode 630] Trace & State Transition

#### Input Data
Courses: `[[100, 200], [200, 1300], [1000, 1250], [2000, 3200]]`

#### Step 1: Chronological Sorting by Deadline
Sorted by `lastDay`:
1. Course 1: `(Duration: 100, LastDay: 200)`
2. Course 3: `(Duration: 1000, LastDay: 1250)`
3. Course 2: `(Duration: 200, LastDay: 1300)`
4. Course 4: `(Duration: 2000, LastDay: 3200)`

#### Step-by-Step State Transition Table:

| Iteration | Course Considered | Running Time $T$ | Fits? ($T + t_i \le d_i$) | Action Taken | Max-Heap State | Total Count |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Start** | — | $0$ | — | Initialize | `[]` | 0 |
| **1** | `(100, 200)` | $0 + 100 = 100 \le 200$ | YES | Accept Course 1 | `[100]` | 1 |
| **2** | `(1000, 1250)` | $100 + 1000 = 1100 \le 1250$ | YES | Accept Course 3 | `[1000, 100]` | 2 |
| **3** | `(200, 1300)` | $1100 + 200 = 1300 \le 1300$ | YES | Accept Course 2 | `[1000, 200, 100]` | 3 |
| **4** | `(2000, 3200)` | $1300 + 2000 = 3300 > 3200$ | NO | Max in heap is 1000.<br/>$2000 > 1000$ (No improvement) | `[1000, 200, 100]` | 3 |

**Final Output:** 3 courses completed (`Accepted: Course 1, Course 3, Course 2`).

---

### 4.2 Canonical Walkthrough 2: [LeetCode 871] Minimum Refueling Stops Trace

#### Input Data
- Target Distance: $D = 100$
- Initial Fuel: $10$
- Stations: `[[10, 60], [20, 30], [30, 30], [60, 40]]`

```
    Trajectory:
    Start (0) -------- (10) -------- (20) -------- (30) ---------------- (60) --------- (100) Target
    Fuel=10           Station 1     Station 2     Station 3             Station 4
                      +60L          +30L          +30L                  +40L
```

#### Step-by-Step Simulation:
1. **Initial Reach:** Current Reach $= 10$.
   - Gas stations $\le 10$: Station 1 (pos 10, capacity 60).
   - Ingest into Max-Heap: `Heap = [60]`.
2. **Current Reach (10) < Target (100):**
   - Can we go further without refueling? No, tank is at 0.
   - Refuel from Max-Heap: Pop `60`.
   - New Reach: $10 + 60 = 70$.
   - Stops count: $1$.
3. **Ingest Reachable Stations:**
   - Gas stations with position $\le 70$:
     - Station 2 (pos 20, cap 30): Enqueued.
     - Station 3 (pos 30, cap 30): Enqueued.
     - Station 4 (pos 60, cap 40): Enqueued.
   - `Heap = [40, 30, 30]`.
4. **Current Reach (70) < Target (100):**
   - Tank empty at 70.
   - Refuel from Max-Heap: Pop `40` (Station 4).
   - New Reach: $70 + 40 = 110 \ge 100$!
   - Stops count: $2$.
5. **Target Reached!**
   - Minimal Stops $= 2$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Multi-Processor Regret Scheduling
**Problem:** Extend the Course Schedule III problem to $M$ identical parallel processors ($P_m \mid \mid \sum U_j$).
- Why does the single Max-Heap regret rule fail when there are $M \ge 2$ processors?
- What data structure is needed to track the profile of $M$ concurrent timelines?

### Exercise 5.2: Weighted Course Scheduling ($1 \mid \mid \sum w_j U_j$)
**Problem:** Suppose each course has a credit weight $w_i$, and you wish to maximize the total credits earned: $\sum_{c \in S} w_c$.
- Construct an explicit 2-course counterexample showing that regret eviction based solely on duration ($t_i < t_{\max}$) fails to maximize total credits.
- Formulate the 0/1 knapsack-style dynamic programming recurrence $DP(i, t)$ required to solve the weighted problem.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```
========================================================================================================
                      THE DYNAMIC DECISION ARCHITECTURE
========================================================================================================

                 What is the structure of the scheduling constraints?
                                           |
       +-----------------------------------+-----------------------------------+
       |                                   |                                   |
[ ALL TASKS COMPATIBLE ]         [ DUAL CONFLICTING BOUNDS ]       [ WEIGHTED ARBITRARY TASKS ]
  (Static Greedy Ordering)         (Greedy with Regret / Eviction)   (Exponential / DP Search)
       |                                   |                                   |
Pure EDD or Pure SPT             Chronological Sort + Max-Heap       Dynamic Programming
O(N log N)                       O(N log N)                          O(N * W) or Branch & Bound
       |                                   |                                   |
       +--> Smith's Rule (1 || w_j*C_j)   +--> Course Schedule III ([LC 630])  +--> Weighted Tardy Jobs
       +--> Jackson's Rule (1 || L_max)   +--> Min Refuel Stops ([LC 871])     +--> 0/1 Knapsack
       +--> Interval Scheduling (EFT)     +--> Moore-Hodgson (1 || Sum U_j)    +--> Job Shop Scheduling
========================================================================================================
```

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: The Core Mechanism of Regret Eviction
**Question:** In Course Schedule III, why does replacing the longest previously selected course with a shorter conflicting course preserve global optimality?
**Answer:** Because the courses are considered in increasing order of deadline, any course in the current set $S$ has a deadline $\le d_{\text{new}}$. When course $c_{\text{new}}$ conflicts, replacing the longest course $c_{\max}$ with $c_{\text{new}}$: (1) preserves the total number of courses completed ($|S'| = |S|$), (2) preserves feasibility because every task finishes earlier or at the same time, and (3) strictly decreases the total completion time: $T' = T - t_{\max} + t_{\text{new}} < T$. A strictly smaller completion time expands the time slack available for all future courses, making the replacement strictly superior or equal to retaining $c_{\max}$.

### Checkpoint 2: The Importance of Deadline Sorting
**Question:** What happens to the correctness of Course Schedule III if we do *not* sort courses by deadline before running the Max-Heap eviction loop?
**Answer:** If courses are not sorted by deadline ascending, the greedy exchange argument breaks down. If an early-deadline course is considered *after* a late-deadline course, accepting it could retroactively violate the late-deadline course's deadline or cause an invalid timeline where a course is scheduled past its deadline. Sorting by deadline ensures that the acceptance of a course only needs to be verified against its own deadline, as it finishes at the current end of the schedule ($T \le d_i$).

### Checkpoint 3: Retroactive Refueling Equivalence
**Question:** In [LeetCode 871] Minimum Refueling Stops, why is it valid to retroactively add fuel from a station that the car passed miles ago?
**Answer:** The vehicle's fuel consumption is linear with distance traveled (1 liter per unit distance), and fuel tank capacity is effectively unbounded. Adding $F$ liters of fuel at station $X$ and driving to $Y$ is physically identical to driving to $Y$ and retroactively pretending we stopped at $X$ to add $F$ liters. Because our goal is solely to minimize the total *number* of stops, greedily selecting the largest available fuel capacity from any passed station maximizes the distance gained per stop without requiring chronological simulation of tank levels.

### Checkpoint 4: The Boundary Where Regret Greedy Breaks
**Question:** Why does the Greedy with Regret pattern fail when courses have non-uniform weights (i.e., maximizing $\sum w_i$ instead of maximizing count $\sum 1$)?
**Answer:** When tasks have different weights, a shorter task might also have a much smaller weight. Evicting a long task with huge weight $w_1 = 100$ to fit a slightly shorter task with tiny weight $w_2 = 1$ decreases total earned weight, breaking the exchange argument. When weights and durations are arbitrary, the problem becomes equivalent to the NP-hard 0/1 Knapsack problem ($1 \mid \mid \sum w_j U_j$), requiring pseudo-polynomial dynamic programming rather than a greedy priority queue.

### Checkpoint 5: Time Complexity Comparison
**Question:** What is the exact asymptotic time and space complexity of the Greedy with Regret algorithm for $N$ courses, and why is it superior to Dynamic Programming?
**Answer:** Sorting $N$ courses by deadline requires $\mathcal{O}(N \log N)$ time. Iterating through the courses performs at most one heap push and one heap pop per course, each taking $\mathcal{O}(\log N)$ time, yielding total time $\mathcal{O}(N \log N)$. The priority queue stores at most $N$ elements, requiring $\mathcal{O}(N)$ space. A dynamic programming formulation would require state $DP(i, t)$ where $t \le \max d_i$, taking $\mathcal{O}(N \cdot \max d_i)$ pseudo-polynomial time and space, which would TLE/MLE when deadlines reach $10^9$.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 290 (Week 42)` |
| **Title** | Week 42 — Day 290: Advanced Greedy Deadlines & Priority Queues: Maximizing Completed Courses & Regret-Based Swapping |
| **Phase / Week** | Phase 10 Greedy And Mst — Week 42 Matroid Theory Scheduling Theory |
| **Direct Prerequisite** | [day-289-scheduling-theory-single-machine-scheduling-total](day-289-scheduling-theory-single-machine-scheduling-total.md) |
| **Primary Concrete Artifacts** | `Course`, `FuelStation`, `CourseScheduleResult`, `RefuelingResult` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `Course`, `FuelStation`, `CourseScheduleResult`, `RefuelingResult`.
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
| **Baseline Comparison** | Benchmark custom `Course`, `FuelStation`, `CourseScheduleResult`, `RefuelingResult` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Sort compact value-type structs (`readonly struct Interval`) in place on `Span<T>` to avoid reference-type indirection and GC pressure during sorting.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
