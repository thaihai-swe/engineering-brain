# 📘 MASTER STUDY PLAN: WEEK 8–9 — STACK & QUEUE MASTERY
> **Goal:** Master LIFO (Last-In-First-Out) and FIFO (First-In-First-Out) algorithmic paradigms. Transition from naive linear scans to amortized $O(N)$ Monotonic Stacks, Monotonic Deques, Shunting-Yard Expression Parsing, and Circular Buffer Queue internals.
> **Target Track:** Big Tech Interview Prep (C# / .NET CLR & Systems Architecture)
> **Daily Commitment:** ~90–120 minutes per day (14 Days total: Day 50 to Day 63)

---

## 🧭 The 5W1H Master Pedagogical Framework

Every daily session and data structure in this study plan is mastered across all six dimensions of the **5W1H Framework**:
1. **WHO:**
   - *The Candidate:* Articulating thought processes under pressure through structured 20–30s spoken drills.
   - *The Interviewer:* Evaluating correctness, Big-O optimality, C# idioms, and boundary edge cases.
   - *The CLR Runtime / Hardware:* Memory allocation, GC Gen 0/1/2 behavior, and 64-byte CPU cache line prefetching.
2. **WHAT:**
   - Abstract Data Type (ADT) contract, formal mathematical definition, and core mental model.
   - Structural invariants that must remain true before and after every operation.
   - Misconception check: The 1–3 most common failure traps candidates fall into.
3. **WHEN:**
   - **When to Choose:** Problem pattern triggers and signal words in problem descriptions.
   - **When to Avoid / Failure Modes:** Anti-patterns, worst-case degradations, and when simpler structures suffice.
   - Input constraint boundaries ($N \le 20 \implies 2^N$ bitmask, $N \le 10^5 \implies O(N \log N)$, $N \le 10^9 \implies O(\log N)$).
4. **WHERE:**
   - **Physical Memory:** Managed Heap vs. Call Stack, 64-byte CPU cache lines, LOH threshold ($\ge 85,000$ B), 64-bit object headers.
   - **Production Systems Design:** Real-world system applications (Redis, OS schedulers, database B-tree indexes, LSM-tree storage engines, Git DAGs).
5. **WHY:**
   - Core motivation: What exact algorithmic or systems bottleneck does this structure eliminate?
   - Complexity derivation: Overcoming $\Omega(N)$ or $\Omega(\log N)$ physical limits.
   - Trade-offs: Why this structure beats nearby alternatives under specific constraints.
6. **HOW:**
   - Operations cost model (Best / Average / Worst case).
   - Dual from-scratch implementations (Array-backed vs. Linked-node).
   - State transition traces (`before -> operation -> after -> invariant still true`).
   - The 20–30 second verbal interview drill script.

---

## 📋 Standard 7-Section Daily Study Guide Structure

Every daily study guide file adheres strictly to these seven instructional sections:
1. `🧠 TEACH: Concept, Invariants & Memory Architecture` (5W1H Executive Architecture Blueprint)
2. `⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)` *(for data_structure topics)*
3. `🔬 ANALYZE: Mathematical & Systems Complexity` (Proofs, GC pressure, trade-off matrices)
4. `🎬 DEMONSTRATE: Canonical Problem Walkthroughs` (Brute force to optimal progression, visual traces)
5. `🏋️ PRACTICE: Guided Exercises & Problem Set` (2–3 targeted practice problems)
6. `🔗 CONNECT: The Pattern Decision Bridge` (Real-world systems design integration)
7. `🎯 Daily Checkpoint Questions` (Diagnostic questions to test conceptual depth)

---

## 🎙️ The 20–30 Second Interview Spoken Drill Protocol

Every daily module equips the learner with a concise verbal articulation script answering:
> *"What is this structure/algorithm, what invariant does it enforce, and why would you choose it over alternatives?"*

### 🎤 Multi-Topic Synthesis Interview Drills (Week 8–9 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill: Stack (`LIFO`) vs. Queue (`FIFO`) vs. Monotonic Deque
- **Interviewer Trigger:** *"How do you choose between Stack, Queue, and Deque for linear buffering?"*
- **Stack (`LIFO`):** One active endpoint (`Top`). Matches nested parenthesis parsing, expression evaluation, DFS call-stack simulation, and **Monotonic Stack** for nearest greater/smaller boundaries in amortized $O(N)$.
- **Queue (`FIFO`):** Two active endpoints (`Tail` in, `Head` out). Ring buffer with modular arithmetic `(tail + 1) % Cap`. Guarantees shortest path in unweighted graph level-by-level wavefronts (BFS).
- **Deque (Double-Ended Queue):** Bidirectional mutation at both `Front` and `Back`. Essential for **Monotonic Deque** (sliding window maximum in amortized $O(N)$) and 0-1 BFS shortest paths.

#### DFS Call Stack vs. BFS Queue Wavefront
- **DFS (Stack):** Plunges deep down a single path. Uses $O(H)$ memory where $H$ is branch depth. Skewed graphs risk $1\text{ MB}$ thread stack overflow; use explicit heap stack `Stack<(Node, Phase)>`.
- **BFS (Queue):** Expands radially in concentric distance wavefronts. Uses $O(W)$ memory where $W$ is maximum level width. Guarantees minimum hop count.

---

## 📐 5W1H Taxonomy: Stack, Queue & Deque
- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *The Stack (`LIFO`):* Elements enter and exit exclusively through `Top`. Interior mutation is prohibited.
  - *The Queue (`FIFO`):* Elements enter at `Tail` and exit at `Head` in strict chronological order.
  - *The Deque (Double-Ended):* Bidirectional sequence supporting $O(1)$ push/pop at both `Front` and `Back`.
  - *Misconception Check:* A stack does *not* require a linked list; dynamic arrays are faster in practice due to cache lines. A queue cannot be implemented as a naive array without circular modulo arithmetic, or it requires $O(N)$ dequeue shifts.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Eliminates illegal state mutations by restricting access to strict disciplinary boundaries, guaranteeing $O(1)$ push/pop/enqueue/dequeue.
  - *Algorithmic Purpose:* Stack matches recursive sub-problems and boundary containment; Queue guarantees shortest path discovery in unweighted graphs (BFS); Deque enables amortized $O(N)$ sliding window extrema.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:*
    - *Stack:* Parentheses parsing, nearest greater/smaller boundary searches, expression evaluation, DFS call-stack simulation.
    - *Queue:* BFS level-order traversal, asynchronous message buffering, rate limiting.
    - *Deque:* Sliding window maximum/minimum, 0-1 BFS shortest paths.
  - *When to Avoid / Failure Modes:* When arbitrary index random access is needed; when array queues forget circular modulo arithmetic and thrash memory.
  - *Signal Words:* "Next greater element", "valid parenthesis string", "level-by-level wavefront", "sliding window max/min".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* Array-backed containers (`ArrayStack<T>`, `CircularArrayQueue<T>`) utilize contiguous heap arrays. Linked variants incur 24B–32B per-node overhead.
  - *Production Systems:* Thread execution call stacks (RSP/RBP registers), TCP socket receive buffers, print spoolers, Kafka partition log offsets.
- **5. HOW (Operations, Implementation & Spoken Drill):**
  - *Operations Cost Model:* Push/Pop/Enqueue/Dequeue: $\Theta(1)$ amortized (array) or $\Theta(1)$ strict (linked).
  - *From-Scratch Implementation:* Circular buffer arithmetic: $\text{nextTail} = (\text{tail} + 1) \pmod C$; full vs. empty disambiguation via `Count == Capacity`.
  - *Interview Spoken Drill (20–30s):* *"A stack enforces LIFO access, which I choose for monotonic boundary problems and syntax parsing. A queue enforces FIFO order via a circular ring buffer, essential for BFS level-by-level wavefronts."*

---

## ⚖️ Architectural Comparison: Stack vs. Queue vs. Deque
| Dimension | Stack (`LIFO`) | Queue (`FIFO`) | Deque (Double-Ended Queue) |
| :--- | :--- | :--- | :--- |
| **Access Discipline** | **Last-In, First-Out:** Entry and exit through `Top` only | **First-In, First-Out:** Entry at `Tail`, exit at `Head` | **Bidirectional:** Entry and exit at both `Front` and `Back` |
| **Active Access Points** | 1 point (`Top`) | 2 points (`Head` and `Tail`) | 2 points (`Front` and `Back`) |
| **Optimal Array Implementation** | Dynamic array: push/pop at index `Count - 1` | Circular Ring Buffer: modular arithmetic `(tail + 1) % Cap` | Circular Ring Buffer: bidirectional modular arithmetic |
| **Optimal Linked Implementation**| Singly linked list: push/pop at `Head` | Singly linked list: enqueue at `Tail`, dequeue at `Head` | Doubly linked list with sentinel dummy nodes |
| **Primary Invariants** | Top element always reflects the most recently observed active state | Order of dequeue matches chronological order of enqueue | Elements can be inspected and pruned from both extremities |
| **Canonical Algorithmic Patterns**| 1. Monotonic Stack (Next Greater/Smaller element)<br>2. Parentheses & syntax parsing<br>3. Recursive call-stack emulation<br>4. Depth-First Search (DFS) | 1. Breadth-First Search (BFS) level wavefronts<br>2. Task buffering & rate limiting<br>3. Producer-Consumer streaming | 1. Monotonic Deque (Sliding Window Min/Max)<br>2. 0-1 BFS shortest paths<br>3. Maximum constrained subsequence DP |

---

## 🧠 Pattern Decision Matrix (Diagnostic Tree)

Before writing any code, match the problem statement against these diagnostic signals:

| Signal / Problem Clue | Likely Pattern | Why It Works | Failure Mode / Trap |
| :--- | :--- | :--- | :--- |
| **Nested matching / balanced delimiters** | **LIFO Stack Matching** | Innermost openings must be closed first; matches reverse chronological order | Empty stack check on pop $\implies$ `InvalidOperationException` |
| **Find next/previous greater/smaller element** | **Monotonic Stack (Decreasing/Increasing)** | Maintains sorted candidate chain; eliminates redundant comparisons in amortized $O(N)$ | Pushing values instead of **indices**; cannot compute distances |
| **Histogram area / Bounded span between limits** | **Monotonic Increasing Stack with Width Formula** | When an element is popped, it is the minimum height of a span bounded by the stack's new top and the current index | Forgetting to flush remaining elements with a virtual $0$-height sentinel |
| **Sum of subarray minimums / maximums** | **Monotonic Stack Range Contribution** | Element $x$ is the minimum for $(i - L) \times (R - i)$ subarrays | Double counting identical elements; must use $<$ on left and $\le$ on right |
| **Infix arithmetic with operator precedence** | **Dijkstra's Shunting-Yard Algorithm** | Evaluates higher precedence operators (`*`, `/`) before lower (`+`, `-`); handles parentheses | Unary minus negation (`-5`) vs binary subtraction (`3 - 5`) |
| **Sliding window maximum/minimum in $O(N)$** | **Monotonic Decreasing Deque of Indices** | Front of deque is always global window maximum; elements popped from back when beaten | Storing values instead of indices $\implies$ impossible to expire old elements |
| **Shortest subarray with sum $\ge K$ (with negative numbers)** | **Monotonic Increasing Deque of Prefix Sums** | If $P[i] \le P[d_0]$, older prefix sum can never produce a shorter valid window | Two pointers / sliding window fails due to non-monotonic prefix sums |
| **Fixed-capacity queue with zero allocation** | **Array-Backed Circular Buffer (Ring Queue)** | Modulo arithmetic `(tail + 1) % capacity` wraps around memory buffer | Miscalculating full condition: `(tail + 1) % cap == head` vs `count == cap` |
| **Shortest path in unweighted graph / Level grouping** | **Queue-Based Breadth-First Search (BFS)** | Dequeues nodes in non-decreasing order of edge distance from source | Modifying collection while iterating; forgetting `int size = queue.Count` snapshot |

---

## 📅 2-Week Detailed Day-by-Day Schedule

---

### 🟢 WEEK 8: Stack Call Semantics, Monotonic Stacks & Expression Parsing
*Theme: LIFO mechanics, call stack frames, amortized $O(N)$ monotonic proofs, boundary span formulas, and compiler AST parsing.*

#### Day 50: Stack Memory Architecture, Array-Backed Stacks, From-Scratch Implementations (Array vs. Linked List) & Parentheses Matching
- [x] **Theory:** Physical memory model: CPU thread call stacks, stack frames, stack pointer (`RSP` register), stack overflow mechanics. .NET `Stack<T>` dynamic array resizing amortized $O(1)$ push/pop. Parentheses matching state machine. Abstract Data Type (ADT) contract: LIFO semantics.
- [x] **Iterative DFS via Explicit Stack State Machine:**
  - Emulating CLR execution activation records using a heap-allocated `Stack<(Node node, int phase)>`.
  - Guarding against `StackOverflowException`: Default thread stack size is 1MB (~10,000 recursive frames). Converting deep recursive DFS to an explicit heap-allocated stack eliminates recursion depth limits completely.
- [x] **From-Scratch Implementations:**
  - **Dynamic Array-Backed Stack (`ArrayStack<T>`)**: Contiguous memory buffer, geometric capacity doubling (amortized $O(1)$), shrink-on-empty heuristic, memory boundary checks, GC reference clearing (`default(T)` assignment) to eliminate GC loitering, and fail-fast `_version` enumerator.
  - **Singly-Linked Node Stack (`LinkedStack<T>`)**: Heap-allocated `StackNode<T>`, strict worst-case $O(1)$ push/pop, zero resizing stalls, memory overhead analysis (24B object header/pointers per node on 64-bit CLR).
  - **Architectural Contrast:** Array vs Linked list trade-off matrix (CPU spatial cache locality vs per-push GC allocation pressure, latency jitter vs throughput).
- [x] **Operations:** Push, Pop, Peek, TryPop, TryPeek, Clear, IsEmpty, Count, Min-Stack auxiliary tracking.
- [x] **Core Problems:**
  - [LeetCode 20] Valid Parentheses (Easy) — *the foundational delimiter state machine ("push expected closer")*
  - [LeetCode 155] Min Stack (Medium) — *auxiliary stack tracking minimums in $O(1)$ with value deduplication*
  - [LeetCode 71] Simplify Path (Medium) — *canonical directory canonicalization with split/stack*
- [x] **Daily Checkpoint:** In LeetCode 155, why is an auxiliary stack of `(val, currentMin)` pairs superior to recalculating min on pop, and how can we optimize memory when duplicates exist? In `ArrayStack<T>.Pop()`, why is `_items[_size] = default(T)` required for reference types?

#### Day 51: Monotonic Stack Fundamentals — Next Greater & Smaller Elements
- [x] **Theory:** The Monotonic Stack Invariant: maintaining strictly increasing or strictly decreasing elements. Amortized $O(N)$ complexity proof (each element pushed at most once, popped at most once total $\implies \le 2N$ operations). Finding next greater element to the right and previous greater element to the left. Circular array unrolling via $2N$ virtual indexing.
- [x] **Operations:** Monotonic stack of indices; circular index wrapping (`i % N`).
- [x] **Core Problems:**
  - [LeetCode 496] Next Greater Element I (Easy) — *monotonic stack + hash map index lookup*
  - [LeetCode 503] Next Greater Element II (Medium) — *circular array monotonic stack via $2N$ pass*
  - [LeetCode 739] Daily Temperatures (Medium) — *temperature span index difference*
- [x] **Daily Checkpoint:** Why MUST a monotonic stack store element **indices** rather than element **values** when solving distance or span problems?

#### Day 52: Monotonic Stack Boundary Formulations & Area Problems
- [x] **Theory:** The Histogram Area Invariant: every bar $i$ can act as the bottleneck height of a rectangle extending left and right until encountering a bar shorter than itself. Using a monotonic increasing stack to identify both boundaries in a single pass. The width formula: $\mathbf{\text{width} = (stack.Count == 0) \ ? \ i : i - stack.Peek() - 1}$.
- [x] **Operations:** Pushing virtual sentinel 0-height bars; 2D matrix dynamic reduction to 1D histograms.
- [x] **Core Problems:**
  - [LeetCode 84] Largest Rectangle in Histogram (Hard) — *the canonical monotonic stack benchmark*
  - [LeetCode 85] Maximal Rectangle (Hard) — *reducing a 2D binary matrix to running 1D histograms*
- [x] **Daily Checkpoint:** In LeetCode 84, when bar $H[i]$ triggers a pop of bar $H[mid]$, explain why the right boundary is $i$ and the left boundary is the new top of the stack (`stack.Peek()`).

#### Day 53: Monotonic Stack Range Contribution & Subarray Aggregations
- [x] **Theory:** The Contribution Model: instead of checking all $O(N^2)$ subarrays, compute the number of subarrays in which element $A[i]$ is the absolute minimum (or maximum). Distance to Previous Less Element ($PLE$) and Next Less Element ($NLE$). Total subarrays: $(i - PLE) \times (NLE - i)$.
- [x] **Operations:** The Duplicate Avoidance Rule: using $<$ on the left and $\le$ on the right to prevent double-counting equal elements. Modulo $10^9 + 7$ arithmetic during summation.
- [x] **Core Problems:**
  - [LeetCode 907] Sum of Subarray Minimums (Medium) — *range contribution model with duplicate guard*
  - [LeetCode 2104] Sum of Subarray Ranges (Medium) — *sum of maximums minus sum of minimums*
  - [LeetCode 1856] Maximum Subarray Min-Product (Medium) — *monotonic stack + prefix sums*
- [x] **Daily Checkpoint:** In LeetCode 907, why does using $<$ on the left and $\le$ on the right guarantee that every subarray's minimum is counted exactly once, even when the array contains duplicate numbers?

#### Day 54: Arithmetic Expression Parsing & The Shunting-Yard Algorithm
- [x] **Theory:** Infix vs Prefix vs Postfix (Reverse Polish Notation) semantics. Operator precedence tables, associativity (left-to-right vs right-to-left), and unary operators. Edsger Dijkstra’s Shunting-Yard algorithm: parsing tokens with an operator stack and an operand stack.
- [x] **Operations:** Stack evaluation of Postfix strings; managing intermediate arithmetic sign and parentheses unwinding.
- [x] **Core Problems:**
  - [LeetCode 150] Evaluate Reverse Polish Notation (Medium) — *postfix stack evaluation*
  - [LeetCode 227] Basic Calculator II (Medium) — *operators `+`, `-`, `*`, `/` without parentheses*
  - [LeetCode 224] Basic Calculator (Hard) — *full recursive/iterative parsing with `(`, `)`, and unary `-`*
- [x] **Daily Checkpoint:** In LeetCode 224, how does the stack track the accumulated sign when entering nested parentheses like `1 - (2 - (3 + 4))`?

#### Day 55: Complex Stack Automata & String Decoding
- [x] **Theory:** Stack-based state machines for recursive structures without recursion stack overhead. Multi-stack synchronization (count stack + string stack). Greedy elimination with monotonic stack and character frequency maps.
- [x] **Operations:** Building string buffers, backtracking via stack state preservation.
- [x] **Core Problems:**
  - [LeetCode 394] Decode String (Medium) — *dual stack: count stack + string builder stack*
  - [LeetCode 316] Remove Duplicate Letters / LC 1081 (Medium) — *greedy monotonic stack + remaining count map*
  - [LeetCode 402] Remove K Digits (Medium) — *greedy monotonic increasing stack + leading zero strip*
- [x] **Daily Checkpoint:** In LeetCode 316, what are the three conditions that must be satisfied before popping a character from the monotonic stack?

#### Day 56: Week 8 Integration, Pattern Contrast & Timed Practice
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Simulation (60 mins):** Solve 2 problems without hints:
  - [LeetCode 735] Asteroid Collision (Medium) — *simulation with bidirectional collision stack*
  - [LeetCode 946] Validate Stack Sequences (Medium) — *push/pop sequence verification*
- [x] **Review & Contrast:** Create a comparative decision chart: When to use Monotonic Stack vs Two Pointers vs Sliding Window.

---

### 🟢 WEEK 9: Queue Internals, Monotonic Deques & BFS Foundations
*Theme: FIFO mechanics, circular ring buffer memory layout, dual from-scratch implementations, sliding window extrema in $O(N)$, and graph distance propagation.*

#### Day 57: Queue Internals, Circular Buffers, From-Scratch Implementations (Circular Array vs. Linked List) & FIFO Mechanics
- [x] **Theory:** Hardware memory model of queues: array-backed queues vs linked list queues. The **Circular Buffer (Ring Queue)** pattern: eliminating $O(N)$ element shifting via head and tail pointers with modular arithmetic (`(tail + 1) % capacity`). Queue resizing with wraparound copy. Implementing a queue using two stacks (amortized $O(1)$ analysis). Disambiguating queue full vs empty invariants (`count == capacity` vs sentinel gap).
- [x] **From-Scratch Implementations:**
  - **Dynamic Circular Array Queue (`CircularArrayQueue<T>`)**: Modulo arithmetic `(tail + 1) % capacity`, geometric resizing with wraparound copy, amortized $O(1)$ enqueue/dequeue.
  - **Singly-Linked Node Queue (`LinkedQueue<T>`)**: Node-based queue with explicit `_head` (dequeue) and `_tail` (enqueue) references, strict worst-case $O(1)$ operations, zero reallocation latency spikes.
  - **Two-Stack Queue (`TwoStackQueue<T>`)**: Implementing FIFO using two LIFO stacks (`_inStack` and `_outStack`), potential method proof for amortized $O(1)$ dequeue.
- [x] **Operations:** Modulo pointer incrementation, full vs empty detection invariants (`count == capacity` vs sentinel gap), Enqueue, Dequeue, Peek, IsEmpty, Count, Clear.
- [x] **Core Problems:**
  - [LeetCode 622] Design Circular Queue (Medium) — *implement fixed-size circular array queue*
  - [LeetCode 641] Design Circular Deque (Medium) — *double-ended circular buffer with head/tail insert*
  - [LeetCode 232] Implement Queue using Stacks (Easy) — *inStack and outStack amortized O(1) analysis*
- [x] **Daily Checkpoint:** In a Circular Queue with an underlying array of size $C$, why does tracking an explicit `count` variable eliminate ambiguity between an empty queue and a completely full queue?

#### Day 58: Deque Data Structure From Scratch, Monotonic Deque & The Sliding Window Maximum
- [x] **Theory:** Double-Ended Queue (Deque) ADT: $O(1)$ insertions and deletions at both ends. Why standard queues and heaps fail for sliding window extrema: heaps take $O(N \log K)$ time, and standard queues cannot look ahead. **The Monotonic Decreasing Deque of Indices**: maintaining candidate maximums in strictly decreasing order.
  - Front of deque (`First`): always holds the index of the **current window maximum**.
  - Eviction from front: when index falls out of window (`index < i - k + 1`).
  - Eviction from back: when incoming element $A[i] \ge A[\text{back}]$, the back element can **never** be the maximum for any future window $\implies$ pop back!
- [x] **Deque as Palindrome Checker:**
  - Enqueue characters, repeatedly inspect `PopFirst()` and `PopLast()`.
  - Contrast with Two Pointers: Deque approach operates naturally on streaming or tokenized inputs where random indexing is unavailable.
- [x] **From-Scratch Implementations:**
  - **Circular Array Deque (`CircularArrayDeque<T>`)**: Dynamic ring buffer with bidirectional wrapping: `(_head - 1 + cap) % cap` and `(_tail + 1) % cap`.
  - **Doubly-Linked Node Deque (`LinkedDeque<T>`)**: Bidirectional `DequeNode<T>` with sentinel head and tail dummy nodes for clean, branchless pointer updates.
- [x] **Operations:** Dual-ended pruning; amortized $O(N)$ complexity proof; PushFirst, PushLast, PopFirst, PopLast, PeekFirst, PeekLast.
- [x] **Core Problems:**
  - [LeetCode 239] Sliding Window Maximum (Hard) — *the gold standard monotonic deque benchmark*
  - [LeetCode 1438] Longest Continuous Subarray With Absolute Diff $\le$ Limit (Medium) — *dual min/max monotonic deques*
  - [LeetCode 1696] Jump Game VI (Medium) — *dynamic programming state optimization via monotonic deque*
- [x] **Daily Checkpoint:** In LeetCode 239, why does an incoming element $A[i]$ that is greater than or equal to $A[\text{back}]$ justify popping the back element immediately and permanently?

#### Day 59: Constrained Subsequence Optimization & Shortest Subarrays
- [x] **Theory:** Combining Monotonic Deques with Prefix Sums. Why the standard Two-Pointer sliding window fails when arrays contain negative numbers (prefix sums are non-monotonic). Using a **Monotonically Increasing Deque of Prefix Sum Indices** to find shortest subarrays with sum $\ge K$ in $O(N)$ time.
- [x] **Operations:** Two-step deque pruning: pop front when condition is satisfied to record min length; pop back when incoming prefix sum is smaller to maintain monotonic increase.
- [x] **Core Problems:**
  - [LeetCode 862] Shortest Subarray with Sum at Least K (Hard) — *prefix sums + monotonic deque*
  - [LeetCode 1425] Constrained Subsequence Sum (Hard) — *sliding window DP with monotonic deque*
- [x] **Daily Checkpoint:** In LeetCode 862, when $P[i] - P[\text{deque.First}] \ge K$, why can we permanently pop the front index from the deque and never consider it again for future starting points?

#### Day 60: Queue-Based BFS Foundation & Level-Order Mechanics
- [x] **Theory:** Breadth-First Search (BFS) correctness proof: nodes are dequeued in strictly non-decreasing order of edge distance from source. Layer-by-layer level-order snapshot invariant: capturing `int levelSize = queue.Count` before iterating through the current tier. Multi-source BFS initialization for simultaneous wavefront propagation.
- [x] **Operations:** Enqueue initial frontier, iterate `levelSize` times, mark visited on **enqueue** (not dequeue!) to prevent duplicate queue entries.
- [x] **Core Problems:**
  - [LeetCode 102] Binary Tree Level Order Traversal (Medium) — *levelSize snapshot pattern*
  - [LeetCode 994] Rotting Oranges (Medium) — *multi-source BFS grid simulation*
  - [LeetCode 286] Walls and Gates / LC 1162 (Medium) — *multi-source distance matrix propagation*
- [x] **Daily Checkpoint:** In a grid BFS, why must a cell be marked as visited **immediately upon being enqueued**, rather than when it is dequeued? What catastrophic time/space explosion happens if you mark on dequeue?

#### Day 61: Priority Queue vs. Monotonic Queue vs. Monotonic Stack
- [x] **Theory:** The grand architectural contrast of ordered collections:
  - **Monotonic Stack:** Best for finding nearest smaller/greater neighbors in 1D arrays ($O(N)$ time, $O(N)$ space).
  - **Monotonic Deque:** Best for sliding window extrema over contiguous contiguous ranges ($O(N)$ time, $O(K)$ space).
  - **Priority Queue (Heap):** Required when items arrive dynamically or window is non-contiguous / order is arbitrary ($O(N \log K)$ time).
- [x] **Priority Queue from Two Heaps (Running Median):**
  - Canonical dual-heap architecture: `maxHeap` stores the lower half of values, `minHeap` stores the upper half.
  - Balance Invariant: $0 \le \text{maxHeap.Count} - \text{minHeap.Count} \le 1$.
  - Median computation in $O(1)$: if sizes unequal, top of `maxHeap`; if equal, average of both tops.
  - Streaming insertion in $O(\log N)$ time.
- [x] **Operations:** Multi-dimensional event processing and sweep-line integration.
- [x] **Core Problems:**
  - [LeetCode 295] Find Median from Data Stream (Hard) — *the canonical dual-heap balance pattern*
  - [LeetCode 218] The Skyline Problem (Hard) — *sweep-line + multiset / priority queue*
  - [LeetCode 407] Trapping Rain Water II (Hard) — *2D boundary Min-Heap + BFS inward elevation shrinkage*
- [x] **Daily Checkpoint:** Contrast LeetCode 42 (1D Trapping Rain Water - Monotonic Stack / Two Pointers) with LeetCode 407 (2D Trapping Rain Water - Priority Queue BFS). Why does the 1D two-pointer approach fail in 2D? How does the dual-heap balance invariant guarantee exact median retrieval in $O(1)$?

### ⚖️ Architectural Comparison: Priority Queue vs. Monotonic Queue vs. Monotonic Stack
| Architectural Feature | Priority Queue (Binary Heap) | Monotonic Queue (Deque) | Monotonic Stack |
| :--- | :--- | :--- | :--- |
| **Underlying Container**| Complete binary tree in contiguous array | Double-ended queue (`CircularArrayDeque` or `LinkedList`) | Dynamic array (`ArrayStack`) or linked nodes |
| **Order Maintenance** | Heap invariant restored via `SiftUp` / `SiftDown` | Maintained by evicting smaller/larger elements from the **Back** | Maintained by popping violating elements from the **Top** |
| **Eviction Mechanics** | Explicit extraction of minimum/maximum element | 1. **Back eviction:** Maintained on every push<br>2. **Front eviction:** When element expires outside window | **Top eviction:** Popped whenever the incoming element violates monotonicity |
| **Time per Operation** | $\Theta(\log K)$ per push/pop | **Amortized $\Theta(1)$** (each element enters and leaves deque at most once) | **Amortized $\Theta(1)$** (each element pushed and popped at most once) |
| **Active Window Scope** | Global extrema over all unextracted items | **Local extrema over contiguous sliding window $[i-K+1, i]$** | **Nearest boundary element** (Next Greater / Previous Smaller) |
| **Canonical Interview Triggers**| 1. K-way merge of sorted streams<br>2. Find Kth largest element<br>3. Dijkstra / Prim greedy shortest paths | 1. Sliding Window Maximum / Minimum<br>2. Shortest subarray with sum at least $K$<br>3. Constrained subsequence sum DP | 1. Daily Temperatures / Next Greater Element<br>2. Largest Rectangle in Histogram<br>3. Trapping Rain Water (horizontal scan) |

#### Day 62: Week 9 Integration, Custom Design & Timed Practice
- [x] **Timed Simulation (60 mins):** Solve 2 problems without hints:
  - [LeetCode 341] Flatten Nested List Iterator (Medium) — *stack-based lazy evaluation*
  - [LeetCode 621] Task Scheduler (Medium) — *greedy frequency counting + cooling queue*
- [x] **Review & Contrast:** Create a comparative cheat sheet: Stack vs Queue vs Deque vs Priority Queue in C#.

#### Day 63: Phase 2 Milestone Assessment & Mock Interview Simulation
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Full Mock Interview Simulation (90 mins total):**
  - **Problem 1 (Monotonic Stack Boundary, 45 min):** [LeetCode 84] Largest Rectangle in Histogram (Hard)
  - **Problem 2 (Monotonic Deque Extremum, 45 min):** [LeetCode 239] Sliding Window Maximum (Hard)
- [x] **Comprehensive Retrospective:**
  - Audit your personal Error Log from Days 50–63.
  - Verify complete mastery of all LIFO/FIFO invariants.
  - Celebrate mastering Stacks, Queues, and Deques!

---

## 🛠️ Canonical C# Production Templates

### 1. From-Scratch Dynamic Array-Backed Stack (`ArrayStack<T>`)
```csharp
public class ArrayStack<T> : IReadOnlyCollection<T> {
    private T[] _items;
    private int _size;
    private int _version;
    private const int DefaultCapacity = 4;

    public ArrayStack(int initialCapacity = DefaultCapacity) {
        if (initialCapacity < 0) throw new ArgumentOutOfRangeException(nameof(initialCapacity));
        _items = initialCapacity == 0 ? Array.Empty<T>() : new T[initialCapacity];
        _size = 0;
    }

    public int Count => _size;
    public bool IsEmpty => _size == 0;
    public int Capacity => _items.Length;

    public void Push(T item) {
        if (_size == _items.Length) {
            EnsureCapacity(_size + 1);
        }
        _items[_size++] = item;
        _version++;
    }

    public T Pop() {
        if (_size == 0) throw new InvalidOperationException("Stack is empty.");
        _version++;
        T item = _items[--_size];
        _items[_size] = default(T)!; // CRITICAL: Release reference for GC!

        // Shrink heuristic: halve capacity if count drops to <= 1/4 of capacity
        if (_size > 0 && _size <= _items.Length / 4 && _items.Length > DefaultCapacity) {
            Array.Resize(ref _items, Math.Max(DefaultCapacity, _items.Length / 2));
        }
        return item;
    }

    public T Peek() {
        if (_size == 0) throw new InvalidOperationException("Stack is empty.");
        return _items[_size - 1];
    }

    public bool TryPop(out T result) {
        if (_size == 0) {
            result = default!;
            return false;
        }
        result = Pop();
        return true;
    }

    public bool TryPeek(out T result) {
        if (_size == 0) {
            result = default!;
            return false;
        }
        result = _items[_size - 1];
        return true;
    }

    public void Clear() {
        if (RuntimeHelpers.IsReferenceOrContainsReferences<T>()) {
            Array.Clear(_items, 0, _size);
        }
        _size = 0;
        _version++;
    }

    private void EnsureCapacity(int min) {
        int newCap = _items.Length == 0 ? DefaultCapacity : _items.Length * 2;
        if ((uint)newCap > 0X7FFFFFC7) newCap = 0X7FFFFFC7; // CLR max array length
        if (newCap < min) newCap = min;
        Array.Resize(ref _items, newCap);
    }

    public IEnumerator<T> GetEnumerator() {
        int currentVersion = _version;
        for (int i = _size - 1; i >= 0; i--) {
            if (currentVersion != _version) throw new InvalidOperationException("Collection was modified during enumeration.");
            yield return _items[i];
        }
    }

    IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
}
```

### 2. From-Scratch Singly-Linked Node Stack (`LinkedStack<T>`)
```csharp
public class LinkedStack<T> : IReadOnlyCollection<T> {
    private sealed class Node {
        public T Value;
        public Node? Next;
        public Node(T value, Node? next) { Value = value; Next = next; }
    }

    private Node? _head;
    private int _count;
    private int _version;

    public int Count => _count;
    public bool IsEmpty => _count == 0;

    public void Push(T item) {
        _head = new Node(item, _head);
        _count++;
        _version++;
    }

    public T Pop() {
        if (_head == null) throw new InvalidOperationException("Stack is empty.");
        _version++;
        T val = _head.Value;
        _head = _head.Next; // Head advanced; previous node unreachable, reclaimed by GC
        _count--;
        return val;
    }

    public T Peek() {
        if (_head == null) throw new InvalidOperationException("Stack is empty.");
        return _head.Value;
    }

    public bool TryPop(out T result) {
        if (_head == null) {
            result = default!;
            return false;
        }
        result = Pop();
        return true;
    }

    public bool TryPeek(out T result) {
        if (_head == null) {
            result = default!;
            return false;
        }
        result = _head.Value;
        return true;
    }

    public void Clear() {
        _head = null; // Unroots entire linked chain for GC collection
        _count = 0;
        _version++;
    }

    public IEnumerator<T> GetEnumerator() {
        int currentVersion = _version;
        Node? curr = _head;
        while (curr != null) {
            if (currentVersion != _version) throw new InvalidOperationException("Collection was modified during enumeration.");
            yield return curr.Value;
            curr = curr.Next;
        }
    }

    IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
}
```

### 3. From-Scratch Circular Array Queue (`CircularArrayQueue<T>`)
```csharp
public class CircularArrayQueue<T> : IReadOnlyCollection<T> {
    private T[] _items;
    private int _head;
    private int _tail;
    private int _count;
    private int _version;
    private const int DefaultCapacity = 4;

    public CircularArrayQueue(int initialCapacity = DefaultCapacity) {
        if (initialCapacity < 0) throw new ArgumentOutOfRangeException(nameof(initialCapacity));
        _items = initialCapacity == 0 ? Array.Empty<T>() : new T[initialCapacity];
        _head = 0;
        _tail = 0;
        _count = 0;
    }

    public int Count => _count;
    public bool IsEmpty => _count == 0;
    public int Capacity => _items.Length;

    public void Enqueue(T item) {
        if (_count == _items.Length) {
            EnsureCapacity(_count + 1);
        }
        _items[_tail] = item;
        _tail = (_tail + 1) % _items.Length;
        _count++;
        _version++;
    }

    public T Dequeue() {
        if (_count == 0) throw new InvalidOperationException("Queue is empty.");
        _version++;
        T item = _items[_head];
        _items[_head] = default(T)!; // Release GC reference
        _head = (_head + 1) % _items.Length;
        _count--;
        return item;
    }

    public T Peek() {
        if (_count == 0) throw new InvalidOperationException("Queue is empty.");
        return _items[_head];
    }

    private void EnsureCapacity(int min) {
        int newCap = _items.Length == 0 ? DefaultCapacity : _items.Length * 2;
        if (newCap < min) newCap = min;

        T[] newArray = new T[newCap];
        if (_count > 0) {
            if (_head < _tail) {
                Array.Copy(_items, _head, newArray, 0, _count);
            } else {
                // Wraparound copy in two segments
                Array.Copy(_items, _head, newArray, 0, _items.Length - _head);
                Array.Copy(_items, 0, newArray, _items.Length - _head, _tail);
            }
        }
        _items = newArray;
        _head = 0;
        _tail = _count == newCap ? 0 : _count;
    }

    public IEnumerator<T> GetEnumerator() {
        int currentVersion = _version;
        for (int i = 0; i < _count; i++) {
            if (currentVersion != _version) throw new InvalidOperationException("Collection modified.");
            yield return _items[(_head + i) % _items.Length];
        }
    }

    IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
}
```

### 4. From-Scratch Singly-Linked Queue (`LinkedQueue<T>`)
```csharp
public class LinkedQueue<T> : IReadOnlyCollection<T> {
    private sealed class Node {
        public T Value;
        public Node? Next;
        public Node(T value) { Value = value; }
    }

    private Node? _head; // Dequeue from head
    private Node? _tail; // Enqueue to tail
    private int _count;

    public int Count => _count;
    public bool IsEmpty => _count == 0;

    public void Enqueue(T item) {
        var newNode = new Node(item);
        if (_tail == null) {
            _head = _tail = newNode;
        } else {
            _tail.Next = newNode;
            _tail = newNode;
        }
        _count++;
    }

    public T Dequeue() {
        if (_head == null) throw new InvalidOperationException("Queue is empty.");
        T val = _head.Value;
        _head = _head.Next;
        if (_head == null) _tail = null;
        _count--;
        return val;
    }

    public T Peek() {
        if (_head == null) throw new InvalidOperationException("Queue is empty.");
        return _head.Value;
    }

    public IEnumerator<T> GetEnumerator() {
        Node? curr = _head;
        while (curr != null) {
            yield return curr.Value;
            curr = curr.Next;
        }
    }

    IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
}
```

### 5. Canonical Monotonic Decreasing Stack (Next Greater Element)
```csharp
public int[] NextGreaterElement(int[] nums) {
    int n = nums.Length;
    int[] result = new int[n];
    Array.Fill(result, -1);

    // Stack stores INDICES, not values!
    var stack = new Stack<int>();

    for (int i = 0; i < n; i++) {
        // While current element is greater than element at stack top:
        // Current element is the "Next Greater Element" for the stack top!
        while (stack.Count > 0 && nums[i] > nums[stack.Peek()]) {
            int poppedIndex = stack.Pop();
            result[poppedIndex] = nums[i];
        }
        stack.Push(i);
    }

    return result;
}
```

### 6. Canonical Monotonic Decreasing Deque (Sliding Window Maximum)
```csharp
public int[] MaxSlidingWindow(int[] nums, int k) {
    if (nums == null || nums.Length == 0 || k <= 0) return Array.Empty<int>();

    int n = nums.Length;
    int[] result = new int[n - k + 1];
    var deque = new LinkedList<int>(); // Stores INDICES

    for (int i = 0; i < n; i++) {
        // 1. Evict elements outside current sliding window [i - k + 1 .. i]
        while (deque.Count > 0 && deque.First.Value < i - k + 1) {
            deque.RemoveFirst();
        }

        // 2. Maintain decreasing order: evict elements from back that are <= nums[i]
        while (deque.Count > 0 && nums[deque.Last.Value] <= nums[i]) {
            deque.RemoveLast();
        }

        // 3. Add current index to back
        deque.AddLast(i);

        // 4. Record window maximum once first window is formed
        if (i >= k - 1) {
            result[i - k + 1] = nums[deque.First.Value];
        }
    }

    return result;
}
```

---

## ⚙️ Core Operations & Internal Logic Deep-Dive: Stack & Queue State Transitions

To master linear and monotonic state machines beyond basic push/pop calls, internal operations are codified under the **5-Dimension Operational Standard**:

### 1. Circular Array Queue Modulo Arithmetic & Wraparound Resizing

```
   CIRCULAR QUEUE BUFFER (Capacity = 8, Count = 6, Head = 5, Tail = 3)
   
   Physical Slots:    0     1     2     3     4     5     6     7
   _buffer:         [20]  [30]  [40]  [   ] [   ] [70]  [80]  [10]
                                        ▲           ▲
                                       _tail       _head
   Logical FIFO Order: 70 -> 80 -> 10 -> 20 -> 30 -> 40
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Provides FIFO (First-In, First-Out) operations with $O(1)$ Enqueue and Dequeue, eliminating contiguous memory shifting by using a circular logical index space. Resizes geometrically by unwrapping wrapped segments into a contiguous flat buffer.
  - *Complexity:* Time: $\Theta(1)$ amortized Enqueue, strictly $\Theta(1)$ Dequeue; Auxiliary Space: strictly $\Theta(1)$ steady-state; $\Theta(N)$ during capacity doubling.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Enqueue Logic (`Enqueue(T item)`):*
     - If `_count == _buffer.Length`: trigger `SetCapacity(_buffer.Length * 2)`.
     - Write: `_buffer[_tail] = item;`
     - Advance tail pointer using power-of-2 bitmask: `_tail = (_tail + 1) & (_buffer.Length - 1);` (or modulo `(_tail + 1) % _buffer.Length`).
     - Increment: `_count++; _version++;`.
  2. *Dequeue Logic (`Dequeue()`):*
     - If `_count == 0`: throw `InvalidOperationException("Queue empty")`.
     - Retrieve: `T removed = _buffer[_head];`
     - **GC Memory Neutralization (Loitering Prevention):** Assign `_buffer[_head] = default(T)!;` (severs object references for reference types).
     - Advance head: `_head = (_head + 1) & (_buffer.Length - 1);`
     - Decrement: `_count--; _version++; return removed;`.
  3. *Unwrapping Resize Logic (`SetCapacity(int newCap)`):*
     - Allocate `T[] newBuffer = new T[newCap];`
     - If `_head < _tail`: contiguous block copy `Array.Copy(_buffer, _head, newBuffer, 0, _count);`
     - If `_head >= _tail` (wrapped state):
       - Copy suffix chunk: `Array.Copy(_buffer, _head, newBuffer, 0, _buffer.Length - _head);`
       - Copy prefix chunk: `Array.Copy(_buffer, 0, newBuffer, _buffer.Length - _head, _tail);`
     - Reset pointers: `_head = 0; _tail = _count; _buffer = newBuffer;`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  RESIZE & UNWRAP STATE TRANSITION:
  Old Buffer (Cap=4, Count=4, Head=2, Tail=2):
  Index:       0       1       2       3
  Array:    [ "C" ] [ "D" ] [ "A" ] [ "B" ]
                              ▲
                          _head, _tail
  
  Step 1: Allocate newBuffer of Cap=8
  Step 2: Copy segment 1 (_head to End: indices 2..3) -> newBuffer[0..1] = ["A", "B"]
  Step 3: Copy segment 2 (0 to _tail: indices 0..1)   -> newBuffer[2..3] = ["C", "D"]
  
  New Buffer (Cap=8, Count=4, Head=0, Tail=4):
  Index:       0       1       2       3       4     5     6     7
  Array:    [ "A" ] [ "B" ] [ "C" ] [ "D" ] [   ] [   ] [   ] [   ]
               ▲                               ▲
             _head                           _tail
  ```
- **Dimension 4 (Invariant Preservation Proof - Ring Topology Invariant):**
  - *Modulo Distance Law:* At all times, the logical queue count satisfies:
    $$\text{Count} = (\text{Tail} - \text{Head} + \text{Capacity}) \pmod{\text{Capacity}}$$
  - *FIFO Sequence Preservation:*
    - In the unwrapping copy, the items are copied in two sequential stages: $[\text{head} \dots \text{Cap}-1]$ followed immediately by $[0 \dots \text{tail}-1]$.
    - Since items in $[\text{head} \dots \text{Cap}-1]$ were enqueued *before* items in $[0 \dots \text{tail}-1]$, their relative sequential order in the new buffer at indices $[0 \dots \text{Count}-1]$ is strictly monotonic with respect to arrival time.
    - FIFO ordering is invariant across all resizing operations.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Scenario | Runtime State | Invariant Guarantee |
  | :--- | :--- | :--- |
  | **Full Queue (`_count == Cap`)** | `_head == _tail && _count > 0` | Resizing unwraps into linear array; avoids overwrite |
  | **Empty Queue (`_count == 0`)** | `_head == _tail && _count == 0` | Dequeue throws `InvalidOperationException` safely |
  | **Tail Wraparound to 0** | `(_tail + 1) == Cap` wraps to index 0 | Zero out-of-bounds; utilizes vacated front slots |
  | **Head Chasing Tail** | Dequeue moves `_head` rightward until it meets `_tail` | Buffer emptied without reallocations |

---

### 2. Monotonic Stack Invariant Enforcement (Pop-While-Violating Mechanics)

```
   MONOTONIC DECREASING STACK: Next Greater Element (NGE)
   Input: [ 2,  1,  5 ]
   
   Push 2: Stack = [ 2 ]
   Push 1: 1 < 2 -> Valid decreasing. Stack = [ 2, 1 ]
   Push 5: 5 > 1 -> VIOLATION!
           Pop 1 (NGE of 1 is 5)
           5 > 2 -> VIOLATION!
           Pop 2 (NGE of 2 is 5)
           Push 5: Stack = [ 5 ]
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Finds the Next Greater Element (or Next Smaller Element) for all elements in an array of size $N$.
  - *Complexity:* Time: strictly $\Theta(N)$ (each element pushed once, popped at most once); Auxiliary Space: $\Theta(N)$ worst-case (strictly sorted input).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Initialize:* Array `result` of size $N$ filled with default sentinel `-1`; stack `st` of integer indices.
  2. *Linear Scan:* For index $i = 0$ to $N - 1$:
     - **Monotonicity Maintenance (Pop While Violating):**
       - While `st.Count > 0 && nums[st.Peek()] < nums[i]`:
         - `int prevIdx = st.Pop();`
         - `result[prevIdx] = nums[i];` (current element is the Next Greater Element for `prevIdx`).
     - **Push Current Index:** `st.Push(i);`
  3. *Postcondition:* Indices remaining on the stack have no greater element to their right (retain default `-1`).
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Monotonic Stack State Trace on nums = [4, 2, 1, 3, 5]:
  
  i=0 (4): Stack = [4]
  i=1 (2): 2 < 4. Stack = [4, 2]
  i=2 (1): 1 < 2. Stack = [4, 2, 1]  (Staircase descending!)
  
  i=3 (3): 3 > 1 -> Pop 1: NGE(1) = 3
           3 > 2 -> Pop 2: NGE(2) = 3
           3 < 4 -> Stop popping!
           Push 3. Stack = [4, 3]
  
  i=4 (5): 5 > 3 -> Pop 3: NGE(3) = 5
           5 > 4 -> Pop 4: NGE(4) = 5
           Stack empty. Push 5. Stack = [5]
  ```
- **Dimension 4 (Invariant Preservation Proof - Amortized Token Budget):**
  - *Stack Monotonicity Invariant:* At the end of iteration $i$, the elements indexed by the stack satisfy $nums[st[0]] \ge nums[st[1]] \ge \dots \ge nums[st[k]]$.
  - *Amortized Analysis (Accounting Method):*
    - Assign each element 2 computation tokens upon entry:
      - 1 token pays for the `st.Push(i)` operation.
      - 1 token is banked to pay for its eventual `st.Pop()` operation.
    - An element is only ever popped when an incoming larger element triggers the `while` loop. Once popped, it is discarded and never pushed again.
    - Total pops $\le$ Total pushes $= N$.
    - Total operations $= (\text{Pushes}) + (\text{Pops}) \le N + N = 2N = O(N)$.
    - The amortized cost per element is strictly $O(1)$.
- **Dimension 5 (Edge Case Matrix):**
  | Input Sequence | Behavior | Space / Time Performance |
  | :--- | :--- | :--- |
  | **Strictly Decreasing (`[5, 4, 3, 2, 1]`)** | Zero pops occur during scan; all pushed | Worst-case space $O(N)$; time $O(N)$ |
  | **Strictly Increasing (`[1, 2, 3, 4, 5]`)** | Each element immediately evicts previous | Minimum stack depth 1; time $O(N)$ |
  | **Duplicate Elements (`[2, 2, 2]`)** | Strict inequality (`<` vs `<=`) determines strict vs non-strict NGE | Controlled by operator without infinite loop |
  | **Single Element (`[9]`)** | Pushed and never popped | Returns `[-1]` cleanly |

---

### 3. Monotonic Deque Double-Ended Window Pruning & Extremum Maintenance

```
   SLIDING WINDOW MAXIMUM (Window Size K = 3)
   nums = [ 1,  3, -1, -3,  5,  3,  6,  7 ]
   
   Window [1, 3, -1]:
   i=0 (1): Deque = [0 (val=1)]
   i=1 (3): 3 > 1 -> Prune back! Deque = [1 (val=3)]
   i=2 (-1): -1 < 3 -> Push back. Deque = [1 (val=3), 2 (val=-1)]
             Window max = nums[Deque.Front] = nums[1] = 3
   
   Advance to i=3 (-3):
   Front valid? 1 >= 3 - 3 + 1 (True).
   Prune back? -3 < -1 (No).
   Deque = [1, 2, 3]. Window max = nums[1] = 3.
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Computes the maximum (or minimum) for every sliding window of size $K$ across an array of length $N$.
  - *Complexity:* Time: strictly $\Theta(N)$ (each index pushed and popped at most once); Auxiliary Space: $\Theta(K)$ (maximum deque size bounded by window width $K$).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Initialize:* Double-ended queue `deque` storing integer indices; output array `res` of size $N - K + 1$.
  2. *Sliding Loop:* For index $i = 0$ to $N - 1$:
     - **Front Expiration Pruning:** Remove indices that fell out of window:
       `if (deque.First.Value <= i - k) deque.RemoveFirst();`
     - **Back Dominance Pruning:** Evict elements smaller than or equal to incoming element:
       `while (deque.Count > 0 && nums[deque.Last.Value] <= nums[i]) deque.RemoveLast();`
     - **Enqueue Current Index:** `deque.AddLast(i);`
     - **Record Extremum:** If $i \ge K - 1$, write `res[i - k + 1] = nums[deque.First.Value];`.
  3. *Return:* Array `res`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Double-Ended Deque Mutations:
             ┌─── FRONT (Oldest / Maximum) ───┐
             │                                │
  [ Expired? Pop Front ]            [ Max Candidate: Peek ]
             │                                │
             └─── BACK (Youngest / Minimum) ──┘
             │                                │
  [ Sub-optimal? Pop Back ]         [ New Element: Push Back ]
  ```
- **Dimension 4 (Invariant Preservation Proof - Dominance Law):**
  - *Dominance Property:* For two indices $j_1 < j_2$ within the current window:
    $$\text{If } nums[j_1] \le nums[j_2], \text{ then } nums[j_1] \text{ CAN NEVER be the maximum in any present or future window.}$$
  - *Proof:*
    - Since $j_1 < j_2$, $j_1$ will expire from the sliding window strictly *earlier* than $j_2$.
    - Because $nums[j_1] \le nums[j_2]$, $nums[j_2]$ is both larger and will persist longer in the window.
    - Thus, $nums[j_1]$ is obsolete and can be purged immediately from the back without loss of optimality.
  - *Monotonicity Guarantee:* The elements in the deque from front to back are strictly decreasing:
    $$nums[D[0]] > nums[D[1]] > \dots > nums[D[m]]$$
    Therefore, the front element $D[0]$ is always unconditionally the maximum element in the active window.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Condition | Operational Behavior | Result |
  | :--- | :--- | :--- |
  | **$K = 1$ (Window of size 1)** | Front and back prunes immediately; deque holds 1 item | Returns identical array $A$ |
  | **$K = N$ (Window equals array)** | Single result produced at $i = N - 1$ | Returns global maximum of entire array |
  | **All Elements Equal** | Non-strict inequality `<=` prunes previous equals | Deque maintains length 1; avoids duplicate buildup |
  | **Strictly Decreasing Input** | No back pruning occurs; front expires sequentially | Deque holds at most $K$ indices |

---

## 🎯 Verification Checklist Before Entering Day 50

Before beginning Day 50, ensure you can answer these three fundamental questions:
1. What is the amortized cost per operation when an element is pushed onto a monotonic stack and later popped?
2. Why does a monotonic deque of indices achieve $O(N)$ total runtime for sliding window maximum, while a PriorityQueue achieves $O(N \log K)$?
3. In a circular array queue, why does `_buffer[(_tail - 1 + capacity) % capacity]` safely retrieve the rear element without negative modulo issues?
