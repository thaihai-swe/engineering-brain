---
title: "Week 40 — Day 275: Interval Partitioning & Meeting Rooms: Resource Allocation, Sweep-Line & Priority Queues"
---

# Week 40 — Day 275: Interval Partitioning & Meeting Rooms: Resource Allocation, Sweep-Line & Priority Queues

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

```
+---------------------------------------------------------------------------------------------------------+
|                  INTERVAL SCHEDULING (DAY 274) vs INTERVAL PARTITIONING (DAY 275)                       |
+---------------------------------------------------------------------------------------------------------+
|                                                                                                         |
|   Dimension            Interval Scheduling Maximization (Day 274)   Interval Partitioning (Day 275)     |
|   -----------------    ------------------------------------------   ---------------------------------   |
|   Available Resources: Exactly 1 resource (classroom/worker)        Unlimited pool of resources         |
|   Objective:           Maximize compatible intervals scheduled      Schedule ALL intervals              |
|   Cost Metric:         Cardinality of accepted subset |S|           Minimum count of rooms/colors d     |
|   Sorting Key:         ASCENDING FINISH TIME (f_i ASC)              ASCENDING START TIME (s_i ASC)      |
|   Graph Theory Dual:   Maximum Independent Set on Interval Graph    Minimum Vertex Coloring (χ = ω = d) |
|                                                                                                         |
+---------------------------------------------------------------------------------------------------------+
```

### 1.1 The 5W1H Architectural Blueprint

- **WHO (The Three Viewpoints):**
  - *The Candidate:* Articulating the profound duality between maximizing intervals on one resource versus minimizing resources across all intervals; proving the **Depth Theorem** ($\text{Rooms} = d$) under interview conditions; explaining why start-time sorting is strictly mandatory for partitioning.
  - *The Interviewer:* Probing sensitivity to sweep-line event tie-breaking (why an end event must precede a start event at identical timestamps for half-open intervals); evaluating whether the candidate recognizes that interval graphs are **perfect graphs** where vertex coloring is polynomial ($\mathcal{O}(N \log N)$) rather than NP-hard.
  - *The CLR Runtime & Hardware:* Managing binary heap nodes inside contiguous arrays using .NET 6+ `PriorityQueue<TElement, TPriority>`; avoiding memory allocations during sweep-line event transformations by leveraging contiguous memory blocks (`ReadOnlySpan<Interval>` and `ArrayPool<Event>`).

- **WHAT (Foundational Definitions):**
  - **The Interval Partitioning Problem:** Given a set of $N$ intervals $I = \{ [s_i, f_i) \}_{i=1}^N$, partition $I$ into the minimum number of subsets (rooms or colors) $R_1, R_2, \dots, R_k$ such that within each subset $R_j$, no two intervals overlap.
  - **Interval Depth ($d$):** The maximum number of mutually overlapping intervals at any instantaneous coordinate along the timeline. Formally:
    $$d = \max_{t \in \mathbb{R}} \big| \{ i \in I : s_i \le t < f_i \} \big|$$
  - **The Depth Theorem:** Any valid interval partitioning requires at least $d$ rooms, and there exists a greedy schedule that uses *exactly* $d$ rooms. Therefore:
    $$\text{Optimal Rooms } k^* = d$$

- **WHEN (Decision Boundaries & Failure Modes):**
  - *Choose Interval Partitioning When:* Every task/request must be served without drops; the system dynamically provisions resources (servers, threads, rooms) to meet peak concurrent demand; consolidating overlapping reservations into contiguous blocks ([LeetCode 56]).
  - *Avoid Pure Greedy Allocation When:* Tasks have heterogeneous resource footprints (e.g., Task A requires 4 GB RAM, Task B requires 16 GB RAM). This shifts the problem to **Multi-Dimensional Bin Packing**, which is NP-hard and requires Branch & Bound or Approximation algorithms.

- **WHERE (Physical Memory & Systems Topology):**
  - *Memory Layout:* Event structs represented as compact 12-byte primitives: `(int Time, int Delta, int Id)`. For $N = 500,000$ intervals, $2N = 1,000,000$ events consume exactly 12 MB of memory, streaming sequentially through L2/L3 cache during sorting.
  - *Production Systems:* Kubernetes pod auto-scaling (KEDA concurrency scaling); AWS EC2 spot instance pool sizing; database connection pool sizing (PgBouncer, HikariCP); audio channel mixing in game engines.

- **WHY (The Fundamental Principle of Monotonic Arrival):**
  - Why sort by **Start Time** for Interval Partitioning, but by **Finish Time** for Interval Scheduling?
    - In *Interval Scheduling*, we discard conflicting intervals. To leave the maximum room for the future, we must commit the one that finishes earliest.
    - In *Interval Partitioning*, we cannot discard anything. Intervals arrive in chronological order of their start times. If we sorted by finish time, an interval starting very early but finishing late would be delayed in processing, causing earlier-starting intervals to allocate rooms prematurely without visibility into global concurrency! Sorting by start time guarantees that when interval $i$ arrives, all currently active intervals are genuinely concurrent with $i$.

- **HOW (The Two Implementation Paradigms):**
  - **Paradigm A: The Min-Heap Allocation Engine:** Sort intervals by start time. Maintain a Min-Heap of busy rooms ordered by their current earliest finish time. For each interval, inspect `minHeap.Peek()`. If `peek <= s_i`, reuse that room (pop and push new finish time); otherwise, allocate a new room (push new finish time). Final room count $= \text{minHeap.Count}$.
  - **Paradigm B: The Event Sweep-Line Engine:** Transform each interval $[s_i, f_i)$ into two discrete timestamp events: `(s_i, +1)` (resource acquisition) and `(f_i, -1)` (resource release). Sort all $2N$ events chronologically. Sweep a vertical timeline across the events, tracking running concurrency. Max concurrency encountered $= d$.

---

### 1.2 The Depth Theorem: Rigorous Mathematical Proof

```
===================================================================================
THEOREM: The minimum number of rooms required to schedule an interval set I is 
strictly equal to the depth d of I.
===================================================================================

PART 1: Proving Lower Bound (Rooms >= d)
Let t* be a point on the timeline where the depth reaches its maximum value d:
    |{ i in I : s_i <= t* < f_i }| = d

Let these d mutually overlapping intervals be C = {c_1, c_2, ..., c_d}.
Because every interval in C covers the common point t*, EVERY PAIR of intervals 
in C overlaps with each other!
In graph theory terms, C forms a CLIQUE of size d in the interval graph G.

No two intervals in C can be assigned to the same room, because they all run 
simultaneously at time t*.
Therefore, any valid schedule requires at least |C| = d distinct rooms.
    Rooms >= d.

PART 2: Proving Upper Bound (Greedy Uses At Most d Rooms)
Consider the greedy algorithm that processes intervals sorted ascending by START time:
    s_1 <= s_2 <= ... <= s_N.

When the algorithm considers interval i = [s_i, f_i), let R_active be the set of 
rooms currently occupied by intervals that have NOT yet finished:
    R_active = { intervals j < i : f_j > s_i }

Notice that all intervals in R_active were started at or before s_i (since j < i 
implies s_j <= s_i) and finish strictly after s_i (f_j > s_i).
Therefore, all intervals in R_active overlap at time s_i!

Including the incoming interval i itself, there are exactly:
    |R_active| + 1
intervals that overlap simultaneously at time s_i.

By definition, the maximum number of intervals overlapping at ANY point cannot 
exceed the global depth d.
Therefore:
    |R_active| + 1 <= d
    |R_active| <= d - 1

Since at most d - 1 rooms are currently busy when interval i arrives, there is 
ALWAYS at least one room free among a pool of d rooms (numbered 1 through d).

Therefore, the greedy algorithm will NEVER need to allocate a room numbered d + 1.
The greedy algorithm successfully schedules all N intervals using at most d rooms:
    Rooms <= d.

CONCLUSION:
Since Rooms >= d (Part 1) and Rooms <= d (Part 2):
    Optimal Rooms k* = d.
The greedy algorithm achieves the theoretical lower bound. Q.E.D.
===================================================================================
```

---

### 1.3 The Graph Coloring Equivalence & Perfect Graphs

In general graph theory, the **Vertex Coloring Problem** seeks the minimum number of colors $\chi(G)$ (chromatic number) such that no two adjacent vertices share the same color.
- On general graphs, computing $\chi(G)$ is **NP-hard**, and approximating it within $n^{1-\epsilon}$ is also NP-hard.
- The maximum clique size $\omega(G)$ provides a trivial lower bound: $\chi(G) \ge \omega(G)$.
- For arbitrary graphs, $\chi(G)$ can be arbitrarily larger than $\omega(G)$ (e.g., Grötzsch graph has $\omega = 2$ but $\chi = 4$; Mycielski graphs have $\omega = 2$ and arbitrary $\chi$).

```
+-------------------------------------------------------------------------------+
|                       PERFECT GRAPH THEOREM FOR INTERVALS                     |
+-------------------------------------------------------------------------------+
|                                                                               |
|   A graph G is PERFECT if for every induced subgraph H, χ(H) = ω(H).          |
|                                                                               |
|   Theorem: All Interval Graphs are PERFECT!                                   |
|   - Clique Number:     ω(G) = maximum mutually overlapping intervals = d      |
|   - Chromatic Number:  χ(G) = minimum rooms needed to color all vertices = d  |
|                                                                               |
|   Significance: An NP-hard problem on general graphs collapses to O(N log N)  |
|   greedy sorting on interval graphs!                                          |
|                                                                               |
+-------------------------------------------------------------------------------+
```

---

### 1.4 Sweep-Line Event Disassembly & The Tie-Breaking Invariant

In the Sweep-Line paradigm, 2D interval segments are projected onto 1D timestamp transition events.
For half-open intervals $[s_i, f_i)$, an event occurring at timestamp $T$ can be:
- An **End Event:** Interval finishes at $T$ (`Delta = -1`).
- A **Start Event:** Interval commences at $T$ (`Delta = +1`).

```
The Tie-Breaking Hazard:
Suppose Interval A is [1, 5) and Interval B is [5, 9).
Both intervals touch at timestamp 5.

Case 1 (Correct: End (-1) before Start (+1)):
  - Time 5: Process A's END (-1). Active rooms drops from 1 -> 0.
  - Time 5: Process B's START (+1). Active rooms increases from 0 -> 1.
  - Peak concurrency recorded = 1 room. (CORRECT! B reuses A's room).

Case 2 (Buggy: Start (+1) before End (-1)):
  - Time 5: Process B's START (+1). Active rooms increases from 1 -> 2!
  - Time 5: Process A's END (-1). Active rooms drops from 2 -> 1.
  - Peak concurrency recorded = 2 rooms. (FALSE CONCURRENCY SPIKE!).
```

```
+-------------------------------------------------------------------------------+
|                      THE CANONICAL EVENT SORTING INVARIANT                    |
+-------------------------------------------------------------------------------+
|                                                                               |
|   For Half-Open Intervals [s, f) (Meeting Rooms II):                          |
|       Primary Key:   Time ASC                                                 |
|       Secondary Key: Delta ASC  (i.e., -1 precedes +1)                        |
|                                                                               |
|   For Closed Overlapping Intervals [s, f] (Simultaneous Touching Overlaps):   |
|       Primary Key:   Time ASC                                                 |
|       Secondary Key: Delta DESC (i.e., +1 precedes -1)                        |
|                                                                               |
+-------------------------------------------------------------------------------+
```

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

The following production C# (.NET 8+) class provides:
1. `Interval`: A zero-allocation 16-byte record struct.
2. `Event`: A 12-byte sweep-line event struct with strict tie-breaking logic.
3. `IntervalPartitioningEngine`:
   - `MinRoomsMinHeap`: Solving [LeetCode 253] via priority queue room tracking in $\mathcal{O}(N \log N + N \log K)$.
   - `MinRoomsSweepLine`: Solving [LeetCode 253] via timestamp event sweep in $\mathcal{O}(N \log N)$.
   - `AssignRooms`: Producing explicit room allocation IDs for every interval in $[0, d-1]$.
   - `MergeIntervals`: Solving [LeetCode 56] in $\mathcal{O}(N \log N)$ time and $\mathcal{O}(N)$ space.
4. Comprehensive test harness with self-validating `Debug.Assert` checks.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace GreedyOptimization.IntervalPartitioning
{
    /// <summary>
    /// Represents an immutable half-open interval [Start, End) with an explicit identifier.
    /// </summary>
    public readonly record struct Interval : IComparable<Interval>
    {
        public int Start { get; }
        public int End { get; }
        public int Id { get; }

        public Interval(int start, int end, int id = 0)
        {
            if (start > end)
            {
                throw new ArgumentException(
                    $"Start ({start}) cannot exceed End ({end}).", nameof(start));
            }

            Start = start;
            End = end;
            Id = id;
        }

        /// <summary>
        /// Primary ordering for Interval Partitioning: ASCENDING START TIME.
        /// Secondary ordering: Ascending End time.
        /// </summary>
        public int CompareTo(Interval other)
        {
            int startComp = Start.CompareTo(other.Start);
            return startComp != 0 ? startComp : End.CompareTo(other.End);
        }

        public override string ToString() => $"[Id:{Id}: {Start}, {End})";
    }

    /// <summary>
    /// Represents an instantaneous boundary event on the timeline.
    /// </summary>
    public readonly record struct TimelineEvent : IComparable<TimelineEvent>
    {
        public int Time { get; }
        public int Delta { get; } // -1 for End (release), +1 for Start (acquire)
        public int IntervalId { get; }

        public TimelineEvent(int time, int delta, int intervalId)
        {
            Time = time;
            Delta = delta;
            IntervalId = intervalId;
        }

        /// <summary>
        /// Strict tie-breaking:
        /// 1. Time ASC.
        /// 2. Delta ASC (-1 precedes +1 for half-open intervals so releases happen before acquires).
        /// </summary>
        public int CompareTo(TimelineEvent other)
        {
            int timeComp = Time.CompareTo(other.Time);
            return timeComp != 0 ? timeComp : Delta.CompareTo(other.Delta);
        }

        public override string ToString() => $"Event(T:{Time}, Δ:{Delta}, Id:{IntervalId})";
    }

    /// <summary>
    /// Encapsulates scheduled interval metadata with its assigned resource/room ID.
    /// </summary>
    public readonly record struct ScheduledInterval(Interval Interval, int RoomId);

    /// <summary>
    /// Production-grade engine for solving Interval Partitioning, Meeting Rooms allocation,
    /// and Interval Merging optimizations.
    /// </summary>
    public static class IntervalPartitioningEngine
    {
        /// <summary>
        /// Solves [LeetCode 253] Meeting Rooms II via Min-Heap.
        /// Tracks earliest room availability.
        /// </summary>
        /// <param name="intervals">2D array of interval coordinates [start, end].</param>
        /// <returns>Minimum number of rooms required.</returns>
        /// <remarks>
        /// Time Complexity: O(N log N + N log K), where K is peak concurrency.
        /// Space Complexity: O(K) auxiliary space in heap.
        /// </remarks>
        public static int MinRoomsMinHeap(int[][] intervals)
        {
            if (intervals == null || intervals.Length == 0)
            {
                return 0;
            }

            // Step 1: Sort ascending by start time using safe comparison
            Array.Sort(intervals, (a, b) =>
            {
                int startComp = a[0].CompareTo(b[0]);
                return startComp != 0 ? startComp : a[1].CompareTo(b[1]);
            });

            // PriorityQueue stores: Element = finish time, Priority = finish time (Min-Heap)
            var minHeap = new PriorityQueue<int, int>();

            // Allocate first room
            minHeap.Enqueue(intervals[0][1], intervals[0][1]);

            for (int i = 1; i < intervals.Length; i++)
            {
                int currentStart = intervals[i][0];
                int currentEnd = intervals[i][1];

                // If the earliest room frees at or before currentStart, reuse it!
                if (minHeap.Peek() <= currentStart)
                {
                    minHeap.Dequeue();
                }

                // Push updated/new room finish time
                minHeap.Enqueue(currentEnd, currentEnd);
            }

            return minHeap.Count;
        }

        /// <summary>
        /// Solves [LeetCode 253] Meeting Rooms II via Sweep-Line.
        /// Disassembles intervals into 2N boundary events.
        /// </summary>
        /// <param name="intervals">2D array of interval coordinates [start, end].</param>
        /// <returns>Minimum number of rooms required.</returns>
        /// <remarks>
        /// Time Complexity: O(N log N) dominated by sorting 2N events.
        /// Space Complexity: O(N) for event storage.
        /// </remarks>
        public static int MinRoomsSweepLine(int[][] intervals)
        {
            if (intervals == null || intervals.Length == 0)
            {
                return 0;
            }

            int n = intervals.Length;
            var events = new TimelineEvent[2 * n];

            for (int i = 0; i < n; i++)
            {
                events[2 * i] = new TimelineEvent(intervals[i][0], +1, i);     // Start event
                events[2 * i + 1] = new TimelineEvent(intervals[i][1], -1, i); // End event
            }

            Array.Sort(events);

            int currentRooms = 0;
            int maxRooms = 0;

            foreach (ref readonly TimelineEvent ev in events.AsSpan())
            {
                currentRooms += ev.Delta;
                if (currentRooms > maxRooms)
                {
                    maxRooms = currentRooms;
                }
            }

            return maxRooms;
        }

        /// <summary>
        /// Schedules all intervals and assigns each to an explicit zero-indexed Room ID [0, d-1].
        /// </summary>
        /// <param name="intervals">Input collection of intervals.</param>
        /// <returns>List of scheduled intervals with their bound room IDs.</returns>
        public static List<ScheduledInterval> AssignRooms(ReadOnlySpan<Interval> intervals)
        {
            if (intervals.IsEmpty)
            {
                return new List<ScheduledInterval>();
            }

            Interval[] sorted = intervals.ToArray();
            Array.Sort(sorted);

            // Min-Heap stores (FinishTime, RoomId), prioritized by FinishTime
            var busyRooms = new PriorityQueue<(int FinishTime, int RoomId), int>();
            var freeRoomIds = new PriorityQueue<int, int>(); // Min-Heap of recycled IDs

            var result = new List<ScheduledInterval>(sorted.Length);
            int nextNewRoomId = 0;

            foreach (ref readonly Interval current in sorted.AsSpan())
            {
                // Free all rooms whose intervals have completed before current.Start
                while (busyRooms.Count > 0 && busyRooms.Peek().FinishTime <= current.Start)
                {
                    var freed = busyRooms.Dequeue();
                    freeRoomIds.Enqueue(freed.RoomId, freed.RoomId);
                }

                int assignedRoom;
                if (freeRoomIds.Count > 0)
                {
                    assignedRoom = freeRoomIds.Dequeue();
                }
                else
                {
                    assignedRoom = nextNewRoomId++;
                }

                busyRooms.Enqueue((current.End, assignedRoom), current.End);
                result.Add(new ScheduledInterval(current, assignedRoom));
            }

            return result;
        }

        /// <summary>
        /// Solves [LeetCode 56] Merge Intervals.
        /// Merges all overlapping intervals into contiguous non-overlapping intervals.
        /// </summary>
        /// <param name="intervals">Array of interval bounds [start, end].</param>
        /// <returns>Merged consolidated intervals.</returns>
        public static int[][] MergeIntervals(int[][] intervals)
        {
            if (intervals == null || intervals.Length <= 1)
            {
                return intervals ?? Array.Empty<int[]>();
            }

            // Sort ascending by start time
            Array.Sort(intervals, (a, b) =>
            {
                int startComp = a[0].CompareTo(b[0]);
                return startComp != 0 ? startComp : a[1].CompareTo(b[1]);
            });

            var merged = new List<int[]>(intervals.Length);
            int[] current = intervals[0];
            merged.Add(current);

            for (int i = 1; i < intervals.Length; i++)
            {
                int[] next = intervals[i];

                // If next interval overlaps with current (next.Start <= current.End)
                if (next[0] <= current[1])
                {
                    // Extend boundary if next.End is larger
                    current[1] = Math.Max(current[1], next[1]);
                }
                else
                {
                    // Disjoint: commit next as the new active interval
                    current = next;
                    merged.Add(current);
                }
            }

            return merged.ToArray();
        }
    }

    /// <summary>
    /// Self-validating test harness certifying algorithmic invariants across
    /// meeting rooms, sweep-line events, room assignments, and interval merges.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("🧪 Executing IntervalPartitioningEngine Verification Suite (.NET 8)");
            Console.WriteLine("===================================================================");

            TestMeetingRoomsCanonical();
            TestSweepLineVsMinHeapConsistency();
            TestExplicitRoomAssignmentInvariants();
            TestMergeIntervalsCanonical();
            TestEdgeCasesAndTouchingBoundaries();

            Console.WriteLine("✅ ALL 5 TEST SUITES PASSED! System Invariants Certified.");
            Console.WriteLine("===================================================================");
        }

        private static void TestMeetingRoomsCanonical()
        {
            Console.WriteLine("-> Running TestMeetingRoomsCanonical...");

            // Case 1: [[0,30],[5,10],[15,20]] -> Expected: 2 rooms
            int[][] intervals1 = [[0, 30], [5, 10], [15, 20]];
            int rooms1 = IntervalPartitioningEngine.MinRoomsMinHeap(intervals1);
            Debug.Assert(rooms1 == 2, $"Expected 2, got {rooms1}");

            // Case 2: [[7,10],[2,4]] -> Expected: 1 room
            int[][] intervals2 = [[7, 10], [2, 4]];
            int rooms2 = IntervalPartitioningEngine.MinRoomsMinHeap(intervals2);
            Debug.Assert(rooms2 == 1, $"Expected 1, got {rooms2}");

            Console.WriteLine("   Canonical Meeting Rooms II assertions verified -> OK");
        }

        private static void TestSweepLineVsMinHeapConsistency()
        {
            Console.WriteLine("-> Running TestSweepLineVsMinHeapConsistency...");

            // Complex randomized overlapping schedule
            int[][] intervals =
            [
                [1, 4], [2, 5], [7, 9], [3, 8], [5, 10],
                [8, 12], [4, 6], [10, 15], [6, 11]
            ];

            int heapRooms = IntervalPartitioningEngine.MinRoomsMinHeap(intervals);
            int sweepRooms = IntervalPartitioningEngine.MinRoomsSweepLine(intervals);

            Debug.Assert(heapRooms == sweepRooms,
                $"Discrepancy: Heap={heapRooms}, Sweep={sweepRooms}");

            Console.WriteLine($"   Min-Heap ({heapRooms}) and Sweep-Line ({sweepRooms}) match identically -> OK");
        }

        private static void TestExplicitRoomAssignmentInvariants()
        {
            Console.WriteLine("-> Running TestExplicitRoomAssignmentInvariants...");

            var input = new Interval[]
            {
                new(0, 30, 1),
                new(5, 10, 2),
                new(15, 20, 3)
            };

            List<ScheduledInterval> scheduled = IntervalPartitioningEngine.AssignRooms(input);

            Debug.Assert(scheduled.Count == 3);

            // Group by RoomId and verify that NO intervals in the same room overlap
            var roomSchedules = new Dictionary<int, List<Interval>>();
            foreach (var item in scheduled)
            {
                if (!roomSchedules.ContainsKey(item.RoomId))
                {
                    roomSchedules[item.RoomId] = new List<Interval>();
                }
                roomSchedules[item.RoomId].Add(item.Interval);
            }

            Debug.Assert(roomSchedules.Count == 2, $"Expected exactly 2 rooms, got {roomSchedules.Count}");

            foreach (var kvp in roomSchedules)
            {
                var list = kvp.Value;
                for (int i = 0; i < list.Count - 1; i++)
                {
                    Debug.Assert(list[i].End <= list[i + 1].Start,
                        $"Overlap detected in Room {kvp.Key}: {list[i]} overlaps {list[i + 1]}");
                }
            }

            Console.WriteLine("   All room assignments certified collision-free -> OK");
        }

        private static void TestMergeIntervalsCanonical()
        {
            Console.WriteLine("-> Running TestMergeIntervalsCanonical...");

            // Case 1: [[1,3],[2,6],[8,10],[15,18]] -> [[1,6],[8,10],[15,18]]
            int[][] input1 = [[1, 3], [2, 6], [8, 10], [15, 18]];
            int[][] merged1 = IntervalPartitioningEngine.MergeIntervals(input1);

            Debug.Assert(merged1.Length == 3);
            Debug.Assert(merged1[0][0] == 1 && merged1[0][1] == 6);
            Debug.Assert(merged1[1][0] == 8 && merged1[1][1] == 10);
            Debug.Assert(merged1[2][0] == 15 && merged1[2][1] == 18);

            // Case 2: [[1,4],[4,5]] -> [[1,5]]
            int[][] input2 = [[1, 4], [4, 5]];
            int[][] merged2 = IntervalPartitioningEngine.MergeIntervals(input2);

            Debug.Assert(merged2.Length == 1);
            Debug.Assert(merged2[0][0] == 1 && merged2[0][1] == 5);

            Console.WriteLine("   Merge Intervals [LC 56] assertions verified -> OK");
        }

        private static void TestEdgeCasesAndTouchingBoundaries()
        {
            Console.WriteLine("-> Running TestEdgeCasesAndTouchingBoundaries...");

            // Touching intervals: [1, 5) and [5, 10) require 1 room because endpoint is exclusive
            int[][] touching = [[1, 5], [5, 10]];
            int rooms = IntervalPartitioningEngine.MinRoomsSweepLine(touching);
            Debug.Assert(rooms == 1, $"Touching half-open intervals should need 1 room, got {rooms}");

            // Empty & single item
            Debug.Assert(IntervalPartitioningEngine.MinRoomsMinHeap([]) == 0);
            Debug.Assert(IntervalPartitioningEngine.MinRoomsSweepLine([]) == 0);
            Debug.Assert(IntervalPartitioningEngine.MinRoomsMinHeap([[5, 10]]) == 1);

            Console.WriteLine("   Edge cases and touching boundary assertions -> OK");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Comparative Algorithmic Complexity

$$\begin{array}{|l|c|c|c|l|}
\hline
\textbf{Paradigm} & \textbf{Time: Sort} & \textbf{Time: Process} & \textbf{Aux Space} & \textbf{Practical Performance Rationale} \\ \hline
\text{Min-Heap Engine} & \mathcal{O}(N \log N) & \mathcal{O}(N \log K) & \mathcal{O}(K) & \textbf{Superior when } K \ll N \text{ (few concurrent rooms).} \\ \hline
\text{Sweep-Line Engine} & \mathcal{O}(N \log N) & \mathcal{O}(N) & \mathcal{O}(N) & \textbf{Linear sweep}; \text{higher constant factor sorting } 2N \text{ items.} \\ \hline
\text{Interval Merger} & \mathcal{O}(N \log N) & \mathcal{O}(N) & \mathcal{O}(N) & \text{Single-pass linear boundary expansion.} \\ \hline
\end{array}$$

### 3.2 Min-Heap vs Sweep-Line: When Does Min-Heap Win?

Let $N$ be the total number of intervals and $K = d$ be the peak concurrency.
- **Sweep-Line:** Creates $2N$ events. Sorting $2N$ elements requires approximately:
  $$C_{\text{sweep}} \approx 2N \log_2(2N) = 2N (\log_2 N + 1) = 2N \log_2 N + 2N \text{ comparisons.}$$
- **Min-Heap:** Sorts $N$ intervals ($N \log_2 N$ comparisons), then performs $N$ heap insertions/deletions on a heap of size at most $K$ ($N \log_2 K$ comparisons):
  $$C_{\text{heap}} \approx N \log_2 N + N \log_2 K \text{ comparisons.}$$

When $K \ll N$ (e.g., $N = 1,000,000$ intervals scheduled across $K = 16$ rooms):
- $C_{\text{sweep}} \approx 2 \cdot 10^6 \times 20 \approx 40 \times 10^6$ comparisons.
- $C_{\text{heap}} \approx 10^6 \times 20 + 10^6 \times 4 \approx 24 \times 10^6$ comparisons.
The Min-Heap executes **40% fewer comparisons** and uses **$\sim 99\%$ less auxiliary space** ($\mathcal{O}(K)$ vs $\mathcal{O}(N)$).

### 3.3 Cache Coherency and Object Allocation Analysis

1. **Elimination of Managed Object Headers:** By declaring `Interval` and `TimelineEvent` as `readonly record struct`, each element is stored inline inside contiguous memory buffers without the 16-byte .NET sync-block and method-table pointer headers.
2. **Predictable Branch Prediction in Merging:** In `MergeIntervals`, sorting by start time creates monotonic runs where the branch `next.Start <= current.End` is heavily biased toward true for cluster bursts, enabling hardware branch predictors to achieve $> 98\%$ accuracy.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: [LeetCode 253] Meeting Rooms II

**Problem:** Given an array of meeting time intervals `intervals` where `intervals[i] = [start_i, end_i]`, return the minimum number of conference rooms required.

#### Visual Execution Trace (Min-Heap Approach):
Input: `intervals = [[0, 30], [5, 10], [15, 20]]`

```
Step 1: Sort by start time:
        Meeting 0: [0, 30]
        Meeting 1: [5, 10]
        Meeting 2: [15, 20]

Step 2: Meeting 0 arrives: [0, 30]
        - Min-Heap empty.
        - Allocate Room 1.
        - Min-Heap: [30] (Room 1 frees at 30).

Step 3: Meeting 1 arrives: [5, 10]
        - Earliest room frees at Peek() = 30.
        - Is 30 <= start (5)? FALSE. Room 1 is busy!
        - Allocate Room 2.
        - Min-Heap: [10, 30] (Room 2 frees at 10, Room 1 frees at 30).

Step 4: Meeting 2 arrives: [15, 20]
        - Earliest room frees at Peek() = 10 (Room 2).
        - Is 10 <= start (15)? TRUE! Room 2 is free!
        - Dequeue 10 (reusing Room 2).
        - Enqueue 20 (Room 2 now frees at 20).
        - Min-Heap: [20, 30].

Step 5: All meetings processed.
        Total rooms in heap: minHeap.Count = 2.
        Result: 2 rooms.
```

---

### 4.2 Canonical Walkthrough 2: [LeetCode 56] Merge Intervals

**Problem:** Given an array of `intervals`, merge all overlapping intervals, and return an array of the non-overlapping intervals that cover all intervals in the input.

#### Step-by-Step Execution Trace:
Input: `[[1, 3], [2, 6], [8, 10], [15, 18]]`

```
Initial State:
Sorted: [1, 3], [2, 6], [8, 10], [15, 18]
Merged List: [[1, 3]]
Current Active: [1, 3]

Iteration 1: Inspect [2, 6]
- Does [2, 6] overlap with Current [1, 3]?
  next.Start (2) <= current.End (3) -> YES!
- Extend Current.End:
  current.End = max(3, 6) = 6.
- Active interval updated to [1, 6].
- Merged List now reflects: [[1, 6]].

Iteration 2: Inspect [8, 10]
- Does [8, 10] overlap with Current [1, 6]?
  next.Start (8) <= current.End (6) -> NO! Disjoint!
- Commit [8, 10] as new Current Active.
- Merged List: [[1, 6], [8, 10]].

Iteration 3: Inspect [15, 18]
- Does [15, 18] overlap with Current [8, 10]?
  next.Start (15) <= current.End (10) -> NO! Disjoint!
- Commit [15, 18] as new Current Active.
- Merged List: [[1, 6], [8, 10], [15, 18]].

Final Output: [[1, 6], [8, 10], [15, 18]].
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: [LeetCode 57] Insert Interval
- **Scenario:** You are given an array of non-overlapping intervals sorted by start time, and a new interval `newInterval`. Insert `newInterval` into `intervals` such that `intervals` is still sorted and non-overlapping (merge if necessary).
- **Optimal Three-Stage Sweep ($\mathcal{O}(N)$ Time, $\mathcal{O}(N)$ Space):**
  1. *Stage 1 (Left Disjoint):* Add all intervals ending strictly before `newInterval.Start`.
  2. *Stage 2 (Overlapping Core):* While intervals overlap with `newInterval` (`interval.Start <= newInterval.End`), merge by expanding:
     $$\text{newInterval.Start} = \min(\text{newInterval.Start}, \text{interval.Start})$$
     $$\text{newInterval.End} = \max(\text{newInterval.End}, \text{interval.End})$$
  3. *Stage 3 (Right Disjoint):* Add merged `newInterval`, then append all remaining intervals.

### Exercise 5.2: Minimum Platforms for Railway Station
- **Scenario:** Trains arrive and depart according to fixed schedules. Find minimum platforms needed at a railway station so no train waits.
- **Sweep-Line Solution:** Arrival = $+1$ platform, Departure = $-1$ platform. Sort arrival and departure arrays independently in $\mathcal{O}(N \log N)$ and merge via two-pointer sweep in $\mathcal{O}(N)$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```
+-------------------------------------------------------------------------------+
|                       SYSTEM DESIGN RESOURCE ALLOCATION                       |
+-------------------------------------------------------------------------------+
|                                                                               |
|   1. Database Connection Pooling (HikariCP / PgBouncer):                      |
|      - SQL transactions request connection leases [T_start, T_commit).        |
|      - Depth d determines the exact pool size required to guarantee           |
|        zero connection queuing under peak traffic profiles.                   |
|                                                                               |
|   2. Cloud Autoscaling Groups (AWS EC2 / Kubernetes HPA):                     |
|      - Batch worker pod lifespans modeled as timeline intervals.              |
|      - Computing depth d predicts minimum EC2 instances required to prevent   |
|        SLO-violating scheduling delays.                                       |
|                                                                               |
|   3. Audio DSP Voice Mixing:                                                  |
|      - Sound effects triggered in game engine span audio playback intervals.  |
|      - Min-Heap assigns audio hardware channels to active sound effects;      |
|        caps concurrent voices to hardware mixing limits (e.g. 64 channels).   |
|                                                                               |
+-------------------------------------------------------------------------------+
```

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: Sorting Key Selection Rationale
**Question:** Why must intervals be sorted by START time for Interval Partitioning, whereas they must be sorted by FINISH time for Interval Scheduling Maximization?
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
The difference stems directly from the objective function and resource constraints:
1. **Interval Scheduling (Day 274):** There is only **1 resource**, and we are allowed to discard conflicting intervals. To maximize the total count of accepted intervals, our greedy goal is to leave as much unoccupied timeline as possible for future intervals. Minimizing finish time $f_i$ directly maximizes the remaining window $[f_i, +\infty)$.
2. **Interval Partitioning (Day 275):** There are **unlimited resources**, and we are **forbidden from discarding any interval**. Intervals must be assigned to rooms in the chronological order in which they begin. Sorting by start time $s_i$ ensures that when interval $i$ is processed, all intervals in currently occupied rooms began at or before $s_i$. This guarantees that the algorithm accurately determines which rooms have become vacant versus which rooms are genuinely concurrent, perfectly matching the instantaneous depth $d$.
</details>

---

### Checkpoint 2: The Depth Theorem Lower Bound Proof
**Question:** State the Depth Theorem and prove why no algorithm can ever schedule an interval set using fewer than $d$ rooms, where $d$ is the maximum depth.
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
**The Depth Theorem:** The minimum number of rooms required to schedule an interval set $I$ without collisions is strictly equal to the depth $d = \max_{t} |\{ i \in I : s_i \le t < f_i \}|$.

**Proof of the Lower Bound ($k \ge d$):**
Let $t^*$ be an instantaneous coordinate on the timeline where the depth reaches its maximum value $d$.
Let $C = \{ i_1, i_2, \dots, i_d \}$ be the set of $d$ intervals that contain $t^*$:
$$\forall i \in C, \quad s_i \le t^* < f_i$$
Because every interval in $C$ is active at the exact instant $t^*$, every pair of intervals in $C$ mutually overlaps at $t^*$.
In any collision-free schedule, two intervals that overlap cannot share the same room.
Since all $d$ intervals in $C$ are mutually overlapping, no two can share a room.
Therefore, all $d$ intervals in $C$ must be assigned to pairwise distinct rooms.
Hence, any valid schedule must allocate at least $|C| = d$ rooms.
</details>

---

### Checkpoint 3: Sweep-Line Event Tie-Breaking Hazard
**Question:** In the Sweep-Line algorithm for half-open intervals $[s_i, f_i)$, explain why an end event (`-1`) must strictly precede a start event (`+1`) at identical timestamps. What error occurs if this tie-breaking rule is violated?
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
For half-open intervals $[s_i, f_i)$, the interval includes $s_i$ but excludes $f_i$.
Consider two intervals $A = [1, 5)$ and $B = [5, 10)$.
Interval $A$ terminates at $5$, meaning that at time $t = 5$, interval $A$ is no longer active and has released its room. Interval $B$ begins at $5$, meaning it can immediately occupy the room vacated by $A$.
- **Correct Order (End `-1` before Start `+1`):** At time 5, $A$'s release event (`-1`) decrements the active room counter from $1 \to 0$. Next, $B$'s acquisition event (`+1`) increments the counter from $0 \to 1$. Peak concurrency recorded $= 1$.
- **Violated Order (Start `+1` before End `-1`):** At time 5, $B$'s acquisition event (`+1`) increments the counter from $1 \to 2$. Next, $A$'s release event (`-1`) decrements the counter from $2 \to 1$. Peak concurrency recorded $= 2$.
Violating the tie-breaking rule records a **false concurrency spike**, causing the algorithm to return 2 rooms when only 1 room is mathematically required.
</details>

---

### Checkpoint 4: Perfect Graph Theory Implications
**Question:** In graph theory terms, how does Interval Partitioning relate to the Chromatic Number $\chi(G)$ and Clique Number $\omega(G)$ of interval graphs? Why does this make interval graphs special compared to general graphs?
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
In an interval graph $G = (V, E)$, vertices represent intervals, and edges represent overlapping pairs.
- Assigning rooms such that no overlapping intervals share a room is isomorphic to **Vertex Coloring**, where the minimum rooms required is the **Chromatic Number** $\chi(G)$.
- A set of mutually overlapping intervals corresponds to a complete subgraph, where the maximum overlapping concurrency is the **Clique Number** $\omega(G) = d$.

On general graphs, computing $\chi(G)$ is NP-hard, and $\chi(G)$ can be arbitrarily larger than $\omega(G)$.
However, interval graphs are **perfect graphs**, satisfying:
$$\chi(H) = \omega(H) \quad \text{for every induced subgraph } H \subseteq G$$
Because interval graphs are perfect, $\chi(G) = \omega(G) = d$. The chromatic number can be computed in $\mathcal{O}(N \log N)$ time via greedy start-time sorting, completely bypassing the exponential complexity of general graph coloring.
</details>

---

### Checkpoint 5: Min-Heap vs Sweep-Line Engineering Trade-Offs
**Question:** Contrast the Min-Heap and Sweep-Line approaches to Meeting Rooms II in terms of instruction cache, memory footprint, and asymptotic performance when $K \ll N$.
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
1. **Instruction & Memory Footprint:**
   - *Sweep-Line:* Requires constructing and sorting $2N$ discrete event objects. Auxiliary memory is strictly $\mathcal{O}(N)$ (12–24 MB for $10^6$ intervals). Sorting $2N$ items incurs significant memory-write traffic and cache evictions.
   - *Min-Heap:* Sorts the $N$ intervals directly in-place. The priority queue stores only active rooms, requiring $\mathcal{O}(K)$ auxiliary space where $K$ is peak concurrency. If $K \ll N$ (e.g., $K = 16, N = 10^6$), the heap consumes $< 1\text{ KB}$ and resides entirely in the CPU L1 data cache.
2. **Asymptotic Performance:**
   - *Sweep-Line:* $\approx 2N \log_2(2N)$ comparisons.
   - *Min-Heap:* $\approx N \log_2 N + N \log_2 K$ comparisons.
   When $K \ll N$, $N \log_2 K \ll N \log_2 N$. The Min-Heap performs ~40% fewer total comparisons and avoids allocating event arrays, providing superior execution throughput and zero garbage collection pressure.
</details>

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 275 (Week 40)` |
| **Title** | Week 40 — Day 275: Interval Partitioning & Meeting Rooms: Resource Allocation, Sweep-Line & Priority Queues |
| **Phase / Week** | Phase 10 Greedy And Mst — Week 40 Greedy Choice Property Interval |
| **Direct Prerequisite** | [day-274-greedy-choice-property-optimal-substructure](day-274-greedy-choice-property-optimal-substructure.md) |
| **Primary Concrete Artifacts** | `struct`, `IntervalPartitioningEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `struct`, `IntervalPartitioningEngine`.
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
| **Baseline Comparison** | Benchmark custom `struct`, `IntervalPartitioningEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Sort compact value-type structs (`readonly struct Interval`) in place on `Span<T>` to avoid reference-type indirection and GC pressure during sorting.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
