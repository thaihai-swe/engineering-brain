# 📘 MASTER STUDY PLAN: WEEKS 10–12 — TREE FUNDAMENTALS & HIERARCHICAL MASTERY

> **Goal:** Master hierarchical data structures, non-linear pointer topologies, recursive tree substructures, iterative state-machine traversals, $O(1)$-space Morris threading, tree path contributions, LCA divide-and-conquer, and serialization protocols.
> **Target Track:** Big Tech Interview Prep (C# / .NET CLR & Systems Architecture)
> **Daily Commitment:** ~90–120 minutes per day (21 Days total: Day 64 to Day 84)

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

### 🎤 Multi-Topic Synthesis Interview Drills (Week 10–12 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill 1: Binary Tree vs. Binary Heap vs. Hash Table
- **Interviewer Trigger:** *"What are the trade-offs of storing hierarchical or sorted data in a Tree vs. Heap vs. Hash Table?"*
- **Rooted Binary Tree:** Natural representation of hierarchical data (DOM, AST, directory trees). Edge-to-node law: $|E| = |V| - 1$. No cycle detection needed.
- **Binary Heap:** Flat array-backed complete tree enforcing partial parent-child ordering ($\text{Parent} \le \text{Children}$). $O(1)$ min-peek, $O(\log N)$ insert/extract, linear $\Theta(N)$ build.
- **Hash Table:** Instant average $O(1)$ key lookup. Zero ordering. Cannot compute predecessor, successor, or range scans.

#### Tree Traversal Synthesis: Preorder vs. Inorder vs. Postorder vs. Level-Order
- **Preorder (Root-Left-Right):** Root processed first. Ideal for serialization, cloning, and prefix expression trees.
- **Inorder (Left-Root-Right):** For BSTs, yields strictly sorted order.
- **Postorder (Left-Right-Root):** Children evaluated before parent. Essential for **bottom-up subtree contribution models** (tree height, diameter, maximum path sum, node deletion).
- **Level-Order (BFS Queue):** Explores tree layer-by-layer; essential for zigzag traversal and shortest path in tree graphs.

---

## 📐 5W1H Taxonomy: Tree & Binary Tree Foundations
- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definition:* A **Tree** is a connected acyclic graph. A **Rooted Binary Tree** has a singular `Root` and at most two children (`Left`, `Right`) per node.
  - *Core Invariants:* Edge-to-Node Law ($|E| = |V| - 1$); Unique Path Invariant (exactly 1 simple path between any two vertices); Recursive Substructure (every subtree is a valid tree).
  - *Misconception Check:* A tree is *not* a general graph; you never need a `HashSet<T> visited` set for simple traversals because cycles are mathematically impossible.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Replaces linear $O(N)$ search and rigid contiguous memory allocations with hierarchical logarithmic branching $O(\log N)$.
  - *Algorithmic Purpose:* Natural representation of hierarchical data, divide-and-conquer problem decomposition, and prefix/decision routing.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Hierarchical relationships (parent-child, DOM, organizational charts), recursive sub-problem aggregation (tree height, path sums, LCA).
  - *When to Avoid / Failure Modes:* Degenerate unbalanced trees collapse into linear linked lists with $O(N)$ depth, causing catastrophic `StackOverflowException` during recursive calls.
  - *Signal Words:* "Root-to-leaf path", "lowest common ancestor", "diameter of tree", "level-order snapshot".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* Explicit reference nodes on the heap: 16-byte header + 8-byte `Value` + 8-byte `Left` + 8-byte `Right` + 8-byte `Parent`. Deep trees require explicit heap stacks to bypass 1MB thread stack limits.
  - *Production Systems:* DOM trees in web browsers, AST (Abstract Syntax Trees) in compilers (Roslyn), directory file systems.
- **5. HOW (Operations, Implementation & Spoken Drill):**
  - *Operations Cost Model:* Traversals (Pre/In/Post/Level): $\Theta(N)$ time, $\Theta(H)$ space where $H$ is tree height ($\log N \le H \le N$).
  - *From-Scratch Implementation:* `TreeNode<T>` with recursive engines and explicit stack-based state machine iterative traversals (Morris traversal for $O(1)$ auxiliary space).
  - *Interview Spoken Drill (20–30s):* *"A binary tree is a connected acyclic graph with $|E| = |V| - 1$. I leverage post-order bottom-up aggregation for path contribution problems, and maintain explicit stacks to guard against stack overflows on skewed trees."*

---

## ⚖️ Architectural Comparison: Tree vs. Graph vs. Linked List (The Structural Continuum)
```
       [ General Graph ]
              │ (Constraint: Connected & Acyclic)
              ▼
           [ Tree ]
              │ (Constraint: Max Branching Factor = 2)
              ▼
        [ Binary Tree ]
              │ (Constraint: Branching Factor = 1)
              ▼
       [ Linked List ]
```

| Structural Property | Singly Linked List | Rooted Binary Tree | General Graph (Directed / Undirected) |
| :--- | :--- | :--- | :--- |
| **Mathematical Definition**| Linear digraph with maximum in-degree = 1 and out-degree = 1 | Connected acyclic digraph where one vertex has in-degree 0 (root) and all others have in-degree 1 | Arbitrary set of vertices $V$ and edges $E \subseteq V \times V$ |
| **Edge-to-Node Formula**| $|E| = |V| - 1$ | $\mathbf{|E| = |V| - 1}$ (strict invariant) | $0 \le |E| \le \frac{|V|(|V|-1)}{2}$ (undirected) |
| **Root / Entry Point** | Unique `Head` reference | Unique `Root` reference | Any vertex; may contain disconnected components |
| **Paths Between Two Nodes**| At most 1 directed path | **Exactly 1 unique simple path** between any two nodes | 0, 1, or multiple distinct simple paths |
| **Cycle Presence** | Forbidden (indicates corrupted list; detected via Floyd Tortoise/Hare) | **Strictly impossible** by definition | Frequent (requires cycle detection: 3-color DFS, DSU, or visited sets) |
| **Traversal Wavefronts** | Linear single-pointer step | DFS: Pre-order, In-order, Post-order<br>BFS: Level-order wavefront | DFS: Tree/Back/Forward/Cross edges<br>BFS: Shortest-path wavefronts |
| **Cycle Prevention Need**| None during standard traversal | **None** (acyclic guarantee means visited set is unnecessary) | **Mandatory** (`HashSet<T>` visited set to prevent infinite loops) |

---

## 🧠 Pattern Decision Matrix (Tree Diagnostic Tree)

Before writing any tree code, match the problem statement against these diagnostic signals:

| Signal / Problem Clue | Likely Pattern | Why It Works | Failure Mode / Trap |
| :--- | :--- | :--- | :--- |
| **Compute depth, height, diameter, or balance factor** | **Bottom-Up Post-Order DFS** | Subtree properties must be computed for children before parent can determine its own state | Calculating height via separate top-down calls on every node $\implies O(N^2)$ catastrophe |
| **Max path sum through any node (curved or straight)** | **Post-Order Contribution Model** | A node returns its max straight branch to its parent, while updating the global curved path sum | Returning curved path (`left + right + val`) to parent (a path cannot bifurcate!) |
| **Level-by-level grouping, shortest path, views** | **Queue-Based Level-Order BFS** | Explores nodes in strictly non-decreasing depth order | Forgetting `int levelSize = queue.Count` snapshot $\implies$ tier boundary collapse |
| **Traverse tree in $O(1)$ auxiliary space without recursion** | **Morris Traversal (Threaded Binary Tree)** | Temporarily links predecessor's right pointer to current node; removes thread on second visit | Forgetting to restore `pred.Right = null`, leaving tree permanently corrupted |
| **Find Lowest Common Ancestor (LCA)** | **Recursive Divide & Conquer (Bottom-Up)** | If targets are in disjoint subtrees, current node is LCA; if in same subtree, LCA is in that subtree | Assuming targets are always present without verifying existence counts |
| **Serialize and Deserialize tree** | **Preorder + Null Marker State Machine** | Preorder root-first processing allows unique reconstruction when null sentinels (`#`) are retained | Attempting unique reconstruction from preorder alone without null markers or inorder |
| **Paths summing to target value anywhere in tree** | **Prefix Sum HashMap on Tree DFS** | Tracks running cumulative sums from root; checks `map.ContainsKey(currSum - target)` in $O(1)$ | Forgetting to decrement prefix count on backtrack: `map[currSum]--` |
| **Connect horizontal sibling pointers (`Next`)** | **BFS or In-Place Parent-Linked Traversal** | Uses already established `Next` pointers of level $d$ to connect children of level $d+1$ in $O(1)$ space | Allocating an auxiliary queue when problem demands $O(1)$ space |

---

## 📅 3-Week Detailed Day-by-Day Schedule

---

### 🟢 WEEK 10: Binary Tree Properties, Traversal Mechanics & Structural Invariants
*Theme: Hierarchical memory layout, recursive substructure, stack-frame overhead, iterative state machines, and $O(1)$ Morris threading.*

#### Day 64: Tree Memory Architecture, From-Scratch `BinaryTree<T>` & Traversal Invariants
- [x] **Theory:** Hierarchical memory topology: why trees are directed acyclic graphs with in-degree 1. Node allocation in managed heap vs flat array representations (E.g. complete trees $2i+1, 2i+2$). Memory footprint of a C# `TreeNode` on 64-bit CLR (Object Header 16B + MethodTable 8B + Left 8B + Right 8B + Value 4B/8B + Padding $\approx 32\text{--}40\text{ bytes}$). Why value-type `struct` recursive trees are illegal in C# (infinite size at compile time).
- [x] **From-Scratch Implementations:**
  - **`BinaryTreeNode<T>` & `BinaryTree<T>`**: Generic node and tree container with recursive and iterative traversal engines (Preorder, Inorder, Postorder, LevelOrder).
  - **Tree Construction Utilities**: Building binary trees from serialized BFS level-order arrays (with nulls).
  - **Tree Metrics Engine**: Computing `Count`, `Height`, `LeafCount`, and `IsBalanced` from scratch.
- [x] **Operations:** Insert, Find, Depth, Clear, Recursive Traversal engines.
- [x] **Core Problems:**
  - [LeetCode 144] Binary Tree Preorder Traversal (Easy) — *root-first semantics*
  - [LeetCode 94] Binary Tree Inorder Traversal (Easy) — *left-root-right sorted projection*
  - [LeetCode 145] Binary Tree Postorder Traversal (Easy) — *children-before-parent bottom-up*
- [x] **Daily Checkpoint:** Why does a degenerate binary tree of $N$ nodes trigger a `StackOverflowException` during recursive DFS, and how does the call stack frame size determine the maximum safe recursion depth?

#### Day 65: Iterative Traversals & Explicit Stack State Machines
- [x] **Theory:** Eliminating call stack overhead. Transforming recursive call stacks into explicit heap-allocated `Stack<T>` state machines. The **Two-Pass vs One-Pass Postorder Invariant**: tracking the `lastVisitedNode` to distinguish between returning from the left subtree vs returning from the right subtree.
- [x] **Operations:** Explicit stack preorder; single-pointer left-spine push for inorder; single-stack postorder with `lastVisited` pointer.
- [x] **Core Problems:**
  - [LeetCode 94] Binary Tree Inorder Traversal (Iterative) (Easy) — *spine stack unwinding*
  - [LeetCode 144] Binary Tree Preorder Traversal (Iterative) (Easy) — *push right, push left*
  - [LeetCode 145] Binary Tree Postorder Traversal (Iterative) (Easy) — *single-stack with lastVisited tracking*
- [x] **Daily Checkpoint:** In single-stack iterative postorder traversal, how do we distinguish whether we are visiting node $X$ for the first time (to inspect its right child) or for the second time (returning from its right child)?

#### Day 66: Morris Traversal: In-Place Threaded Binary Trees ($O(1)$ Auxiliary Space)
- [x] **Theory:** The Morris Traversal discovery: achieving $O(N)$ time with **strict $O(1)$ auxiliary memory** by utilizing the "wasted" null right pointers of predecessor nodes.
  - **Threaded Binary Trees:** In an $N$-node binary tree, exactly $N+1$ pointers are `null`. Threaded trees repurpose these null pointers to point directly to in-order predecessors and successors, eliminating the call stack entirely.
  - **Predecessor Invariant:** Finding the rightmost node in the left subtree: `pred = curr.Left; while (pred.Right != null && pred.Right != curr) pred = pred.Right;`
  - **Thread Creation:** If `pred.Right == null`, set `pred.Right = curr` (create thread) and move `curr = curr.Left`.
  - **Thread Destruction:** If `pred.Right == curr`, set `pred.Right = null` (sever thread, restore original tree) and move `curr = curr.Right`.
- [x] **From-Scratch Implementation:** `MorrisTraversalEngine` supporting both Inorder and Preorder traversal in $O(1)$ auxiliary space.
- [x] **Core Problems:**
  - [LeetCode 94] Binary Tree Inorder Traversal (Morris Traversal) (Easy/Hard Concept) — *threaded inorder*
  - [LeetCode 144] Binary Tree Preorder Traversal (Morris Traversal) (Easy/Hard Concept) — *threaded preorder*
  - [LeetCode 99] Recover Binary Search Tree (Medium) — *Morris inorder state tracking in O(1) space*
- [x] **Daily Checkpoint:** Why is the time complexity of Morris Traversal strictly $O(N)$ even though we search for the in-order predecessor at every step? (Prove using edge traversal counting). How do threaded binary trees eliminate stack frames at the hardware memory level?

#### Day 67: Level-Order Traversals, Zigzag & Multi-Level BFS Aggregations
- [x] **Theory:** Breadth-First Tree Search. The Level Snapshot Invariant (`int levelSize = queue.Count`). Memory footprint of tree BFS: maximum queue width occurs at deepest layer of a balanced tree ($\lceil N/2 \rceil$ nodes $\implies O(N)$ space). Zigzag level traversal using deque/reverse toggles.
- [x] **N-ary Tree Traversal & Left-Child Right-Sibling (LCRS) Representation:**
  - Generalizing binary tree to $N$ children via `List<Node> children`.
  - Level-order and pre-order traversals iterate dynamically over child collections.
  - **LCRS Binary Representation:** Any arbitrary $N$-ary tree can be encoded as a strict binary tree using Left-Child Right-Sibling: `binaryNode.Left = firstChild`, `binaryNode.Right = nextSibling`.
  - Space complexity: Eliminates variable-length pointer arrays, bounding memory to exactly 2 references per node with $O(N)$ bi-directional reconstruction.
- [x] **Operations:** FIFO queue level-order, bidirectional zigzag ordering, bottom-up level order, N-ary child iteration.
- [x] **Core Problems:**
  - [LeetCode 102] Binary Tree Level Order Traversal (Medium) — *foundational levelSize snapshot*
  - [LeetCode 429] N-ary Tree Level Order Traversal (Medium) — *multi-child level BFS*
  - [LeetCode 103] Binary Tree Zigzag Level Order Traversal (Medium) — *alternating direction level collection*
  - [LeetCode 107] Binary Tree Level Order Traversal II (Medium) — *bottom-up level collection*
- [x] **Daily Checkpoint:** In a balanced binary tree of $1,000,000$ nodes, compare the peak memory usage of recursive DFS ($O(H)$) versus queue-based BFS ($O(W)$). What is the exact ratio of peak memory? How does LCRS representation eliminate memory fragmentation caused by `List<Node> children` allocations?

#### Day 68: Tree Symmetry, Isomorphism, Inversion & Structural Equivalence
- [x] **Theory:** Structural and value equivalence invariants. The Mirror Equivalence Invariant: tree $T_1$ and $T_2$ are symmetric mirrors if `T1.val == T2.val` AND `T1.Left` mirrors `T2.Right` AND `T1.Right` mirrors `T2.Left`. In-place pointer swapping for tree inversion.
- [x] **Operations:** Dual-pointer recursive locks; iterative parallel queue verification.
- [x] **Core Problems:**
  - [LeetCode 226] Invert Binary Tree (Easy) — *in-place child pointer swap*
  - [LeetCode 100] Same Tree (Easy) — *structural and value isomorphism*
  - [LeetCode 101] Symmetric Tree (Easy) — *mirror recursive & iterative state checks*
- [x] **Daily Checkpoint:** In [LeetCode 101], how do you prove that an iterative queue implementation of tree symmetry correctly validates the mirror condition without checking all $N^2$ node pairs?

#### Day 69: Maximum Depth, Minimum Depth & Balanced Binary Tree Invariant
- [x] **Theory:** Tree height and depth formalisms. AVL Balance Factor Invariant: a binary tree is height-balanced if and only if for every node, $|\text{height}(\text{left}) - \text{height}(\text{right})| \le 1$. The **Bottom-Up Short-Circuiting Pattern**: returning `-1` immediately when an unbalanced subtree is discovered, eliminating redundant $O(N^2)$ calculations.
- [x] **Operations:** Bottom-up height calculation with sentinel short-circuiting (`-1`), BFS early termination on first leaf.
- [x] **Core Problems:**
  - [LeetCode 104] Maximum Depth of Binary Tree (Easy) — *bottom-up postorder max*
  - [LeetCode 111] Minimum Depth of Binary Tree (Easy) — *early-exit BFS vs careful DFS leaf check*
  - [LeetCode 110] Balanced Binary Tree (Easy) — *bottom-up short-circuiting in O(N)*
- [x] **Daily Checkpoint:** In [LeetCode 111] (Minimum Depth), why is `Math.Min(minDepth(left), minDepth(right)) + 1` WRONG when a node has only one child?

#### Day 70: Week 10 Timed Synthesis & Traversal Architecture Drill
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Simulation (60 mins):** Solve 2 problems under interview conditions:
  - [LeetCode 199] Binary Tree Right Side View (Medium) — *BFS level last element vs DFS preorder (root-right-left)*
  - [LeetCode 662] Maximum Width of Binary Tree (Medium) — *heap-style coordinate indexing (2*i, 2*i+1) with overflow prevention*
- [x] **Review & Contrast:** Create Traversal Decision Matrix (Recursive DFS vs Explicit Stack vs BFS vs Morris).

---

### 🟢 WEEK 11: Tree Path Contributions, Maximum Path Sum & Lowest Common Ancestor
*Theme: Post-order bottom-up contribution models, curved vs straight paths, ancestor relationships, and prefix sums on trees.*

#### Day 71: Tree Diameter & Post-Order Bottom-Up Aggregation Pattern
- [x] **Theory:** The Diameter Invariant: the length of the longest path between any two nodes in a tree. The path does **not** need to pass through the root!
  - **The Dual-Role Principle:** At each node $u$, compute:
    1. **Local Curved Path:** $\text{leftHeight} + \text{rightHeight}$ (updates global max diameter).
    2. **Return Value to Parent:** $\max(\text{leftHeight}, \text{rightHeight}) + 1$ (straight branch extending upward).
- [x] **Operations:** Bottom-up state propagation, global variable accumulator pattern.
- [x] **Core Problems:**
  - [LeetCode 543] Diameter of Binary Tree (Easy) — *canonical dual-role aggregation*
  - [LeetCode 1245] Tree Diameter (Medium) — *general N-ary / undirected tree diameter via 2-pass BFS or DFS*
  - [LeetCode 687] Longest Univalue Path (Medium) — *conditional branch contribution*
- [x] **Daily Checkpoint:** Why can a node NEVER return the length of its curved path (`leftHeight + rightHeight`) to its parent? What topological rule prevents a valid simple path from branching twice?

#### Day 72: Binary Tree Maximum Path Sum — The Global Variable Contribution Model
- [x] **Theory:** The pinnacle of post-order contribution problems. Nodes may contain **negative values**.
  - **The Positive Bottleneck Rule:** If a child subtree's maximum contribution is negative, **ignore it** by capping at zero: $\max(0, \text{childContrib})$.
  - **Global Maximum State:** $\text{currentMaxPath} = \text{node.val} + \max(0, \text{left}) + \max(0, \text{right})$.
  - **Branch Return Value:** $\text{returnVal} = \text{node.val} + \max(0, \max(\text{left}, \text{right}))$.
- [x] **Operations:** Negative value suppression, global maximum accumulator tracking.
- [x] **Core Problems:**
  - [LeetCode 124] Binary Tree Maximum Path Sum (Hard) — *the gold standard tree interview question*
  - [LeetCode 337] House Robber III (Medium) — *tree DP: (robNode, skipNode) state tuple*
- [x] **Daily Checkpoint:** In [LeetCode 124], why must the global maximum tracker be initialized to `int.MinValue` rather than `0`? What happens if all nodes in the tree are negative (e.g. `[-3]`)?

#### Day 73: Path Sum Variations (Root-to-Leaf, All Paths, Prefix Sums on Tree Paths)
- [x] **Theory:** Path verification variants:
  - **Type 1 (Root-to-Leaf):** State carried downward via DFS subtraction (`targetSum - node.val`).
  - **Type 2 (All Paths Accumulation):** Backtracking with path lists.
  - **Type 3 (Arbitrary Ancestor-to-Descendant):** Combining **Prefix Sums** with Tree DFS. Using a `Dictionary<long, int>` to track prefix sum frequencies along the current DFS branch in $O(N)$ time.
- [x] **Operations:** Backtracking removal, prefix sum dictionary unwinding on DFS exit (`map[currSum]--`).
- [x] **Core Problems:**
  - [LeetCode 112] Path Sum (Easy) — *root-to-leaf target subtraction*
  - [LeetCode 113] Path Sum II (Medium) — *backtracking path list collection*
  - [LeetCode 437] Path Sum III (Medium) — *prefix sum map on tree DFS in O(N)*
- [x] **Daily Checkpoint:** In [LeetCode 437] (Path Sum III), why is it mandatory to decrement `prefixMap[currentSum]--` when backtracking out of a node? What cross-branch corruption occurs if this step is omitted?

#### Day 74: Lowest Common Ancestor (LCA) in Binary Trees
- [x] **Theory:** The Lowest Common Ancestor (LCA) Invariant: the deepest node $u$ that has both $p$ and $q$ as descendants.
  - **Case 1:** $p$ and $q$ reside in different subtrees of $u$ $\implies u$ is their LCA!
  - **Case 2:** Both reside in the left subtree $\implies$ LCA is in the left subtree.
  - **Case 3:** Both reside in the right subtree $\implies$ LCA is in the right subtree.
  - **Case 4:** Node $u$ is itself $p$ or $q \implies u$ is the LCA.
  - **Special Variant:** Nodes with parent pointers (reducing LCA to Intersection of Two Linked Lists!).
- [x] **Operations:** Recursive divide-and-conquer; parent pointer intersection tracking; defensive node existence counting.
- [x] **Core Problems:**
  - [LeetCode 236] Lowest Common Ancestor of a Binary Tree (Medium) — *canonical recursive divide*
  - [LeetCode 1650] Lowest Common Ancestor of a Binary Tree III (Medium) — *parent pointers / two-pointer cycle*
  - [LeetCode 1644] Lowest Common Ancestor of a Binary Tree II (Medium) — *when p or q might not exist*
- [x] **Daily Checkpoint:** In [LeetCode 236], if $p$ is an ancestor of $q$, explain why the recursive algorithm returns $p$ without ever visiting the subtree containing $q$. Why does this optimization fail in [LeetCode 1644]?

#### Day 75: Binary Tree Boundary Traversal & Vertical Order Traversal
- [x] **Theory:** Multi-pass boundary extraction:
  1. Root node.
  2. Left Boundary (top-down, excluding leaves).
  3. All Leaves (left-to-right, via bottom-up traversal).
  4. Right Boundary (bottom-up, excluding leaves, collected via recursion stack or reversed).
  - **Vertical Order Traversal:** Mapping columns $c$ and rows $r$; handling sorting rules when nodes occupy identical $(r, c)$ coordinates.
- [x] **Operations:** Directional boundary traversals; column coordinate mapping with BFS.
- [x] **Core Problems:**
  - [LeetCode 545] Boundary of Binary Tree (Medium) — *composite 4-pass boundary extraction*
  - [LeetCode 314] Binary Tree Vertical Order Traversal (Medium) — *BFS coordinate grouping*
  - [LeetCode 987] Vertical Order Traversal of a Binary Tree (Hard) — *multi-criteria sorting (col, row, val)*
- [x] **Daily Checkpoint:** In [LeetCode 545] (Boundary of Binary Tree), why must leaves be collected in a separate unified pass rather than being included during the left and right boundary traversals?

#### Day 76: Flatten Binary Tree to Linked List & In-Place Pointer Rewiring
- [x] **Theory:** In-place tree structural transformations:
  - Transforming a binary tree into a right-skewed linked list in-place (preorder sequence).
  - **Approach 1 (Reverse Postorder DFS):** `Right -> Left -> Root`, keeping a `prev` pointer.
  - **Approach 2 (In-Place Predecessor Splicing):** For every node with a left child, find its in-order predecessor, link predecessor's right to current's right, and move left child to right! $O(N)$ time, $O(1)$ space.
- [x] **Operations:** Pointer splicing; reverse postorder threading.
- [x] **Core Problems:**
  - [LeetCode 114] Flatten Binary Tree to Linked List (Medium) — *in-place right spine splicing*
  - [LeetCode 430] Flatten a Multilevel Doubly Linked List (Medium) — *multilevel tree-to-list flattening*
- [x] **Daily Checkpoint:** In [LeetCode 114], trace how predecessor splicing transforms the tree into a linked list in $O(1)$ auxiliary space without allocating any new nodes or stack frames.

#### Day 77: Week 11 Timed Synthesis & Path Contribution Drill
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Simulation (60 mins):** Solve 2 problems under interview conditions:
  - [LeetCode 863] All Nodes Distance K in Binary Tree (Medium) — *tree to graph conversion or parent map BFS*
  - [LeetCode 257] Binary Tree Paths (Easy) — *clean string path backtracking*
- [x] **Review & Contrast:** Master Tree Path Cheat Sheet: Curved Paths vs Straight Branches vs Prefix Sum Tracks.

---

### 🟢 WEEK 12: Binary Tree Serialization, Reconstruction & Composite Views
*Theme: Tree encoding protocols, unambiguous reconstruction, sibling linkage, and Phase 3 Milestone Assessment.*

#### Day 78: Binary Tree Serialization & Deserialization
- [x] **Theory:** Serialization protocols for non-linear structures. Why a traversal alone cannot uniquely reconstruct an arbitrary binary tree without either:
  1. A second traversal with distinct order (e.g. Preorder + Inorder).
  2. Explicit **null sentinels** (e.g. `#` or `null`) marking missing children.
  - **Preorder Serialization:** `Root, Left, Right` with delimiter (comma) and null marker.
  - **Level-Order Serialization:** BFS queue token stream matching LeetCode format.
- [x] **Operations:** String tokenization, recursive iterator deserialization, queue-based BFS reconstruction.
- [x] **Core Problems:**
  - [LeetCode 297] Serialize and Deserialize Binary Tree (Hard) — *the canonical serialization protocol*
  - [LeetCode 449] Serialize and Deserialize BST (Medium) — *optimizing BST serialization without null markers*
- [x] **Daily Checkpoint:** Why does a Preorder traversal with explicit null markers uniquely identify an arbitrary binary tree, whereas a Preorder traversal without null markers can correspond to multiple valid tree topologies?

#### Day 79: Binary Tree Reconstruction from Traversals
- [x] **Theory:** The Dual-Traversal Reconstruction Invariant:
  - **Preorder + Inorder:** First element of Preorder is the root. Finding that root in Inorder divides the tree into:
    - Left Subtree: Inorder range $[inStart, rootIdx - 1]$.
    - Right Subtree: Inorder range $[rootIdx + 1, inEnd]$.
  - **The Hash Map Acceleration:** Using a `Dictionary<int, int>` to find the root's inorder index in $O(1)$ time, reducing reconstruction from $O(N^2)$ to **strict $O(N)$**.
- [x] **Operations:** Divide-and-conquer index arithmetic, preorder pointer advancement.
- [x] **Core Problems:**
  - [LeetCode 105] Construct Binary Tree from Preorder and Inorder Traversal (Medium) — *canonical index divide*
  - [LeetCode 106] Construct Binary Tree from Inorder and Postorder Traversal (Medium) — *postorder reverse root*
  - [LeetCode 889] Construct Binary Tree from Preorder and Postorder Traversal (Medium) — *non-unique reconstruction*
- [x] **Daily Checkpoint:** In [LeetCode 105], how do we calculate the exact number of nodes in the left subtree to determine the split boundary in the `preorder` array?

#### Day 80: Populating Next Right Pointers in Each Node
- [x] **Theory:** Horizontal pointer linkage:
  - **Perfect Binary Trees:** Connecting siblings `node.Left.Next = node.Right`, and connecting cousin boundaries `node.Right.Next = node.Next.Left` in $O(1)$ space using existing `Next` pointers.
  - **Arbitrary Binary Trees:** Using a **dummy head sentinel** for each level to track the frontier of the next tier in strict $O(1)$ auxiliary space.
- [x] **Operations:** Pointer sewing; level dummy head advancing.
- [x] **Core Problems:**
  - [LeetCode 116] Populating Next Right Pointers in Each Node (Medium) — *perfect tree O(1) space linkage*
  - [LeetCode 117] Populating Next Right Pointers in Each Node II (Medium) — *arbitrary tree dummy sentinel sewing*
- [x] **Daily Checkpoint:** In [LeetCode 117], how does maintaining a dummy node for level $d+1$ allow us to traverse level $d$ and link level $d+1$ in strict $O(1)$ auxiliary space without a queue?

#### Day 81: Subtree Matching & Merging
- [x] **Theory:** Structural and content matching:
  - **Subtree Identification:** Determining if tree $S$ contains tree $T$. Naive DFS takes $O(|S| \cdot |T|)$.
  - **Serialization / Merkle Hashing:** Serializing subtrees or hashing tree structures to achieve $O(|S| + |T|)$ matching.
  - **Duplicate Subtrees:** Finding duplicate subtrees using postorder serialization signatures in a hash map.
- [x] **Operations:** Dual-recursion isomorphism; tree serialization hashing.
- [x] **Core Problems:**
  - [LeetCode 572] Subtree of Another Tree (Easy) — *dual DFS match vs KMP on tree serialization*
  - [LeetCode 617] Merge Two Binary Trees (Easy) — *in-place structural superposition*
  - [LeetCode 652] Find Duplicate Subtrees (Medium) — *postorder serialization ID mapping*
- [x] **Daily Checkpoint:** In [LeetCode 652] (Find Duplicate Subtrees), why does serialization using Postorder require null markers to avoid false positive duplicate matches?

#### Day 82: Tree Count & Enumeration: Unique Binary Search Trees & Catalan Numbers
- [x] **Theory:** Combinatorial tree enumeration:
  - The number of structurally unique BSTs that can be formed with $n$ distinct keys is given by the **Catalan Number**:
    $$C_n = \frac{1}{n+1} \binom{2n}{n} = \sum_{i=1}^{n} C_{i-1} \cdot C_{n-i}$$
  - Dynamic Programming construction for $C_n$.
  - Generating all structural combinations via recursive divide-and-conquer cartesian products.
- [x] **Operations:** 1D DP tabulation; cartesian subtree combination generation.
- [x] **Core Problems:**
  - [LeetCode 96] Unique Binary Search Trees (Medium) — *Catalan number DP*
  - [LeetCode 95] Unique Binary Search Trees II (Medium) — *recursive subtree cartesian generation*
- [x] **Daily Checkpoint:** Explain why the number of unique binary search trees with $n$ nodes satisfies the recurrence $G(n) = \sum_{i=1}^{n} G(i-1) \cdot G(n-i)$. What do $G(i-1)$ and $G(n-i)$ represent physically?

#### Day 83: Week 12 Comprehensive Tree Integration & Custom Data Structure Design
- [x] **Expression Tree Construction & Evaluation (Abstract Syntax Trees):**
  - Building AST from postfix / prefix expressions using an operator/operand stack.
  - Invariant: Leaf nodes are operands (numerical constants or variables); internal nodes are operators (`+`, `-`, `*`, `/`).
  - Recursive evaluation: Post-order traversal where children are evaluated before applying parent operator.
  - Real-world system primitive: Roslyn C# compiler `SyntaxTree` and LINQ `Expression<Func<T>>` parse trees.
- [x] **Timed Simulation (60 mins):** Solve 2 problems under interview conditions:
  - [LeetCode 1110] Delete Nodes And Return Forest (Medium) — *postorder disconnection & forest collection*
  - [LeetCode 968] Binary Tree Cameras (Hard) — *greedy postorder state machine: (0: uncovered, 1: has camera, 2: covered)*
- [x] **Review & Contrast:** Master Tree Design Principles: Memory layouts, serialization protocols, expression trees, and state machines.

#### Day 84: Phase 3 Milestone Assessment & Mock Interview Simulation
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Full Mock Interview Simulation (90 mins total):**
  - **Problem 1 (Tree Path Contribution, 45 min):** [LeetCode 124] Binary Tree Maximum Path Sum (Hard)
  - **Problem 2 (Tree Serialization Protocol, 45 min):** [LeetCode 297] Serialize and Deserialize Binary Tree (Hard)
- [x] **Comprehensive Retrospective:**
  - Audit your personal Error Log from Days 64–84.
  - Verify complete mastery of all tree invariants, traversals, and proofs.
  - Celebrate mastering Binary Trees!

---

## 🛠️ Canonical C# Production Templates

### 1. From-Scratch Generic `BinaryTree<T>` Container

```csharp
using System;
using System.Collections.Generic;

namespace AdvancedDSA.Trees
{
    public sealed class BinaryTreeNode<T>
    {
        public T Value;
        public BinaryTreeNode<T>? Left;
        public BinaryTreeNode<T>? Right;

        public BinaryTreeNode(T value, BinaryTreeNode<T>? left = null, BinaryTreeNode<T>? right = null)
        {
            Value = value;
            Left = left;
            Right = right;
        }

        public bool IsLeaf => Left == null && Right == null;
    }

    public sealed class BinaryTree<T>
    {
        public BinaryTreeNode<T>? Root { get; set; }

        public BinaryTree(BinaryTreeNode<T>? root = null)
        {
            Root = root;
        }

        // ==========================================
        // 1. RECURSIVE TRAVERSALS
        // ==========================================

        public List<T> PreorderRecursive()
        {
            var result = new List<T>();
            PreorderDfs(Root, result);
            return result;
        }

        private static void PreorderDfs(BinaryTreeNode<T>? node, List<T> result)
        {
            if (node == null) return;
            result.Add(node.Value);
            PreorderDfs(node.Left, result);
            PreorderDfs(node.Right, result);
        }

        public List<T> InorderRecursive()
        {
            var result = new List<T>();
            InorderDfs(Root, result);
            return result;
        }

        private static void InorderDfs(BinaryTreeNode<T>? node, List<T> result)
        {
            if (node == null) return;
            InorderDfs(node.Left, result);
            result.Add(node.Value);
            InorderDfs(node.Right, result);
        }

        public List<T> PostorderRecursive()
        {
            var result = new List<T>();
            PostorderDfs(Root, result);
            return result;
        }

        private static void PostorderDfs(BinaryTreeNode<T>? node, List<T> result)
        {
            if (node == null) return;
            PostorderDfs(node.Left, result);
            PostorderDfs(node.Right, result);
            result.Add(node.Value);
        }

        // ==========================================
        // 2. ITERATIVE TRAVERSALS (EXPLICIT STACKS)
        // ==========================================

        public List<T> InorderIterative()
        {
            var result = new List<T>();
            var stack = new Stack<BinaryTreeNode<T>>();
            var curr = Root;

            while (curr != null || stack.Count > 0)
            {
                // Push left spine
                while (curr != null)
                {
                    stack.Push(curr);
                    curr = curr.Left;
                }

                curr = stack.Pop();
                result.Add(curr.Value);
                curr = curr.Right;
            }

            return result;
        }

        public List<T> PostorderIterativeSingleStack()
        {
            var result = new List<T>();
            if (Root == null) return result;

            var stack = new Stack<BinaryTreeNode<T>>();
            var curr = Root;
            BinaryTreeNode<T>? lastVisited = null;

            while (curr != null || stack.Count > 0)
            {
                if (curr != null)
                {
                    stack.Push(curr);
                    curr = curr.Left;
                }
                else
                {
                    var peekNode = stack.Peek();
                    // If right child exists and traversing from left child, move right
                    if (peekNode.Right != null && lastVisited != peekNode.Right)
                    {
                        curr = peekNode.Right;
                    }
                    else
                    {
                        result.Add(peekNode.Value);
                        lastVisited = stack.Pop();
                    }
                }
            }

            return result;
        }

        // ==========================================
        // 3. LEVEL-ORDER SNAPSHOT TRAVERSAL (BFS)
        // ==========================================

        public List<List<T>> LevelOrder()
        {
            var result = new List<List<T>>();
            if (Root == null) return result;

            var queue = new Queue<BinaryTreeNode<T>>();
            queue.Enqueue(Root);

            while (queue.Count > 0)
            {
                int levelSize = queue.Count;
                var currentLevel = new List<T>(levelSize);

                for (int i = 0; i < levelSize; i++)
                {
                    var node = queue.Dequeue();
                    currentLevel.Add(node.Value);

                    if (node.Left != null) queue.Enqueue(node.Left);
                    if (node.Right != null) queue.Enqueue(node.Right);
                }

                result.Add(currentLevel);
            }

            return result;
        }

        // ==========================================
        // 4. TREE METRICS
        // ==========================================

        public int Height() => ComputeHeight(Root);

        private static int ComputeHeight(BinaryTreeNode<T>? node)
        {
            if (node == null) return 0;
            return 1 + Math.Max(ComputeHeight(node.Left), ComputeHeight(node.Right));
        }

        public bool IsBalanced() => CheckBalance(Root) != -1;

        private static int CheckBalance(BinaryTreeNode<T>? node)
        {
            if (node == null) return 0;

            int leftH = CheckBalance(node.Left);
            if (leftH == -1) return -1;

            int rightH = CheckBalance(node.Right);
            if (rightH == -1) return -1;

            if (Math.Abs(leftH - rightH) > 1) return -1;
            return 1 + Math.Max(leftH, rightH);
        }
    }
}
```

---

### 2. Morris Traversal Engine ($O(1)$ Auxiliary Space)

```csharp
using System.Collections.Generic;

namespace AdvancedDSA.Trees
{
    public static class MorrisTraversalEngine
    {
        public static List<T> Inorder<T>(BinaryTreeNode<T>? root)
        {
            var result = new List<T>();
            var curr = root;

            while (curr != null)
            {
                if (curr.Left == null)
                {
                    result.Add(curr.Value);
                    curr = curr.Right;
                }
                else
                {
                    // Find inorder predecessor
                    var pred = curr.Left;
                    while (pred.Right != null && pred.Right != curr)
                    {
                        pred = pred.Right;
                    }

                    if (pred.Right == null)
                    {
                        // Create temporary thread
                        pred.Right = curr;
                        curr = curr.Left;
                    }
                    else
                    {
                        // Sever temporary thread (tree restored!)
                        pred.Right = null;
                        result.Add(curr.Value);
                        curr = curr.Right;
                    }
                }
            }

            return result;
        }

        public static List<T> Preorder<T>(BinaryTreeNode<T>? root)
        {
            var result = new List<T>();
            var curr = root;

            while (curr != null)
            {
                if (curr.Left == null)
                {
                    result.Add(curr.Value);
                    curr = curr.Right;
                }
                else
                {
                    var pred = curr.Left;
                    while (pred.Right != null && pred.Right != curr)
                    {
                        pred = pred.Right;
                    }

                    if (pred.Right == null)
                    {
                        // Visit before drilling left
                        result.Add(curr.Value);
                        pred.Right = curr;
                        curr = curr.Left;
                    }
                    else
                    {
                        pred.Right = null;
                        curr = curr.Right;
                    }
                }
            }

            return result;
        }
    }
}
```

---

## ⚙️ Core Operations & Internal Logic Deep-Dive: Binary Tree Pointer Mutations & State Machines

To master hierarchical pointer structures beyond recursive boilerplate, binary tree operations are codified across the **5-Dimension Operational Standard**:

### 1. Stack-Frame State Machine Traversal (Iterative Pre/In/Postorder)

```
   RECURSIVE ACTIVATION RECORD EMULATION VIA STATE MACHINE:
   
   State 0 (Process / Left) ──► Emit Preorder ──► Push State 1 ──► Push Left Child (State 0)
                                                        │
   State 1 (Inorder / Right) ──► Emit Inorder ──► Push State 2 ──► Push Right Child (State 0)
                                                        │
   State 2 (Postorder)       ──► Emit Postorder ──► Pop Frame (Exit Subroutine)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Traverses all $N$ nodes of a binary tree in preorder, inorder, or postorder without invoking CLR call-stack recursion.
  - *Complexity:* Time: strictly $\Theta(N)$ (each node visits states 0, 1, 2); Auxiliary Space: $\Theta(H)$ where $H$ is tree height ($\log N \le H \le N$).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Stack Representation:* Maintain explicit stack storing pairs: `Stack<(TreeNode<T> Node, int Phase)>`.
  2. *Initialize:* Push `(root, 0)` onto stack if `root != null`.
  3. *Dispatch Loop:* While stack is not empty:
     - Pop `(curr, phase)`.
     - **Phase 0 (First Arrival):** If preorder, output `curr.Value`. Push `(curr, 1)`. If `curr.Left != null`, push `(curr.Left, 0)`.
     - **Phase 1 (Return from Left Subtree):** If inorder, output `curr.Value`. Push `(curr, 2)`. If `curr.Right != null`, push `(curr.Right, 0)`.
     - **Phase 2 (Return from Right Subtree):** If postorder, output `curr.Value`. Frame discarded (analogous to returning from method).
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Tree:      [ 1 ]
            /     \
         [ 2 ]   [ 3 ]
  
  Step 1: Pop (1, Phase 0) -> Emit Preorder [1] -> Push (1, Phase 1) -> Push (2, Phase 0)
          Stack = [(1, 1), (2, 0)]
  Step 2: Pop (2, Phase 0) -> Emit Preorder [2] -> Push (2, Phase 1) -> (2.Left is null)
          Stack = [(1, 1), (2, 1)]
  Step 3: Pop (2, Phase 1) -> Emit Inorder [2]  -> Push (2, Phase 2) -> (2.Right is null)
          Stack = [(1, 1), (2, 2)]
  Step 4: Pop (2, Phase 2) -> Emit Postorder [2] -> Node 2 complete!
          Stack = [(1, 1)]
  Step 5: Pop (1, Phase 1) -> Emit Inorder [1]  -> Push (1, Phase 2) -> Push (3, Phase 0)
          Stack = [(1, 2), (3, 0)]
  ```
- **Dimension 4 (Invariant Preservation Proof - State Progress Law):**
  - *Phase Monotonicity Invariant:* For any node $u$, its state transitions follow a strict directed acyclic order $0 \to 1 \to 2$.
  - Each transition consumes $O(1)$ operations and executes at most once per node.
  - Since there are $N$ nodes, total stack pushes $\le 3N$ and total stack pops $\le 3N$. Total operations $= 6N = \Theta(N)$.
  - Heap-allocated stack guards against OS thread stack limits (1MB default in .NET), eliminating `StackOverflowException`.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Scenario | Runtime Execution | Invariant Guarantee |
  | :--- | :--- | :--- |
  | **Empty Tree (`root == null`)** | Stack empty initially; 0 iterations | Returns empty list immediately |
  | **Left-Skewed Chain ($H = N$)** | Stack depth reaches $N$ on heap | Survives deep depths where recursion fails |
  | **Single Node Tree** | Cycles $0 \to 1 \to 2$ in 3 pops | Emits single value in all three orderings |

---

### 2. Morris Threaded In-Order Traversal ($O(1)$ Auxiliary Space)

```
   MORRIS THREADING MECHANICS:
   
          [ 2 ] <──────────────┐
         /     \               │ (pred.Right temporary thread!)
      [ 1 ]───►─┘             [ 3 ]
     (pred)
   
   1. Locate predecessor of curr (rightmost node in left subtree).
   2. If pred.Right == null -> Thread to curr, move curr = curr.Left.
   3. If pred.Right == curr -> Sever thread (pred.Right = null), visit curr, move curr = curr.Right.
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Traverses binary tree in in-order sequence without allocating an explicit stack or modifying tree structure permanently.
  - *Complexity:* Time: strictly $\Theta(N)$ (each edge traversed at most 2 times); Auxiliary Space: strictly $\Theta(1)$ (only two pointer references: `curr` and `pred`).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Initialize:* `curr = root`.
  2. *Traversal Loop:* While `curr != null`:
     - If `curr.Left == null`:
       - Visit: `result.Add(curr.Value);`
       - Advance: `curr = curr.Right;`
     - Else:
       - Find predecessor: `pred = curr.Left; while (pred.Right != null && pred.Right != curr) pred = pred.Right;`
       - **Branch A (`pred.Right == null`):**
         - Establish thread: `pred.Right = curr;`
         - Step into left child: `curr = curr.Left;`
       - **Branch B (`pred.Right == curr`):**
         - Sever thread: `pred.Right = null;` (restores original tree topology!).
         - Visit: `result.Add(curr.Value);`
         - Step into right child: `curr = curr.Right;`
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  In-Order Walk on [2, 1, 3]:
  
  [STATE 1: curr = 2. Left child exists. pred = 1]
  pred.Right is null -> Create thread: 1.Right = 2. Advance curr = 1.
  
  [STATE 2: curr = 1. curr.Left is null]
  Visit curr [1]. Advance curr = curr.Right (follows thread to 2!).
  
  [STATE 3: curr = 2. pred = 1. pred.Right == curr (Thread detected!)]
  Sever thread: 1.Right = null (tree 100% restored).
  Visit curr [2]. Advance curr = curr.Right (moves to 3).
  
  [STATE 4: curr = 3. curr.Left is null]
  Visit curr [3]. Advance curr = curr.Right (null). Loop halts.
  Result: [1, 2, 3] with 0 bytes allocated and tree intact!
  ```
- **Dimension 4 (Invariant Preservation Proof - Reversibility Theorem):**
  - *Edge Traversal Law:* An edge in the left subtree is traversed at most twice:
    1. Once when finding the predecessor to *create* the thread.
    2. Once when finding the predecessor to *destroy* the thread.
  - Because finding all predecessors traverses each edge in the tree at most twice, total pointer hops $\le 2(N - 1) = O(N)$.
  - *Topological Restoration:* Every created thread (`pred.Right = curr`) is visited a second time and set back to `null`. At termination, the tree is mathematically and structurally isomorphic to its initial state.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Operational Behavior | Structural Guarantee |
  | :--- | :--- | :--- |
  | **Right-Skewed Tree** | `curr.Left` is always null; acts as linear linked list | Zero threads created; $N$ iterations |
  | **Full Tree** | Thread created from rightmost leaf of each subtree | Cleanly reverses all threads; no cycles retained |
  | **Concurrent Reads** | Mutates pointers temporarily during traversal | Thread-unsafe for concurrent readers; single-thread only |

---

### 3. Post-Order Bottom-Up Contribution Model (Max Path Sum & Diameter)

```
   BOTTOM-UP SUBTREE CONTRIBUTION HARVESTING:
   
             (u)  ──► Global Update: maxPath = max(maxPath, u.val + left + right)
            /   \
          (L)   (R)
           │     │
           ▲     ▲
     left = max(0, Dfs(L))
     right = max(0, Dfs(R))
     
     Return upward to parent: u.val + max(left, right)  (Can ONLY extend one branch!)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Computes global non-local path metrics (tree diameter, binary tree maximum path sum) by gathering subproblem solutions from children before computing parent state.
  - *Complexity:* Time: $\Theta(N)$ (visits every node once); Auxiliary Space: $\Theta(H)$ call stack depth.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Base Case:* If `node == null`, return 0.
  2. *Subtree Exploration:*
     - `int leftContrib = Math.Max(0, Dfs(node.Left));` (negative branches pruned).
     - `int rightContrib = Math.Max(0, Dfs(node.Right));`.
  3. *Local Curvature Synthesis:*
     - Update global accumulator with path crossing `node`:
       $$\text{currentPath} = \text{node.Value} + \text{leftContrib} + \text{rightContrib}$$
       $$\text{globalMax} = \max(\text{globalMax}, \text{currentPath})$$
  4. *Unilateral Return:*
     - Return upward to parent: `node.Value + Math.Max(leftContrib, rightContrib)`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Tree Maximum Path Sum on [-10, 9, 20, null, null, 15, 7]:
  
            [-10]  (Local path: -10 + 9 + 35 = 34. Return: -10 + 35 = 25)
           /     \
         [9]     [20]  (Local path: 20 + 15 + 7 = 42. Return: 20 + 15 = 35)
                /    \
             [15]    [7]  (Leaves return 15 and 7)
  
  Global Maximum Recorded = 42 (Path: 15 -> 20 -> 7).
  ```
- **Dimension 4 (Invariant Preservation Proof - Simple Path Invariant):**
  - *Simple Path Law:* A simple path in a graph cannot visit any vertex more than once and cannot branch into multiple paths.
  - At node $u$, the local path combining `u.Value + leftContrib + rightContrib` represents a path that turns through $u$ (curved path). This path cannot be extended further upward because extending upward from $u$ would create a three-way branch at $u$, violating the definition of a simple path.
  - Therefore, the value returned to the parent must strictly be `u.Value + max(leftContrib, rightContrib)` (a straight upward half-path). This guarantees that every path considered by the algorithm is a valid simple path.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Logic Path | Guarantee |
  | :--- | :--- | :--- |
  | **All Negative Values (`[-3, -5, -2]`)** | `Math.Max(0, child)` clamps contributions to 0 | Global max initialized to `int.MinValue`; selects least negative node (`-2`) |
  | **Leaf Node** | Left and right return 0; local path is `leaf.val` | Correct base contribution |
  | **Single Node Tree** | No children; local path and return value equal root | Returns single value |

---

### 4. Lowest Common Ancestor (LCA) Divide-and-Conquer Search Invariant

```
   LCA RECURSIVE DISPATCH:
   
             [ u ]
            /     \
       Left        Right
     Result        Result
     
   Case 1: Left != null && Right != null  ──► u is the LCA!
   Case 2: Left != null && Right == null  ──► LCA is in Left subtree
   Case 3: Left == null && Right != null  ──► LCA is in Right subtree
   Case 4: u == p || u == q               ──► u is candidate LCA
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Returns the lowest common ancestor of two designated nodes $p$ and $q$ in a binary tree where all values are unique and $p \ne q$.
  - *Complexity:* Time: $\Theta(N)$ worst-case; Auxiliary Space: $\Theta(H)$ recursion stack.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Base Cases:*
     - If `root == null`, return `null`.
     - If `root == p || root == q`, return `root` (found one of the targets).
  2. *Divide Step:*
     - `TreeNode? left = LowestCommonAncestor(root.Left, p, q);`
     - `TreeNode? right = LowestCommonAncestor(root.Right, p, q);`
  3. *Conquer Step:*
     - If `left != null && right != null`: Targets $p$ and $q$ reside in separate subtrees; therefore `root` is their Lowest Common Ancestor. Return `root`.
     - Else: Return `left ?? right;` (propagates non-null candidate upward).
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  LCA of 5 and 1 in Tree:
                [ 3 ]  <-- left=5, right=1 ==> Both non-null ==> 3 is LCA!
               /     \
            [ 5 ]   [ 1 ]
           /     \
         [ 6 ]   [ 2 ]
  ```
- **Dimension 4 (Invariant Preservation Proof):**
  - *Topological Uniqueness Invariant:* In any tree, there exists exactly one unique simple path between any two vertices $p$ and $q$.
  - The Lowest Common Ancestor is the unique node $u$ on this path that has maximum depth.
  - If $p$ and $q$ are in different subtrees of $u$, then $u$ lies on the path between $p$ and $q$, and no descendant of $u$ can contain both $p$ and $q$. Hence $u$ is the unique LCA.
  - If $u = p$ and $q$ is in $u$'s subtree, $u$ is the ancestor of $q$, and thus $p$ is itself the LCA.
  - The divide-and-conquer logic covers all topological possibilities without false positives.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Branch Behavior | Result |
  | :--- | :--- | :--- |
  | **$p$ is Ancestor of $q$** | Base case returns $p$; right subtree returns null | $p$ returned correctly as LCA |
  | **$p$ and $q$ are Siblings** | Left returns $p$, Right returns $q$ | Parent node returns itself |
  | **Target Not in Tree (Variant)** | Returns target found; requires 2-pass counter if existence unverified | Standard contract assumes existence |

---

### 5. Tree Serialization & Token Stream Deserialization State Machine

```
   PREORDER SERIALIZATION & DESERIALIZATION:
   
   Tree:    [ 1 ]
           /     \
        [ 2 ]   [ 3 ]
       /     \
     [#]     [#]
   
   Serialized String: "1,2,#,#,3,#,#"
   
   Deserialization Token Stream:
   Token "1" ──► New Node(1)
     Token "2" ──► Node(1).Left = Node(2)
       Token "#" ──► Node(2).Left = null
       Token "#" ──► Node(2).Right = null
     Token "3" ──► Node(1).Right = Node(3)
       Token "#" ──► Node(3).Left = null
       Token "#" ──► Node(3).Right = null
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Encodes a binary tree into a deterministic flat string token stream and reconstitutes an identical structural copy from the stream.
  - *Complexity:* Time: $\Theta(N)$ for both serialization and deserialization; Auxiliary Space: $\Theta(N)$ for token queue and serialization buffer.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Serialize (`Serialize(TreeNode? root)`):*
     - If `root == null`: append `"#"`, return.
     - Append `root.Value` followed by `","`.
     - Recurse `Serialize(root.Left);`
     - Recurse `Serialize(root.Right);`
  2. *Deserialize (`Deserialize(string data)`):*
     - Split string by delimiter `','` into a `Queue<string> tokens`.
     - Call recursive helper `BuildTree(tokens)`.
     - Helper logic:
       - Dequeue token: `string val = tokens.Dequeue();`
       - If `val == "#"`: return `null`.
       - Create node: `TreeNode node = new TreeNode(int.Parse(val));`
       - `node.Left = BuildTree(tokens);`
       - `node.Right = BuildTree(tokens);`
       - Return `node`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Token Stream Consumption: ["1", "2", "#", "#", "3", "#", "#"]
  
  Step 1: Pop "1" -> Root(1)
  Step 2: Pop "2" -> Root.Left = Node(2)
  Step 3: Pop "#" -> Node(2).Left = null
  Step 4: Pop "#" -> Node(2).Right = null (Node 2 complete!)
  Step 5: Pop "3" -> Root.Right = Node(3)
  Step 6: Pop "#" -> Node(3).Left = null
  Step 7: Pop "#" -> Node(3).Right = null (Node 3 complete!)
  Root(1) complete! Queue empty. Tree isomorphic!
  ```
- **Dimension 4 (Invariant Preservation Proof - Preorder Injectivity):**
  - *Preorder Reconstruction Theorem:* A standard preorder traversal alone is ambiguous because multiple distinct tree topologies can produce identical preorder sequences.
  - However, when null children are explicitly encoded with a unique marker (e.g. `"#"`), the degrees of all nodes are fully specified.
  - By structural induction, every node consumes exactly $1$ token for itself, followed by the complete token sequence for its left subtree, followed by the complete sequence for its right subtree.
  - The mapping between rooted binary trees and null-marked preorder sequences is a strict bijection.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Token Sequence | Output Tree |
  | :--- | :--- | :--- |
  | **Empty Tree** | `"#"` | `null` |
  | **Single Node** | `"1,#,#"` | Single node `TreeNode(1)` |
  | **Skewed Tree** | `"1,2,#,#,#"` | Reconstructs linear branch without cyclic pointers |
