# 📘 MASTER DSA LEARNING & PROMPT GUIDELINE

> **Single Source of Truth** for navigating, prompting, and mastering the 64-Week Data Structures & Algorithms Curriculum in C# / .NET.  
> Combines the curriculum from [`DSA-roadmap.md`](dsa-roadmap.md), the pedagogical engine from [`SPECIFIC_DSA_TOPIC.md`](single-topic-tutor-prompt.md), and the active phase study plans.

---

## 🧭 1. Architectural Philosophy & Dual-Pillar Framework

Every session operates on two complementary pillars:

```
┌────────────────────────────────────────────────────────┐
│                   PILLAR 1: CURRICULUM                 │
│                     DSA-roadmap.md                     │
│  64 Weeks of Topics: Arrays, Lists, Trees, Graphs, DP, │
│  Automata, Lazy Seg Trees, Sqrt Decomp, Distributed DS │
└───────────────────────────┬────────────────────────────┘
                            │ Governed by
                            ▼
┌────────────────────────────────────────────────────────┐
│                  PILLAR 2: PEDAGOGY                    │
│                 SPECIFIC_DSA_TOPIC.md                  │
│  4-Phase Interactive Flow, Topic Routing, From-Scratch │
│  Container Implementation, Proofs & Checkpoint Rubrics │
└────────────────────────────────────────────────────────┘
```

1. **Keep [`SPECIFIC_DSA_TOPIC.md`](single-topic-tutor-prompt.md) permanently:** It is the single source of truth for the tutoring standard (topic routing, interview drills, checkpoint rubrics `Grade A/B/C`, and commands like `[hint]`, `[explain]`, `[visualize]`, `[code-review]`).
2. **From-Scratch Containers are Mandatory:** For any container topic (`TOPIC_TYPE=data_structure`), we do not simply use built-in .NET collections (`List<T>`, `Stack<T>`, `Queue<T>`, `Dictionary<K,V>`). We implement production-grade, generic containers from scratch in C# with dynamic array and linked-node variants where applicable.
3. **Systems & CLR Memory Realities:** Memory is never treated as an abstract blackboard. We examine 64-byte CPU cache lines, L1/L2/L3 hit rates, pointer chasing, Large Object Heap (LOH threshold $\ge 85,000$ bytes), struct memory alignment, and Garbage Collection Gen 0/1/2 reference loitering.
4. **Preservation Guarantee:** Upgrades never delete or truncate existing theory, ASCII traces, or LeetCode problem walkthroughs.

---

## 🎯 2. Topic Routing Protocol

Before teaching any day, classify the topic into one of four kinds:

| Topic Kind (`TOPIC_TYPE`) | Primary Teaching Focus | Mandatory Deliverables | Examples |
| :--- | :--- | :--- | :--- |
| **`data_structure`** | Container representation, memory layout, invariants, state changes | **Dual from-scratch generic containers in C#** (Array-backed vs. Linked-node where applicable), GC reference loitering prevention (`default(T)`), fail-fast `_version` enumerators, amortized potential method ($\Phi$) proofs, and standalone unit test suite. | Dynamic Array, Singly/Doubly Linked List, Stack, Queue, Deque, Binary Heap, Hash Table, BST, Trie. |
| **`algorithm`** | Input/output contract, step-by-step procedure, mathematical correctness proof | Concrete procedure, loop invariants, induction/exchange argument proof, edge-case failure modes, and algorithmic implementation. | Quicksort, Merge Sort, Dijkstra, Floyd's Cycle Detection, KMP ($\pi$-array), Tarjan's Bridges, Kahn's Topo Sort. |
| **`technique`** | Problem pattern triggers, template steps, safety invariants, variants | Diagnostic signals, boilerplate template, invariant maintenance, failure modes, and brute-force to optimal LeetCode walkthroughs. | Two Pointers (Opposite Ends, Fast/Slow), Sliding Window, Prefix Sums + Hash Map, Binary Search on Answer Space, Monotonic Stack. |
| **`system_design_lite`** | Requirements, public API, eviction/caching policies, supporting structures | Interface contract, policy invariant, synchronized multi-structure coordination, concurrency/thread-safety analysis, and LeetCode system design walkthroughs. | LRU Cache, LFU Cache, In-Memory File System, Rate Limiter, Consistent Hash Ring. |

---

## 📋 3. Standard 7-Section Daily Study Guide Contract

Every daily study guide file saved in the repository must adhere to this exact 7-section structure:

1. **`1. 🧠 TEACH: Concept, Invariants & Memory Architecture`**
   - Core mental model, invariant definition, and physical hardware memory representation (cache lines, heap vs stack, CLR object headers).
   - Qualitative trade-off matrix vs nearby alternatives.
   - **20–30 second spoken interview drill** (articulating the concept out loud like a senior engineer).
2. **`2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)`** *(Mandatory for `data_structure` topics)*
   - Full, production-grade generic C# container implementation(s) from scratch.
   - Preventing GC reference loitering (`_items[index] = default(T)!` on removal).
   - Fail-fast iteration (`_version` tracking in `GetEnumerator()`).
   - Visual invariant traces (Before $\to$ Operation $\to$ After $\to$ Invariant maintained).
   - Standalone unit test verification suite (`[Topic]VerificationSuite`).
3. **`3. 🔬 ANALYZE: Mathematical & Systems Complexity`**
   - Time and space complexity table for all operations (Best, Worst, Amortized).
   - Formal mathematical derivations (Master Theorem, Aggregate Method, Potential Method $\Phi$).
   - Managed GC overhead, memory fragmentation, and cache performance.
4. **`4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs`**
   - 2–3 classic LeetCode problem walkthroughs showing:
     - Step 1: The Brute Force Instinct ($O(N^2)$ or $O(2^N)$) & bottleneck diagnosis.
     - Step 2: The Optimal Invariant & Algorithmic Insight.
     - Step 3: Visual ASCII execution trace.
     - Step 4: Clean, production C# implementation.
     - Step 5: Formal complexity derivation.
5. **`5. 🏋️ PRACTICE: Guided Exercises & Problem Set`**
   - 2–3 targeted practice problems with target time/space complexities and conceptual hints.
6. **`6. 🔗 CONNECT: The Pattern Decision Bridge`**
   - Decision tree mapping problem signals to algorithmic patterns.
   - Real-world system design connection (caching, database indexing, compilers, distributed systems).
7. **`7. 🎯 Daily Checkpoint Questions`**
   - 3–5 diagnostic questions testing conceptual, mathematical, and implementation depth.

---

## 🚀 4. Master Prompt Bank (Ready to Copy & Paste)

### 📌 Prompt 1: Continuation for Tomorrow (Week 9 Day 57)
*Use this in your current chat or when resuming to kick off Week 9 Day 57:*

```markdown
Proceed to Week 9 Day 57: Queue Internals, Circular Buffers, From-Scratch Implementations (Circular Array vs. Linked List) & FIFO Mechanics per @DSA-roadmap.md and @WEEK_8-9_STACK_QUEUE_PLAN.md following the SPECIFIC_DSA_TOPIC.md standard.
```

---

### 📌 Prompt 2: Fresh-Start Master Prompt (Starting in a Brand New Chat Window)
*Use this whenever starting a brand-new chat session to instantly anchor the AI tutor to your codebase:*

```markdown
You are my expert Big Tech Data Structures & Algorithms tutor. We are following the master curriculum in @DSA-roadmap.md, the current phase plan in @WEEK_8-9_STACK_QUEUE_PLAN.md, and the pedagogical standards in @SPECIFIC_DSA_TOPIC.md.

We have completed Weeks 1 through 8 (Days 1–56). All past core data structures (DynamicArray<T>, CustomStringBuilder, SinglyLinkedList<T>, DoublyLinkedList<T>, ArrayStack<T>, LinkedStack<T>) have been implemented from scratch with unit tests.

Please kick off:
Week 9 — Day 57: Queue Internals, Circular Buffers, From-Scratch Implementations (Circular Array vs. Linked List) & FIFO Mechanics

Requirements for Day 57 (TOPIC_TYPE = data_structure):
1. 🧠 TEACH: FIFO contract, circular ring buffer memory math, head/tail wrapping ((tail + 1) % cap), full vs empty invariants (count == cap vs sentinel gap), and a 20-30s spoken drill.
2. ⚙️ IMPLEMENT FROM SCRATCH in C#:
   - CircularArrayQueue<T>: Dynamic ring buffer, modulo arithmetic, geometric doubling with wraparound copy, GC loitering prevention (default(T)), and fail-fast enumerator.
   - LinkedQueue<T>: Singly-linked list with head (dequeue) and tail (enqueue) pointers, strict worst-case O(1) operations, and reference unlinking.
   - TwoStackQueue<T>: Implementing FIFO using two LIFO stacks (_inStack, _outStack) with amortized O(1) potential method proof.
   - QueueVerificationSuite: Standalone unit test suite verifying all 3 implementations.
3. 🔬 ANALYZE: Amortized complexity, systems cache trade-offs (ring buffer vs linked queue), and GC overhead.
4. 🎬 DEMONSTRATE: LeetCode 622 (Design Circular Queue), LeetCode 641 (Design Circular Deque), and LeetCode 232 (Implement Queue using Stacks).
5. 🏋️ PRACTICE: Guided problem set with target complexities.
6. 🔗 CONNECT: The Pattern Decision Bridge.
7. 🎯 Checkpoint questions to verify my understanding.

Save the completed guide directly to:
WEEK 9: Queue Internals, Monotonic Deques & BFS Foundations/Week 9 — Day 57: Queue Internals, Circular Buffers, From-Scratch Implementations (Circular Array vs. Linked List) & FIFO Mechanics.md
```

---

### 📌 Prompt 3: Starting a New Week / Module When Plan Does NOT Exist Yet
*Use this when transitioning to a new multi-week phase (e.g. Week 10–12 Tree Fundamentals) where `WEEK_10-12_TREE_PLAN.md` has not been created yet:*

```markdown
We are ready to start Week [X–Y]: [Module Title] from @DSA-roadmap.md using the @SPECIFIC_DSA_TOPIC.md standard.

Since the detailed weekly plan does not exist yet:
1. First, create the master study plan file: `WEEK_[X-Y]_[TOPIC]_PLAN.md` breaking down each day, diagnostic decision matrix, from-scratch container specifications, and canonical C# templates.
2. Then, immediately proceed to Week [X] Day [D]: [Topic Name] following the 7-section daily study guide standard (with from-scratch implementations for all core data structures).
```

---

### 📌 Prompt 4: Universal One-Liner for Any Future Day
*Use this for any subsequent day once the week's study plan exists:*

```markdown
Proceed to Week [X] Day [Y]: [Topic Title] per @DSA-roadmap.md and the current week study plan following the SPECIFIC_DSA_TOPIC.md standard.
```

---

### 📌 Prompt 5: Autonomous Catch-Up Prompt (Resume After Long Absence)
*Use this if you return after days or weeks and don't remember where you left off:*

```markdown
Please check the current repository progress across @DSA-roadmap.md and existing folders. 
Identify the next uncompleted day, generate the weekly plan if missing, and proceed directly to that day's study guide following @SPECIFIC_DSA_TOPIC.md.
```

---

## 🎮 5. In-Session Interactive Tutor Commands

During any study session, you can use these bracketed commands to direct the tutor:

| Command | Action |
| :--- | :--- |
| **`continue`** | Advances to the next section or phase after reviewing checkpoints. |
| **`[hint]`** | Asks for a subtle conceptual nudge without revealing code or solutions. |
| **`[explain]`** | Pauses and re-explains the current concept using simpler analogies and ASCII visuals. |
| **`[visualize]`** | Requests an ASCII or Mermaid memory state diagram, pointer movement trace, or window expansion diagram. |
| **`[code-review]`** | Paste your C# solution for review against correctness, edge cases, CLR idioms, and Big-O efficiency. |

---

## 📂 6. Repository Structure & Artifact Map

```
learn DSA in depth/
├── DSA-roadmap.md                       # Master 64-week syllabus & session framework
├── SPECIFIC_DSA_TOPIC.md                 # Pedagogical engine, routing, rubrics, interactive drill rules
├── prompt.md                            # THIS FILE: Master guideline, prompt bank, commands
├── WEEK_1-3_ARRAY_STRING_PLAN.md        # Master Plan: Days 1–21 (DynamicArray, StringBuilder)
├── WEEK_4-5_ADVANCED_ARRAY_STRING_PLAN.md# Master Plan: Days 22–35 (Binary Search, Sweepline, KMP)
├── WEEK_6-7_LINKED_LIST_PLAN.md         # Master Plan: Days 36–49 (SinglyLinkedList, DoublyLinkedList)
├── WEEK_8-9_STACK_QUEUE_PLAN.md         # Master Plan: Days 50–63 (Stack, Queue, Deque)
├── WEEK 1: Array Foundations.../        # Completed study guides (Days 1–7)
├── WEEK 2: Advanced Traversal.../       # Completed study guides (Days 8–14)
├── WEEK 3: String Fundamentals.../      # Completed study guides (Days 15–21)
├── WEEK 4: Advanced Binary Search.../   # Completed study guides (Days 22–28)
├── WEEK 5: 2D Matrices, String.../      # Completed study guides (Days 29–35)
├── WEEK 6: Singly Linked Lists.../      # Completed study guides (Days 36–42)
├── WEEK 7: Advanced Composite.../       # Completed study guides (Days 43–49)
└── WEEK 8: Stack Call Semantics.../     # Completed study guides (Days 50–56)
```

---

## 🛡️ 7. Strict Quality & Verification Checklist

Before accepting any daily study guide or plan, verify that:
- [ ] Topic Kind is properly routed (`data_structure`, `algorithm`, `technique`, `system_design_lite`).
- [ ] For all containers: Production-grade generic C# implementation from scratch is provided.
- [ ] Garbage Collection loitering prevention (`default(T)` clearing) is explicitly handled.
- [ ] Fail-fast version checking (`_version` incremented on mutation, verified in enumerator) is implemented.
- [ ] Amortized $O(1)$ proofs are derived mathematically (Aggregate & Potential methods).
- [ ] Standalone unit test suite is included and asserts all edge cases (empty collection, single element, capacity doubling, shrink-to-fit, boundary violations).
- [ ] 100% of existing theory, ASCII traces, and LeetCode problem walkthroughs are preserved.
