# 📘 MASTER STUDY PLAN: WEEK 6–7 — LINKED LIST MASTERY
> **Goal:** Transition from contiguous array indexing into dynamic node-pointer graphs on the managed heap. Master pointer chasing, memory cache locality, sentinel dummy nodes, Floyd's mathematical cycle proofs, in-place structural transformations, list merge sort, and composite system architectures (LRU / LFU Caches, Deep Copy via Node Interleaving).
> **Target Track:** Big Tech Interview Prep (C# / .NET CLR & GC Internals)
> **Daily Commitment:** ~90–120 minutes per day (14 Days total: Day 36 to Day 49)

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

### 🎤 Multi-Topic Synthesis Interview Drills (Week 6–7 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill 4: Array vs. Singly Linked List vs. Doubly Linked List vs. Composite
- **Interviewer Trigger:** *"When would you replace an Array with a Linked List, and why are Doubly Linked Lists used in systems like Redis/LRU?"*
- **Singly Linked List:** $O(1)$ prepend and $O(1)$ delete-after-pointer. Used for simple stacks or free-list allocators. Downside: cannot delete current node in $O(1)$ without predecessor pointer.
- **Doubly Linked List:** Strict worst-case $\Theta(1)$ splice and detach anywhere in the list *once node pointer is held* via `node.Prev.Next = node.Next; node.Next.Prev = node.Prev;`. Permanent sentinels (`_headSentinel`, `_tailSentinel`) permanently eliminate null-branching edge cases.
- **Composite Architecture (LRU / LFU Cache):** Combine a Hash Table (`Dictionary<K, Node>`) with a Doubly Linked List. Hash table gives $O(1)$ lookup; doubly linked list gives $O(1)$ node detachment and head promotion.

---

## 📐 5W1H Taxonomy: The Linked List Family (Singly, Doubly, Circular)
- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definition:* A **Linked List** is a linear collection of nodes containing values and explicit heap references directed toward neighbors (`Next`, `Prev`).
  - *Core Invariants:* Non-contiguity invariant (scattered heap addresses); Sequential reachability (node $k$ reached only via $k-1$ dereferences); Sentinel dummy invariant (`_sentinel.Next = head` permanently eliminates null-head branching).
  - *Misconception Check:* Inserting into a linked list is *not* universally $O(1)$; it is only $O(1)$ *if you already hold a direct pointer to the target node*. Finding the position requires an $O(N)$ linear walk.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Eliminates the $O(N)$ memory-shifting penalty of arrays during head/tail insertions and avoids bulk buffer reallocation copies.
  - *Mathematical Advantage:* Strict, predictable worst-case $\Theta(1)$ insertion and removal at extremities without latency spikes.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Frequent insertions/removals at boundaries, unknown collection size where memory growth must be gradual, composite architectures requiring $O(1)$ node detachment (e.g. LRU / LFU cache).
  - *When to Avoid / Failure Modes:* High-frequency random index lookups, binary search (cannot access midpoint), large collections where 24–32B per-node CLR memory overhead and pointer chasing trigger severe cache/TLB misses.
  - *Signal Words:* "In-place reversal", "detect cycle / intersection", "remove N-th node from end", "reorder list with O(1) extra memory".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* Scattered managed heap objects: 8-byte `Header` + 8-byte `MethodTable` + 8-byte `Next` (+ 8-byte `Prev`) + value payload. Storing a 4-byte `int` requires 32–40 bytes ($800\%$ to $1000\%$ memory inflation).
  - *Production Systems:* Free-list allocators in operating systems, kernel process schedulers, LRU cache eviction queues in Redis/Memcached.
- **5. HOW (Operations, Implementation & Spoken Drill):**
  - *Operations Cost Model:* Prepend: $\Theta(1)$; Append (with tail): $\Theta(1)$; Access index $k$: $\Theta(k)$; Delete given reference: $\Theta(1)$ doubly, $\Theta(N)$ singly.
  - *From-Scratch Implementation:* Dual sentinel nodes (`_headSentinel`, `_tailSentinel`) for branchless 2-pointer detachment (`node.Prev.Next = node.Next; node.Next.Prev = node.Prev;`).
  - *Interview Spoken Drill (20–30s):* *"A linked list is a collection of heap nodes linked by references. I choose it when strict $O(1)$ insertion and deletion at boundaries is required, using permanent sentinel dummy nodes to eliminate head/tail edge cases."*

---

## ⚖️ Architectural Comparison: Array vs. Linked List (The Fundamental Memory Divide)
| Evaluation Metric | Array / Dynamic Array (`List<T>`) | Singly Linked List | Doubly Linked List |
| :--- | :--- | :--- | :--- |
| **Physical Memory Layout** | **Contiguous** block of memory on heap/stack | **Scattered** individual heap nodes | **Scattered** individual heap nodes |
| **Random Access `[i]`** | $\mathbf{\Theta(1)}$ direct address calculation | $\Theta(N)$ sequential pointer walk | $\Theta(N)$ sequential pointer walk |
| **CPU Cache Locality** | **Maximum (Spatial & Temporal):** Contiguous elements fill 64-byte cache lines; hardware prefetcher pre-loads adjacent data | **Poor:** Each node access dereferences an arbitrary pointer, causing frequent L1/L2/L3 cache misses | **Poor:** Double pointer dereferencing causes CPU pipeline stalls and cache line thrashing |
| **Insert / Delete at Head** | $\Theta(N)$ (requires shifting all subsequent elements right/left) | $\mathbf{\Theta(1)}$ (rewire `head` reference) | $\mathbf{\Theta(1)}$ (rewire `head` and sentinel references) |
| **Insert at Tail** | **Amortized $\Theta(1)$** ($\Theta(N)$ when reallocation buffer doubles) | $\Theta(1)$ with cached `tail` pointer | $\Theta(1)$ with cached `tail` pointer |
| **Insert / Delete in Middle** | $\Theta(N)$ memory move / copy overhead | $\Theta(1)$ rewiring *once pointer is at position* ($\Theta(N)$ to find position) | $\Theta(1)$ rewiring *once node reference is known* |
| **Memory Overhead per Element** | **0 bytes** overhead for primitive value types | **16 to 24 bytes** in 64-bit CLR (Object Header + TypeHandle + Next pointer) | **24 to 32 bytes** in 64-bit CLR (Header + TypeHandle + Next + Prev) |
| **Resizing Behavior** | Allocates new buffer ($1.5\times$ or $2\times$), copies memory, discards old buffer | Smooth, incremental per-node allocation on demand | Smooth, incremental per-node allocation on demand |
| **Garbage Collector Impact** | Low GC pressure (single array object) | **High GC pressure** (thousands of isolated node objects to trace/collect) | **High GC pressure** (higher reference density increases GC mark phase duration) |
| **Best Used When** | Frequent reads, index lookups, batch processing, known size, cache efficiency | Frequent head insertions/removals, unknown size, strict $O(1)$ memory guarantees | LRU Cache implementation (with HashMap), bidirectional browser history |

---

## 🧠 Pattern Decision Matrix (Diagnostic Tree)

Before writing any code, match the problem statement against these diagnostic signals:

| Signal / Problem Clue | Likely Pattern | Why It Works | Failure Mode / Trap |
| :--- | :--- | :--- | :--- |
| **Modifying or deleting the head node** | **Sentinel Dummy Node (`dummy.next = head`)** | Unifies head mutations with internal node mutations; eliminates `head == null` branching | Returning `head` instead of `dummy.next` after head was deleted |
| **Detecting cycles / Finding midpoint** | **Fast & Slow Pointers (Floyd's Tortoise & Hare)** | Speed difference ($2v$ vs $v$) closes the gap by 1 step/iteration inside a cycle | Null reference when checking `fast.next.next` without verifying `fast != null && fast.next != null` |
| **Finding cycle entrance** | **Floyd's Phase 2 ($L = nC - k$)** | Reset slow pointer to head, walk both at speed 1; mathematical convergence at entrance | Walking fast pointer at speed 2 during Phase 2 |
| **Reverse entire list / subsegment** | **Iterative 3-Pointer (`prev, curr, next`)** | Reverses direction of pointers in-place in $O(N)$ time with $O(1)$ auxiliary memory | Losing reference to the rest of the list before rewiring (`curr.next = prev` before saving `next`) |
| **Reverse in $K$-element blocks** | **$K$-Group Chunking + Sublist Stitching** | Count $K$ elements ahead; reverse subsegment; rewire boundary connections | Reversing leftover segment $< K$ when problem specifies leaving it intact |
| **Find $K$-th node from end in 1 pass** | **Two Pointers with Fixed $K$-Gap** | Advance `fast` by $K$ steps; move both pointers in lockstep until `fast` hits end | $K$ exceeds list length $\implies$ unhandled null reference |
| **Sort linked list in $O(N \log N)$ time and $O(1)$ space** | **Linked List Merge Sort** | Midpoint splitting via fast/slow + merging two sorted lists requires zero array allocation | Infinite recursion when midpoint split doesn't sever the link (`prev.next = null`) |
| **Copy list with random pointers in $O(1)$ space** | **Node Interleaving (Weave $\to$ Rewire $\to$ Unweave)** | Interleaves clone node directly after original (`A -> A' -> B -> B'`); clones randoms in $O(1)$ | Corrupting original list by failing to unweave properly |
| **$O(1)$ Get and Put Cache with LRU eviction** | **Doubly-Linked List + Hash Map** | Hash map provides $O(1)$ lookup; DLL provides $O(1)$ node removal and head insertion | Forgetting to update hash map when evicting tail node |

---

## 📅 2-Week Detailed Day-by-Day Schedule

---

### 🟢 WEEK 6: Singly Linked Lists, Invariants & Structural Transformations
*Theme: Pointer mechanics, sentinel invariants, cycle proofs, in-place reversals, and divide-and-conquer sorting.*

#### Day 36: Memory Architecture, Pointer Chasing, The Sentinel Dummy Node & From-Scratch Singly Linked List
- [ ] **Theory:** Physical memory model: why linked lists cause L1/L2 cache misses (non-contiguous heap allocations, pointer chasing, TLB thrashing) vs arrays. Reference semantics in C# (`class ListNode` reference types). Memory overhead derivation: 32 bytes on 64-bit CLR (Object Header 8B + MethodTable 8B + Val 4B + Padding 4B + Next 8B). The **Sentinel Dummy Node Invariant**: `var dummy = new SinglyLinkedListNode<T>(default!)`. Why dummy nodes eliminate head-modification edge cases.
- [ ] **From-Scratch Implementations:**
  - **Singly Linked List (`SinglyLinkedList<T>`)**: Standalone generic container with permanent sentinel dummy head node invariant (`_sentinel.Next = head`), `_tail` pointer for $O(1)$ append, full collection API (`AddFirst`, `AddLast`, `InsertAt`, `RemoveFirst`, `RemoveLast`, `RemoveAt`, `Remove`, `Find`, `Contains`, indexer, `Clear`, `IEnumerable<T>`), GC reference loitering prevention (severing `Next = null`), and fail-fast `_version` enumerator.
  - **Architectural Contrast:** Array vs Singly Linked List multi-metric trade-off matrix.
- [ ] **Operations:** In-place node deletion, node insertion, merging two sorted lists.
- [ ] **Core Problems:**
  - [LeetCode 206] Reverse Linked List (Easy) — *iterative 3-pointer baseline vs recursive*
  - [LeetCode 21] Merge Two Sorted Lists (Easy) — *dummy head pointer splicing*
  - [LeetCode 203] Remove Linked List Elements (Easy) — *sentinel node deletion*
- [ ] **Daily Checkpoint:** Why does `dummy.next = head` eliminate the need for `if (head == null)` or `if (head.val == val)` special-case branching? Why must an unlinked node have its `Next` reference set to `null` to avoid keeping successor nodes alive in Garbage Collection?

#### Day 37: Fast & Slow Pointers — Midpoint Finding & Cycle Detection Proof
- [ ] **Theory:** Floyd's Cycle-Finding Algorithm (Tortoise & Hare). **The Mathematical Convergence Proof:** Let $F$ be distance to cycle entrance, $C$ be cycle length. When slow enters cycle, fast is $F \pmod C$ steps ahead. Relative speed $= 1$, so fast catches slow in at most $C$ steps! **Cycle Entrance Proof:** Resetting slow to head while keeping fast at meeting point, walking both at speed 1 guarantees meeting at the entrance.
- [ ] **Operations:** Safe pointer advancing (`while (fast != null && fast.next != null)`); finding exact midpoint (odd vs even lengths).
- [ ] **Core Problems:**
  - [LeetCode 876] Middle of the Linked List (Easy) — *fast/slow pointer midpoint*
  - [LeetCode 141] Linked List Cycle (Easy) — *cycle detection*
  - [LeetCode 142] Linked List Cycle II (Medium) — *finding cycle entrance point*
- [ ] **Daily Checkpoint:** Show the modular arithmetic derivation that proves slow and fast meet at the cycle entrance in Floyd's Phase 2.

#### Day 38: In-Place Reversals & Symmetry Verification
- [ ] **Theory:** Subsegment reversal: reversing only nodes between position $m$ and $n$ with zero node reallocations. Palindrome list verification in $O(N)$ time and $O(1)$ auxiliary space: find midpoint $\to$ reverse second half $\to$ compare halves $\to$ restore list. Reorder list folding pattern.
- [ ] **Operations:** Boundary pointer preservation (`prevSublist`, `sublistHead`, `sublistTail`).
- [ ] **Core Problems:**
  - [LeetCode 92] Reverse Linked List II (Medium) — *partial subsegment reversal*
  - [LeetCode 234] Palindrome Linked List (Easy) — *midpoint + reverse + compare in $O(1)$ space*
  - [LeetCode 143] Reorder List (Medium) — *split + reverse second half + interleave merge*
- [ ] **Daily Checkpoint:** In LeetCode 92, why is it critical to preserve a pointer to the node immediately *before* position $m$ (`prevM`)?

#### Day 39: $K$-Group Reversal & Recursive Unwinding
- [ ] **Theory:** Advanced structural chunking. Reversing nodes in chunks of $K$. Counting ahead: if fewer than $K$ nodes remain, leave them unchanged. Recursive unwinding vs iterative chunk connection invariants.
- [ ] **Operations:** Maintaining `groupPrev`, identifying `kth` node, reversing chunk, rewiring `groupPrev.next` and advancing.
- [ ] **Core Problems:**
  - [LeetCode 25] Reverse Nodes in k-Group (Hard) — *the ultimate linked list interview benchmark*
  - [LeetCode 24] Swap Nodes in Pairs (Medium) — *$K=2$ special case*
- [ ] **Daily Checkpoint:** In LeetCode 25, trace the exact 4 pointer rewirings required to connect the reversed $K$-group back into the main list.

#### Day 40: Two-Pointer Removal & Intersection Invariants
- [ ] **Theory:** The Fixed $K$-Gap Pattern: finding the $N$-th node from the end in a single pass without computing list length. Finding list intersection without a hash set: the dual pointer cycle trick ($L_A + L_B = L_B + L_A$).
- [ ] **Operations:** Advancing fast pointer $N + 1$ steps ahead; simultaneous pointer walk ($p_A = p_A == null \ ? \ headB : p_A.next$).
- [ ] **Core Problems:**
  - [LeetCode 19] Remove Nth Node From End of List (Medium) — *one-pass dummy + $N$-gap*
  - [LeetCode 160] Intersection of Two Linked Lists (Easy) — *pointer switching invariant*
  - [LeetCode 86] Partition List (Medium) — *two dummy heads: smaller and greater*
- [ ] **Daily Checkpoint:** In LeetCode 160, why does switching pointers to the opposite list's head guarantee they will collide at the intersection node in at most $L_A + L_B$ steps?

#### Day 41: Sorting Lists — Merge Sort in $O(N \log N)$ Time and $O(1)$ Space
- [x] **Theory:** Why Merge Sort is the ideal sorting algorithm for Linked Lists (unlike arrays, merging two linked lists requires **$O(1)$ auxiliary space**, avoiding array merge sort's $O(N)$ allocation!). Why QuickSort is poor on singly linked lists (lack of random access / backward traversal).
- [x] **Operations:** Splitting list at midpoint via fast/slow; **severing the midpoint connection** (`mid.next = null`); recursively sorting halves; merging sorted lists.
- [x] **Core Problems:**
  - [LeetCode 148] Sort List (Medium) — *top-down and bottom-up iterative merge sort*
  - [LeetCode 147] Insertion Sort List (Medium) — *in-place insertion sort on lists*
- [x] **Daily Checkpoint:** What catastrophic bug occurs in LeetCode 148 if you forget to write `prev.next = null` before recursing on the split halves?

#### Day 42: Week 6 Integration, Pattern Contrast & Timed Practice
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Simulation (60 mins):** Solve 2 problems without hints:
  - [LeetCode 61] Rotate List (Medium) — *circular connection + cut at $(N - K \% N)$*
  - [LeetCode 328] Odd Even Linked List (Medium) — *interweaving two pointer chains*
- [x] **Review & Contrast:** Create a comparative cheat sheet: Array Operations vs Linked List Operations (Insert, Delete, Random Access, Cache Locality).

---

### 🟢 WEEK 7: Advanced Composite Architectures & System Design Primitives
*Theme: Complex pointer networks, random pointer cloning, K-way merges, and high-performance cache architectures (LRU/LFU).*

#### Day 43: Complex Pointer Rewiring & Node Interleaving
- [x] **Theory:** Deep copying graphs with cycles or arbitrary pointers. The Hash Map approach ($O(N)$ space) vs the **Node Interleaving Technique ($O(1)$ auxiliary space)**:
  - Pass 1: Weave clone node directly after original (`A -> A' -> B -> B'`).
  - Pass 2: Clone random pointers: `curr.next.random = curr.random.next`.
  - Pass 3: Unweave the lists to restore original and extract clone.
- [x] **Operations:** Multilevel doubly linked list flattening (recursive DFS vs iterative stack).
- [x] **Core Problems:**
  - [LeetCode 138] Copy List with Random Pointer (Medium) — *weave, rewire, unweave*
  - [LeetCode 430] Flatten a Multilevel Doubly Linked List (Medium) — *pointer rewiring with child branches*
- [x] **Daily Checkpoint:** In LeetCode 138, why is `curr.next.random = curr.random?.next` correct, and why would `curr.random` be incorrect?

#### Day 44: High-Performance List Arithmetic
- [x] **Theory:** Arbitrary-precision large integer addition using linked lists. Digit traversal order: least significant digit first (reverse order) vs most significant digit first (natural order). Managing carry ripples across nodes.
- [x] **Operations:** Recursive unwinding to align unequal lengths vs reversing lists vs explicit stack accumulation.
- [x] **Core Problems:**
  - [LeetCode 2] Add Two Numbers (Medium) — *reverse order digit addition with carry*
  - [LeetCode 445] Add Two Numbers II (Medium) — *natural order addition without reversing input*
- [x] **Daily Checkpoint:** In LeetCode 2, what edge case occurs if the loop finishes processing both lists but `carry == 1`?

#### Day 45: $K$-Way Merge of Linked Lists
- [x] **Theory:** Merging $K$ sorted streams. Divide-and-Conquer pairwise merging ($O(N \log K)$ time, $O(\log K)$ recursion) vs Priority Queue / Min-Heap ($O(N \log K)$ time, $O(K)$ space). Comparing cache locality and practical performance.
- [x] **Operations:** Implementing custom comparator for `PriorityQueue<ListNode, int>` in C#.
- [x] **Core Problems:**
  - [LeetCode 23] Merge k Sorted Lists (Hard) — *Min-Heap vs Divide-and-Conquer*
- [x] **Daily Checkpoint:** Why is Divide-and-Conquer pairwise merging strictly faster in practice than Min-Heap for LeetCode 23 in C#, despite both having $O(N \log K)$ asymptotic time complexity?

#### Day 46: Doubly Linked Lists From Scratch & The LRU Cache Architecture
- [x] **Theory:** The Least Recently Used (LRU) Cache policy. Why a Hash Map alone is insufficient (cannot order by access time in $O(1)$). Why a Singly Linked List is insufficient (cannot delete an arbitrary node in $O(1)$ without predecessor). **The Composite Data Structure: Hash Map + Doubly Linked List**.
  - `Dictionary<int, DoublyLinkedListNode<T>>` provides $O(1)$ key lookup.
  - Doubly Linked List with `_headSentinel` and `_tailSentinel` provides strict $O(1)$ node removal and head insertion.
- [x] **From-Scratch Implementations:**
  - **Doubly Linked List (`DoublyLinkedList<T>`)**: Standalone generic container with dual dummy sentinels (`_headSentinel`, `_tailSentinel`), generic node `DoublyLinkedListNode<T>`, atomic $O(1)$ node detachment (`node.Prev.Next = node.Next; node.Next.Prev = node.Prev;`), `AddFirst`, `AddLast`, `AddAfter`, `AddBefore`, `Remove`, `RemoveFirst`, `RemoveLast`, `Clear`, `Count`, and `IEnumerable<T>`.
  - **Memory Overhead Analysis:** 40 bytes on 64-bit CLR per node (Object Header 8B + MethodTable 8B + Prev 8B + Next 8B + Value 8B).
  - **LRU Integration:** Wiring standalone DLL primitives directly into `LRUCache<TKey, TValue>`.
- [x] **Operations:** `AddFirst`, `AddLast`, `Remove`, `MoveToHead`, `PopTail`.
- [x] **Core Problems:**
  - [LeetCode 146] LRU Cache (Medium) — *canonical system design interview primitive*
- [x] **Daily Checkpoint:** Why are both `dummyHead` and `dummyTail` sentinels used in the LRU Doubly Linked List, and how do they eliminate null checks during node removal? How does holding an explicit reference to a `DoublyLinkedListNode<T>` enable $O(1)$ removal without list traversal?

#### Day 47: Advanced Cache Architecture — The LFU Cache
- [x] **Theory:** The Least Frequently Used (LFU) Cache policy. Eviction priority: lowest access frequency; tie-breaker: least recently used. Managing two synchronized structures:
  - `nodeTable: Dictionary<int, LfuNode>` (stores key $\to$ node).
  - `freqTable: Dictionary<int, DoublyLinkedList>` (stores frequency count $\to$ DLL of nodes with that frequency).
  - Tracking `minFreq` scalar in $O(1)$ time.
- [x] **Operations:** $O(1)$ `Get` (frequency promotion) and $O(1)$ `Put` (eviction of `freqTable[minFreq].PopTail()`).
- [x] **Core Problems:**
  - [LeetCode 460] LFU Cache (Hard) — *the gold standard of complex composite data structures*
- [x] **Daily Checkpoint:** When a node's frequency increments from $F \to F + 1$, under what exact condition must the cache's global `minFreq` scalar be incremented?

#### Day 48: Week 7 Integration, Custom Design & Skip Lists
- [x] **Theory:** Designing data structures from scratch. Skip Lists: probabilistic balanced alternative to Red-Black trees using layered linked lists. $O(\log N)$ search, insert, and delete using coin-flip level promotions.
- [x] **XOR Linked List (Memory-Efficient Doubly Linked List):**
  - **Single-Field Encoding:** Instead of storing both `Next` and `Prev` references (16 bytes on 64-bit CLR), store a single `diff = (IntPtr)prev ^ (IntPtr)next`.
  - **Bidirectional Traversal:** Given predecessor address `prev`, the next address is recovered via `next = current.diff ^ prev`. Symmetrically, `prev = current.diff ^ next`.
  - **The Managed GC Reality:** Why production .NET runtimes forbid raw pointer XORing without object pinning (`GCHandle.Alloc(..., GCHandleType.Pinned)` or `fixed` blocks): a compacting GC shifts heap addresses during Gen 0/1/2 collections, which invalidates raw integer-XOR pointer calculations.
- [x] **Skip List Cross-Reference:** Foundation for probabilistic multi-layered indexing (detailed full container implementation in *Week 61-62: Probabilistic & Streaming Data Structures*).
- [x] **Operations:** Custom linked list API design; building forward pointer towers.
- [x] **Core Problems:**
  - [LeetCode 707] Design Linked List (Medium) — *implement full Singly/Doubly Linked List API*
  - [LeetCode 1206] Design Skiplist (Hard) — *probabilistic multi-level linked list*
- [x] **Daily Checkpoint:** What is the geometric probability distribution governing node heights in a Skip List, and why does $P = 1/2$ yield an expected $O(\log N)$ search time? Why does an XOR linked list halve pointer memory, and what makes it dangerous in a compacting garbage-collected runtime?

#### Day 49: Phase 2 Part 1 Milestone Assessment & Mock Interview Simulation
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Full Mock Interview Simulation (90 mins total):**
  - **Problem 1 (Structural Transformations, 45 min):** [LeetCode 25] Reverse Nodes in k-Group (Hard)
  - **Problem 2 (System Design Primitive, 45 min):** [LeetCode 146] LRU Cache (Medium)
- [x] **Comprehensive Retrospective:**
  - Audit your personal Error Log from Days 36–49.
  - Verify complete mastery of all pointer rewiring invariants.
  - Celebrate mastering Linked Lists and Composite Cache Architectures!

---

## 🛠️ Canonical C# Production Templates

### 1. Singly Linked Node & Sentinel Dummy Pattern
```csharp
public class ListNode {
    public int val;
    public ListNode next;
    public ListNode(int val = 0, ListNode next = null) {
        this.val = val;
        this.next = next;
    }
}

// Canonical Sentinel Usage:
public ListNode RemoveElements(ListNode head, int val) {
    ListNode dummy = new ListNode(0, head); // Sentinel points to head
    ListNode curr = dummy;

    while (curr.next != null) {
        if (curr.next.val == val) {
            curr.next = curr.next.next; // Bypass node
        } else {
            curr = curr.next;
        }
    }
    return dummy.next; // True head (even if original head was deleted)
}
```

### 2. In-Place Iterative 3-Pointer Reversal
```csharp
public static ListNode ReverseList(ListNode head) {
    ListNode prev = null;
    ListNode curr = head;

    while (curr != null) {
        ListNode nextTemp = curr.next; // 1. Save reference to rest of list
        curr.next = prev;              // 2. Reverse direction of pointer
        prev = curr;                   // 3. Advance prev to current
        curr = nextTemp;               // 4. Advance curr to next
    }
    return prev; // New head of reversed list
}
```

### 3. Floyd's Cycle Detection & Entrance Locator
```csharp
public static ListNode DetectCycle(ListNode head) {
    if (head == null || head.next == null) return null;

    ListNode slow = head;
    ListNode fast = head;

    // Phase 1: Determine if a cycle exists
    while (fast != null && fast.next != null) {
        slow = slow.next;
        fast = fast.next.next;
        if (slow == fast) {
            // Cycle detected! Move to Phase 2
            ListNode p1 = head;
            ListNode p2 = slow;

            // Phase 2: Walk both at speed 1 until they meet at entrance
            while (p1 != p2) {
                p1 = p1.next;
                p2 = p2.next;
            }
            return p1; // Cycle entrance node
        }
    }
    return null; // No cycle
}
```

### 4. Linked List Merge Sort ($O(N \log N)$ Time, $O(1)$ Auxiliary Space)
```csharp
public static ListNode SortList(ListNode head) {
    if (head == null || head.next == null) return head;

    // 1. Find midpoint and sever connection
    ListNode prev = null, slow = head, fast = head;
    while (fast != null && fast.next != null) {
        prev = slow;
        slow = slow.next;
        fast = fast.next.next;
    }
    prev.next = null; // CRITICAL: Sever link between left and right halves

    // 2. Recursively sort both halves
    ListNode left = SortList(head);
    ListNode right = SortList(slow);

    // 3. Merge two sorted halves
    return Merge(left, right);
}

private static ListNode Merge(ListNode l1, ListNode l2) {
    ListNode dummy = new ListNode(0);
    ListNode curr = dummy;
    while (l1 != null && l2 != null) {
        if (l1.val <= l2.val) {
            curr.next = l1;
            l1 = l1.next;
        } else {
            curr.next = l2;
            l2 = l2.next;
        }
        curr = curr.next;
    }
    curr.next = l1 ?? l2;
    return dummy.next;
}
```

### 5. LRU Cache (Doubly Linked List + Hash Map)
```csharp
public class LRUCache {
    private class DNode {
        public int Key, Val;
        public DNode Prev, Next;
        public DNode(int k = 0, int v = 0) { Key = k; Val = v; }
    }

    private readonly int _capacity;
    private readonly Dictionary<int, DNode> _map;
    private readonly DNode _head, _tail; // Sentinels

    public LRUCache(int capacity) {
        _capacity = capacity;
        _map = new Dictionary<int, DNode>();
        _head = new DNode();
        _tail = new DNode();
        _head.Next = _tail;
        _tail.Prev = _head;
    }

    public int Get(int key) {
        if (!_map.TryGetValue(key, out var node)) return -1;
        MoveToHead(node);
        return node.Val;
    }

    public void Put(int key, int value) {
        if (_map.TryGetValue(key, out var node)) {
            node.Val = value;
            MoveToHead(node);
        } else {
            if (_map.Count >= _capacity) {
                var lru = _tail.Prev;
                RemoveNode(lru);
                _map.Remove(lru.Key);
            }
            var newNode = new DNode(key, value);
            _map[key] = newNode;
            AddToHead(newNode);
        }
    }

    private void AddToHead(DNode node) {
        node.Next = _head.Next;
        node.Prev = _head;
        _head.Next.Prev = node;
        _head.Next = node;
    }

    private void RemoveNode(DNode node) {
        node.Prev.Next = node.Next;
        node.Next.Prev = node.Prev;
    }

    private void MoveToHead(DNode node) {
        RemoveNode(node);
        AddToHead(node);
    }
}
```

### 6. From-Scratch Singly Linked List (`SinglyLinkedList<T>`)
```csharp
public class SinglyLinkedListNode<T> {
    public T Value;
    public SinglyLinkedListNode<T>? Next;
    public SinglyLinkedListNode(T value, SinglyLinkedListNode<T>? next = null) {
        Value = value;
        Next = next;
    }
}

public class SinglyLinkedList<T> : IEnumerable<T> {
    private readonly SinglyLinkedListNode<T> _sentinel;
    private SinglyLinkedListNode<T> _tail;
    private int _count;
    private int _version;

    public SinglyLinkedList() {
        _sentinel = new SinglyLinkedListNode<T>(default!);
        _tail = _sentinel;
        _count = 0;
    }

    public int Count => _count;
    public bool IsEmpty => _count == 0;

    public void AddFirst(T item) {
        var node = new SinglyLinkedListNode<T>(item, _sentinel.Next);
        _sentinel.Next = node;
        if (_tail == _sentinel) _tail = node;
        _count++;
        _version++;
    }

    public void AddLast(T item) {
        var node = new SinglyLinkedListNode<T>(item);
        _tail.Next = node;
        _tail = node;
        _count++;
        _version++;
    }

    public T RemoveFirst() {
        if (IsEmpty) throw new InvalidOperationException("List is empty.");
        var first = _sentinel.Next!;
        _sentinel.Next = first.Next;
        if (_tail == first) _tail = _sentinel;
        _count--;
        _version++;
        T val = first.Value;
        first.Next = null; // Prevent reference loitering
        return val;
    }

    public IEnumerator<T> GetEnumerator() {
        int v = _version;
        var curr = _sentinel.Next;
        while (curr != null) {
            if (v != _version) throw new InvalidOperationException("Collection modified.");
            yield return curr.Value;
            curr = curr.Next;
        }
    }
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
}
```

### 7. From-Scratch Doubly Linked List (`DoublyLinkedList<T>`)
```csharp
public class DoublyLinkedListNode<T> {
    public T Value;
    public DoublyLinkedListNode<T>? Prev;
    public DoublyLinkedListNode<T>? Next;
    public DoublyLinkedListNode(T value) { Value = value; }
}

public class DoublyLinkedList<T> : IEnumerable<T> {
    private readonly DoublyLinkedListNode<T> _headSentinel;
    private readonly DoublyLinkedListNode<T> _tailSentinel;
    private int _count;
    private int _version;

    public DoublyLinkedList() {
        _headSentinel = new DoublyLinkedListNode<T>(default!);
        _tailSentinel = new DoublyLinkedListNode<T>(default!);
        _headSentinel.Next = _tailSentinel;
        _tailSentinel.Prev = _headSentinel;
        _count = 0;
    }

    public int Count => _count;
    public bool IsEmpty => _count == 0;

    public DoublyLinkedListNode<T> AddFirst(T item) {
        var node = new DoublyLinkedListNode<T>(item);
        node.Next = _headSentinel.Next;
        node.Prev = _headSentinel;
        _headSentinel.Next!.Prev = node;
        _headSentinel.Next = node;
        _count++;
        _version++;
        return node;
    }

    public DoublyLinkedListNode<T> AddLast(T item) {
        var node = new DoublyLinkedListNode<T>(item);
        node.Prev = _tailSentinel.Prev;
        node.Next = _tailSentinel;
        _tailSentinel.Prev!.Next = node;
        _tailSentinel.Prev = node;
        _count++;
        _version++;
        return node;
    }

    public void Remove(DoublyLinkedListNode<T> node) {
        if (node.Prev == null || node.Next == null) throw new InvalidOperationException("Invalid node.");
        node.Prev.Next = node.Next;
        node.Next.Prev = node.Prev;
        node.Prev = null;
        node.Next = null;
        _count--;
        _version++;
    }

    public T RemoveFirst() {
        if (IsEmpty) throw new InvalidOperationException("List is empty.");
        var first = _headSentinel.Next!;
        Remove(first);
        return first.Value;
    }

    public T RemoveLast() {
        if (IsEmpty) throw new InvalidOperationException("List is empty.");
        var last = _tailSentinel.Prev!;
        Remove(last);
        return last.Value;
    }

    public IEnumerator<T> GetEnumerator() {
        int v = _version;
        var curr = _headSentinel.Next;
        while (curr != _tailSentinel && curr != null) {
            if (v != _version) throw new InvalidOperationException("Collection modified.");
            yield return curr.Value;
            curr = curr.Next;
        }
    }
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
}
```

---

## ⚙️ Core Operations & Internal Logic Deep-Dive: Linked List Pointer Mutations & Invariants

To eliminate off-by-one errors and pointer clobbering, linked list manipulations are codified under the **5-Dimension Operational Standard**:

### 1. Sentinel-Guarded Splicing & Detachment (Zero-Branch Invariant)

```
   EMPTY SENTINEL-GUARDED LIST:
   [_headSentinel] ──Next──► [_tailSentinel]
   [_headSentinel] ◄──Prev── [_tailSentinel]

   INSERTION OF NODE [B] BETWEEN [A] AND [C]:
   Step 1: Wire new node outward:
           [B].Prev = [A]
           [B].Next = [C]
   Step 2: Wire neighbors inward:
           [A].Next = [B]
           [C].Prev = [B]
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Inserts or detaches an arbitrary node $u$ at head, tail, or interior positions in a doubly linked list without executing a single conditional null-check branch.
  - *Complexity:* Strictly $\Theta(1)$ time; strictly $\Theta(1)$ auxiliary memory (only pointer mutations).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Sentinel Setup (Constructor):*
     - Allocate permanent dummy nodes: `_head = new Node(default!)`, `_tail = new Node(default!)`.
     - Cross-link sentinels: `_head.Next = _tail; _tail.Prev = _head;`.
  2. *Splice Before Target Node (`InsertBefore(Node target, Node node)`):*
     - Node predecessor capture: `Node prev = target.Prev!;`.
     - Outward link wiring: `node.Prev = prev; node.Next = target;`.
     - Inward link redirection: `prev.Next = node; target.Prev = node;`.
     - Increment size: `_count++; _version++;`.
  3. *Detach Node (`Remove(Node node)`):*
     - Bridge neighbors: `node.Prev!.Next = node.Next;`.
     - Bridge reverse neighbors: `node.Next!.Prev = node.Prev;`.
     - **GC Neutralization:** `node.Next = null; node.Prev = null;` (cleanses references).
     - Decrement size: `_count--; _version++;`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  DETACH OPERATION: Remove Node [X]
  Before:
  [A] ◄──Prev──► [X] ◄──Prev──► [B]
       ──Next──►      ──Next──►
  
  Step 1: Bridge forward link:  [A].Next = [B]
  [A] ──────────Next──────────► [B]
  [A] ◄──Prev──► [X] ◄──Prev──  [B]
  
  Step 2: Bridge backward link: [B].Prev = [A]
  [A] ◄─────────Prev─────────── [B]
  [A] ──────────Next──────────► [B]
  
  Step 3: Sever [X]'s residual pointers:
  [X].Prev = null; [X].Next = null;  ──► [X] isolated, reclaimed by GC.
  ```
- **Dimension 4 (Invariant Preservation Proof - Non-Null Boundary Law):**
  - *Invariant:* For any user data node $u$ in the list, $u.\text{Prev} \ne \text{null}$ and $u.\text{Next} \ne \text{null}$.
  - *Proof by Induction:*
    - Base case: The list contains sentinels `_head` and `_tail`. `_head.Next == _tail` and `_tail.Prev == _head`. Neither is null.
    - Inductive Step (Insertion): When inserting $u$ between $P$ and $S$, $P$ and $S$ are guaranteed non-null by the inductive hypothesis. Setting $u.\text{Prev} = P$ and $u.\text{Next} = S$ guarantees $u$ has non-null neighbors. Setting $P.\text{Next} = u$ and $S.\text{Prev} = u$ preserves non-null links for $P$ and $S$.
    - Inductive Step (Deletion): When deleting $u$, its neighbors $P = u.\text{Prev}$ and $S = u.\text{Next}$ are bridged to each other. Because $u$ cannot be `_head` (which has no prev) or `_tail` (which has no next), $P$ and $S$ exist and are non-null.
  - Consequence: Null reference exceptions are mathematically impossible during list mutation.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Execution Flow | Correctness Guarantee |
  | :--- | :--- | :--- |
  | **Insert into Empty List** | Spliced between `_head` and `_tail` | Exactly 1 element between sentinels; count = 1 |
  | **Delete Only Element** | Spliced out; `_head.Next` points back to `_tail` | Reverts to valid empty state without null dereferences |
  | **Delete Head Element** | `target` is `_head.Next`; spliced cleanly | No special "head pointer rewrite" required |
  | **Delete Tail Element** | `target` is `_tail.Prev`; spliced cleanly | No special "tail pointer rewrite" required |

---

### 2. Iterative 3-Pointer Reversal State Machine (`prev`, `curr`, `next`)

```
   LINKED LIST REVERSAL:
   
   Initial:
   null   [ 1 ] ──► [ 2 ] ──► [ 3 ] ──► null
     ▲      ▲         ▲
    prev   curr      next
   
   Step 1 (Rewire curr.Next to prev):
   null ◄── [ 1 ]     [ 2 ] ──► [ 3 ] ──► null
     ▲        ▲         ▲
    prev     curr      next
   
   Step 2 (Advance prev and curr):
          [ 1 ]     [ 2 ] ──► [ 3 ] ──► null
            ▲         ▲
           prev      curr
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Inverts the directional orientation of all successor pointers in a singly linked list starting at `head`.
  - *Complexity:* Time: strictly $\Theta(N)$ (each link visited exactly once); Auxiliary Space: strictly $\Theta(1)$ (maintains only three pointer references on the call stack).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Initialize:* `ListNode? prev = null;`, `ListNode? curr = head;`.
  2. *Transition Loop:* While `curr != null`:
     - **Save Frontier:** `ListNode? next = curr.next;` (prevents loss of unvisited tail).
     - **Invert Link:** `curr.next = prev;` (redirects current pointer backwards).
     - **Advance Anchor:** `prev = curr;` (moves reversed sublist head forward).
     - **Advance Frontier:** `curr = next;` (steps into remaining forward list).
  3. *Halt & Return:* When `curr == null`, `prev` references the new head of the fully reversed list. Return `prev`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  State Machine Transitions over List: [1 -> 2 -> 3 -> null]
  
  [ITERATION 0: Pre-loop]
  prev = null | curr = [1] | next = undefined
  
  [ITERATION 1: Node 1 Inversion]
  next = curr.next ([2])
  curr.next = prev (null)     ──► null <- [1]
  prev = curr ([1])
  curr = next ([2])
  
  [ITERATION 2: Node 2 Inversion]
  next = curr.next ([3])
  curr.next = prev ([1])      ──► null <- [1] <- [2]
  prev = curr ([2])
  curr = next ([3])
  
  [ITERATION 3: Node 3 Inversion]
  next = curr.next (null)
  curr.next = prev ([2])      ──► null <- [1] <- [2] <- [3]
  prev = curr ([3])
  curr = next (null)
  
  [HALT: curr is null -> Return prev ([3])]
  ```
- **Dimension 4 (Invariant Preservation Proof - Topological Acyclicity):**
  - *Loop Invariant:* At the beginning of iteration $k$ (where $k \ge 0$ nodes have been processed):
    1. `prev` points to the head of a correctly reversed sublist containing the first $k$ nodes, terminating in `null`.
    2. `curr` points to the head of an unmodified forward sublist containing the remaining $N - k$ nodes, terminating in the original `null`.
    3. The two sublists are completely disjoint; no edge exists between `prev` and `curr`.
  - *Proof by Induction:*
    - *Base ($k=0$):* `prev == null` (valid empty reversed list); `curr == head` (entire forward list). Disjointness holds.
    - *Step ($k \to k+1$):* Storing `next = curr.next` saves the rest of the forward list. Mutating `curr.next = prev` extends the reversed list by attaching `prev` behind `curr`. Advancing `prev = curr` makes `curr` the new head of length $k+1$. Advancing `curr = next` restores `curr` to the head of the remaining $N - (k+1)$ nodes.
    - *Termination ($k=N$):* `curr == null`. The remaining forward list is empty. `prev` heads the reversed list of all $N$ nodes. Because all reversals pointed to already-detached nodes, no cycles can ever be created.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Trace Behavior | Result |
  | :--- | :--- | :--- |
  | **Empty List (`head == null`)** | Loop condition `curr != null` fails immediately | Returns `prev` which is `null` |
  | **Single Node (`head.next == null`)** | Runs 1 iteration; `curr.next` set to `null`; `prev` becomes node | Returns original single node |
  | **Two Nodes (`[1 -> 2]`)** | Iteration 1 reverses 1; iteration 2 reverses 2 | Returns `[2 -> 1 -> null]` |
  | **Memory Cyclic Inputs** | If input already had cycle, algorithm loops infinitely | Handled via Floyd cycle detection prior to reversal |

---

### 3. Floyd's Cycle Detection & Entrance Proof Mechanics

```
   FLOYD'S ALGORITHM ARCHITECTURE:
   
          ◄──────────── F ────────────► ◄─────── C - a ───────►
   Head ──[ · ]──[ · ]──[ · ]──► [ Entrance ] ──► [ · ] ──► [ Collision ]
                                       ▲                          │
                                       │                          ▼
                                       └─── [ · ] ◄── [ · ] ◄─────┘
                                       ◄─────────── a ────────────►
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Given the head of a linked list, determines if a cycle exists and returns the exact node where the cycle begins (cycle entrance) without modifying list nodes or allocating hash sets.
  - *Complexity:* Time: $\Theta(N)$ where $N$ is total node count; Auxiliary Space: strictly $\Theta(1)$ (two pointer references: `slow` and `fast`).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Phase 1 (Cycle Detection / Collision Search):*
     - Initialize `slow = head`, `fast = head`.
     - Loop while `fast != null && fast.next != null`:
       - `slow = slow.next;` (advances by 1 step).
       - `fast = fast.next.next;` (advances by 2 steps).
       - If `slow == fast`, a cycle exists! Break to Phase 2.
     - If loop exits because `fast` reached `null`, return `null` (no cycle exists).
  2. *Phase 2 (Entrance Identification):*
     - Reset `slow = head` (keep `fast` at the meeting/collision point).
     - While `slow != fast`:
       - `slow = slow.next;` (advances by 1 step).
       - `fast = fast.next;` (now advances by 1 step!).
     - When `slow == fast`, their point of convergence is mathematically guaranteed to be the **cycle entrance**. Return `slow`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Collision & Entrance Walk Convergence:
  Let F = distance from Head to Cycle Entrance.
  Let C = total length (circumference) of the cycle.
  Let a = distance from Cycle Entrance to Collision Point.
  
  At Phase 1 Collision:
  - Distance traveled by Slow = F + a
  - Distance traveled by Fast = F + nC + a
  - Since Fast travels twice as fast: 2(F + a) = F + nC + a  ==>  F + a = nC  ==>  F = nC - a
  
  Phase 2 Simultaneous Walk (Speed = 1):
  - Pointer 1 starts at Head, walks distance F ==> reaches Entrance!
  - Pointer 2 starts at Collision, walks distance F = nC - a:
    Starts at 'a' inside cycle + (nC - a) ==> arrives at nC (the Entrance)!
  - Both pointers collide exactly at the Entrance node!
  ```
- **Dimension 4 (Invariant Preservation Proof - Modular Arithmetic):**
  - *Derivation of Phase 1:*
    - In each step of Phase 1, the distance between `fast` and `slow` inside the cycle decreases by $2 - 1 = 1 \pmod C$.
    - Because the relative speed is 1, `fast` cannot "jump over" `slow`. They must collide in at most $C$ steps once both are inside the cycle.
  - *Derivation of Phase 2:*
    - Let $F$ be the linear lead-in length, $C$ the cycle circumference, and $a$ the forward distance from the entrance to the collision point.
    - $D_{\text{slow}} = F + a$, $D_{\text{fast}} = F + n \cdot C + a$.
    - Speed ratio: $D_{\text{fast}} = 2 \cdot D_{\text{slow}} \implies F + nC + a = 2(F + a) \implies F = nC - a = (n - 1)C + (C - a)$.
    - Notice that $(C - a)$ is the remaining distance from the collision point forward to the entrance!
    - Therefore, advancing one pointer from `head` (traversing $F$) and the other pointer from the collision point (traversing $(n-1)$ full loops plus $C - a$) causes both pointers to meet at the entrance node after exactly $F$ steps.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Phase 1 Outcome | Phase 2 Outcome |
  | :--- | :--- | :--- |
  | **Linear List (No Cycle)** | `fast` reaches `null` in $\le N/2$ steps | Returns `null` immediately |
  | **Single Node Self-Cycle (`node.next = node`)** | `fast` and `slow` collide on step 1 | `slow` reset to head; already at entrance; returns node |
  | **Two-Node Cycle (`1 <-> 2`)** | Collides in 2 steps | Identifies node 1 as entrance cleanly |
  | **Cycle at Head ($F = 0$)** | Collision occurs inside cycle; Phase 2 needs 0 steps to identify head | Returns `head` without iterating |

---

## ⚠️ Edge Case Checklist for Linked Lists

Before concluding any linked list solution, verify against these universal failure modes:

- [ ] **Null Head:** `head == null` (empty list input).
- [ ] **Single Node:** `head.next == null` (does loop terminate or crash on `head.next.next`?).
- [ ] **Two Nodes:** Test odd vs even length behaviors (midpoint finding, fast/slow loops).
- [ ] **Head Deletion:** Did the operation remove the first node? (Sentinel dummy `dummy.next` must be returned).
- [ ] **Severing Links in Split:** In merge sort or list folding, did you set `prev.next = null` to terminate the first half?
- [ ] **Cycle Guard in Fast/Slow:** Did you check `while (fast != null && fast.next != null)`? (Checking only `fast.next != null` will throw `NullReferenceException` if `fast == null`).
- [ ] **Sublist Reconnection:** In $K$-Group or Range Reversal, are both the *before* sublist pointer and the *after* sublist pointer correctly reconnected?

---

## 📈 Personal Progress Tracker (Weeks 6–7)

| Week | Primary Focus Area | Problems Solved | Mastered Invariants | Confidence (1–5) |
| :--- | :--- | :---: | :--- | :---: |
| **Week 6** | Singly Linked Lists, Invariants & Reversals | 0 / 14 | [ ] DummyHead [ ] FloydCycle [ ] ListMergeSort | ⭐☆☆☆☆ |
| **Week 7** | Complex Rewiring, LRU/LFU & SkipLists | 0 / 14 | [ ] Interleaving [ ] LRUCache [ ] LFUCache | ⭐☆☆☆☆ |

---

## 🚀 How to Begin Right Now

1. Start with **Day 36: Linked List Memory Layout, Pointer Chasing & The Sentinel Dummy Node**.
2. Understand why CPU cache lines favor arrays over linked lists.
3. Open **LeetCode 206 (Reverse Linked List)** and implement the 3-pointer iterative reversal template from memory.
4. When you are ready for Day 36's deep-dive session, simply prompt:
   `"Let's start Week 6 Day 36: Linked List Memory Layout, Pointer Chasing & The Sentinel Dummy Node."`
