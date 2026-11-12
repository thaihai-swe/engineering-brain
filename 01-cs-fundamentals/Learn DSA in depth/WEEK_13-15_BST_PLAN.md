# 📘 MASTER STUDY PLAN: WEEKS 13–15 — ORDERED TREE STRUCTURES & ADVANCED TREES

> **Goal:** Master ordered hierarchical data structures, binary search tree invariants, self-balancing mechanics (AVL & Red-Black trees), string prefix tries, and interval range aggregation engines (Segment & Fenwick trees).
> **Target Track:** Big Tech Interview Prep (C# / .NET CLR & Systems Architecture)
> **Daily Commitment:** ~90–120 minutes per day (21 Days total: Day 85 to Day 105)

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
   - **Production Systems Design:** Real-world system applications (Database B+ Tree indexes, IP routing tries, compiler symbol tables, game engine spatial indexes).
5. **WHY:**
   - Core motivation: What exact algorithmic or systems bottleneck does this structure eliminate?
   - Complexity derivation: Overcoming $\Omega(N)$ linear scans into $O(\log N)$ search, insert, and range queries.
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

### 🎤 Multi-Topic Synthesis Interview Drills (Week 13–15 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill 1: Heap vs. BST vs. Hash Table
- **Heap (`PriorityQueue<T>`):** Choose when you *only* need the min/max repeatedly. $\Theta(1)$ peek, $\Theta(\log N)$ push/pop. No arbitrary search or ordered traversal. (Signals: *Top-K, streaming median, K-way merge*).
- **BST (`SortedSet<T>` / AVL):** Choose when you need full dynamic order: floor/ceiling, in-order sorted traversal, or range queries $[L, R]$. $\Theta(\log N)$ search/insert/delete. (Signals: *dynamic K-th element, count in range, predecessor/successor*).
- **Hash Table (`Dictionary<K,V>`):** Choose when you need exact key lookup or frequency counting without ordering. Average $\Theta(1)$, worst $\Theta(N)$. (Signals: *Two Sum, frequency map, duplicate detection, LRU cache backing*).

#### Synthesis Drill 5: Segment Tree vs. Fenwick Tree (BIT) vs. Sparse Table
- **Sparse Table:** Static array only (no updates). $O(1)$ range queries via idempotence ($\min, \max, \gcd$). $O(N \log N)$ preprocessing.
- **Fenwick Tree (BIT):** Mutable array with *point updates* and *prefix sum queries* in $O(\log N)$. Minimal memory ($N$ ints), simple lowbit arithmetic (`i & -i`).
- **Segment Tree:** Mutable array with *range updates* and *range queries* of arbitrary associative functions in $O(\log N)$. Uses $4N$ memory; supports lazy propagation for range assignments/adds.

---

## 📐 5W1H Taxonomy: Binary Search Trees & Advanced Trees
- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *BST Invariant:* For every node $u$, all left descendants $< \text{val}(u) <$ all right descendants. In-order traversal yields strictly sorted order.
  - *Balanced Trees (AVL / Red-Black):* Strictly enforce balance invariants via rotation primitives, bounding tree height to $O(\log N)$.
  - *Trie & Range Trees:* Tries store shared string prefixes; Fenwick/Segment Trees store interval aggregations.
  - *Misconception Check:* Checking only direct children (`left.val < node.val < right.val`) is *insufficient* to validate a BST; the range constraint `(min, max)` must propagate downward to all descendants.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Unifies the $O(\log N)$ search capability of sorted arrays with the $O(1)$ pointer-splicing insertions of linked lists.
  - *Algorithmic Purpose:* Enables dynamic sorted sets with predecessor, successor, and range query support (`[L, R]`) that Hash Tables cannot provide.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Dynamic collections requiring continuous order, interval queries, floor/ceiling queries, or auto-complete prefix search.
  - *When to Avoid / Failure Modes:* Simple lookup when sorting is not required (Hash Table is $O(1)$ vs BST $O(\log N)$); unrotated plain BSTs fed with sorted data degenerate to $O(N)$ linear chains.
  - *Signal Words:* "K-th smallest in BST", "range sum query mutable", "words matching prefix", "in-order successor".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* Heap nodes with reference pointers. Used in .NET `SortedDictionary<K,V>` and `SortedSet<T>` (implemented internally as Red-Black trees).
  - *Production Systems:* Database indexes (B+ Trees), IP routing tables (Tries), spell-check engines.
- **5. HOW (Operations, Implementation & Spoken Drill):**
  - *Operations Cost Model:* Search/Insert/Delete: $\Theta(\log N)$ balanced; Range Queries: $\Theta(\log N + K)$.
  - *From-Scratch Implementation:* Single and double tree rotations (LL, RR, LR, RL); 3-case deletion (leaf, one child, two children replaced by successor).
  - *Interview Spoken Drill (20–30s):* *"A BST enforces global ordering between subtrees, enabling $O(\log N)$ search and sorted range scans. I use self-balancing invariants like Red-Black coloring to eliminate degenerate $O(N)$ skewing."*

---

## ⚖️ Architectural Comparison: Hash Table vs. BST vs. Sorted Array vs. Skip List

| Metric | Hash Table (`Dictionary<K,V>`) | Plain BST (`BinarySearchTree<T>`) | Balanced BST (`SortedSet<T>`) | Sorted Array (`List<T>`) | Skip List (`SkipList<T>`) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Search (Average)** | $O(1)$ | $O(\log N)$ | $O(\log N)$ | $O(\log N)$ (Binary Search) | $O(\log N)$ |
| **Search (Worst)** | $O(N)$ (Collisions) | $O(N)$ (Degenerate Skew) | $O(\log N)$ (Strict Invariant)| $O(\log N)$ | $O(N)$ (Pathological) |
| **Insertion** | $O(1)$ amortized | $O(\log N)$ avg / $O(N)$ wst| $O(\log N)$ (With Rotations) | $O(N)$ (Array Shift) | $O(\log N)$ avg |
| **Deletion** | $O(1)$ | $O(\log N)$ avg / $O(N)$ wst| $O(\log N)$ (With Rotations) | $O(N)$ (Array Shift) | $O(\log N)$ avg |
| **Predecessor / Successor**| $O(N)$ (Must scan all) | $O(H)$ | $O(\log N)$ | $O(\log N)$ | $O(\log N)$ |
| **Range Queries `[L, R]`**| $O(N)$ | $O(H + K)$ | $O(\log N + K)$ | $O(\log N + K)$ | $O(\log N + K)$ |
| **Min / Max Element** | $O(N)$ | $O(H)$ (Leftmost/Rightmost) | $O(\log N)$ or $O(1)$ | $O(1)$ (`A[0]`, `A[N-1]`)| $O(1)$ / $O(\log N)$ |
| **Memory Overhead** | High (Bucket array + entries)| Moderate (2 pointers / node) | High (2 pointers + color/h) | Minimal (Contiguous flat) | Moderate (Tower pointers) |
| **Cache Locality** | Poor | Poor (Pointer chasing) | Poor (Pointer chasing) | **Exceptional (L1/L2 prefetch)** | Poor |

---

## 📅 3-Week Detailed Day-by-Day Schedule

---

### 🟢 WEEK 13: Binary Search Tree Architecture, Invariants & Mutations
*Theme: The global ordering contract, range bounding, 3-case deletion, and sorted in-order projections.*

#### Day 85: BST Memory Architecture, Invariant Range Propagation & In-Order Properties
- [x] **Theory:** The BST Invariant: $\forall u \in \text{Left}(v), u.val < v.val < \forall w \in \text{Right}(v), w.val$.
  - Why local parent-child checking is fundamentally flawed.
  - Downward propagation of valid range `(long min, long max)`.
  - In-order traversal strictly produces monotonically increasing sequences.
- [x] **Operations:** Range-bounded DFS validation, in-order predecessor monotonicity check.
- [x] **Core Problems:**
  - [LeetCode 98] Validate Binary Search Tree (Medium) — *range bounding vs in-order state tracking*
  - [LeetCode 230] Kth Smallest Element in a BST (Medium) — *early-exit in-order traversal*
  - [LeetCode 530] Minimum Absolute Difference in BST (Easy) — *in-order adjacent difference*
- [x] **Daily Checkpoint:** Why does validating `node.Left.val < node.val && node.Right.val > node.val` pass for a tree with `Root=10, Left=5, Left.Right=15`, and why does this violate the BST definition?

#### Day 86: BST Search, Insertion & Successor / Predecessor Mechanics
- [x] **Theory:** Search and Insertion invariants:
  - Iterative vs recursive search: why BST search requires strictly $O(1)$ space when done iteratively.
  - In-order Successor: Leftmost node in the right subtree, or the lowest ancestor where the node is in the left subtree.
  - In-order Predecessor: Rightmost node in the left subtree, or lowest ancestor where the node is in the right subtree.
- [x] **Operations:** Pointer walk search, leaf insertion, ancestor traversal for successor.
- [x] **Core Problems:**
  - [LeetCode 700] Search in a Binary Search Tree (Easy) — *logarithmic branch pruning*
  - [LeetCode 701] Insert into a Binary Search Tree (Medium) — *leaf attachment invariant*
  - [LeetCode 285] Inorder Successor in BST (Medium) — *ancestor tracking without parent pointers*
- [x] **Daily Checkpoint:** If node $u$ has no right child, how do we find its in-order successor without parent pointers in $O(H)$ time?

#### Day 87: BST 3-Case Node Deletion & In-Place Structural Rewiring
- [x] **Theory:** The Hibbard Deletion Algorithm:
  - **Case 1 (Leaf):** Simply sever parent's pointer (`return null`).
  - **Case 2 (One Child):** Bypass the deleted node (`return node.left ?? node.right`).
  - **Case 3 (Two Children):** Replace node's value with its in-order successor (or predecessor), then recursively delete the successor from the right subtree.
- [x] **Operations:** 3-case deletion, in-order successor splicing.
- [x] **Core Problems:**
  - [LeetCode 450] Delete Node in a BST (Medium) — *the canonical 3-case structural mutation*
  - [LeetCode 669] Trim a Binary Search Tree (Medium) — *range pruning via child bypassing*
- [x] **Daily Checkpoint:** In Case 3 of BST deletion, why is the in-order successor guaranteed to have at most one child (its right child)?

#### Day 88: BST Construction, Conversion & Range Queries
- [x] **Theory:** Balanced construction from sorted collections:
  - Dividing sorted array at midpoint $\lfloor (L+R)/2 \rfloor$ creates a height-balanced BST ($H = \lceil \log_2 N \rceil$).
  - Range Sum Query in BST: Pruning entire subtrees when range `[low, high]` does not overlap.
- [x] **Operations:** Divide-and-conquer midpoint splitting, range pruning DFS.
- [x] **Core Problems:**
  - [LeetCode 108] Convert Sorted Array to Binary Search Tree (Easy) — *midpoint divide & conquer*
  - [LeetCode 109] Convert Sorted List to Binary Search Tree (Medium) — *slow/fast pointer split vs simulated in-order*
  - [LeetCode 938] Range Sum of BST (Easy) — *sub-tree branch pruning*
- [x] **Daily Checkpoint:** In [LeetCode 109], how does an in-order simulated traversal construct the BST from a linked list in $O(N)$ time instead of $O(N \log N)$?

#### Day 89: Lowest Common Ancestor & Two Sum in BST
- [x] **Theory:** Exploiting the BST ordering invariant for $O(H)$ decision routing:
  - LCA in BST: If both $p, q < \text{curr}$, branch Left. If both $p, q > \text{curr}$, branch Right. The first split node is the LCA!
  - BST Two-Sum: Two-pointer simulation using dual in-order iterators (forward iterator + reverse iterator) in $O(H)$ space.
- [x] **Operations:** BST LCA branch walk, dual BST iterators.
- [x] **Core Problems:**
  - [LeetCode 235] Lowest Common Ancestor of a Binary Search Tree (Medium) — *O(1) space split point*
  - [LeetCode 653] Two Sum IV - Input is a BST (Easy) — *HashSet vs dual in-order iterators*
  - [LeetCode 173] Binary Search Tree Iterator (Medium) — *controlled spine stack traversal in amortized O(1)*
- [x] **Daily Checkpoint:** Why does [LeetCode 235] require only $O(1)$ auxiliary space and $O(H)$ time compared to general binary tree LCA ([LeetCode 236]) which requires full bottom-up DFS?

#### Day 90: Recover BST & Two Swapped Nodes In-Order Traversal
- [x] **Theory:** Detecting structural corruption in BSTs:
  - In an in-order sequence of a BST, exactly two nodes were swapped.
  - Case 1 (Adjacent swap): Exactly one inversion $A[i] > A[i+1]$.
  - Case 2 (Non-adjacent swap): Exactly two inversions $A[i] > A[i+1]$ and $A[j] > A[j+1]$. The swapped nodes are $A[i]$ and $A[j+1]$!
- [x] **Operations:** In-order predecessor inversion tracking, Morris traversal integration for $O(1)$ space recovery.
- [x] **Core Problems:**
  - [LeetCode 99] Recover Binary Search Tree (Medium) — *two-inversion identification with Morris traversal*
  - [LeetCode 1382] Balance a Binary Search Tree (Medium) — *inorder flattening + median rebuild*
- [x] **Daily Checkpoint:** In an in-order traversal with two swapped nodes, why is the first swapped node the larger of the first inversion, but the second swapped node the smaller of the second inversion?

#### Day 91: Week 13 Timed Synthesis & BST Operations Drill
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Simulation (60 mins):** Solve 2 canonical BST problems under interview conditions:
  - [LeetCode 538 / 1038] Convert BST to Greater Tree (Medium) — *reverse in-order traversal (Right-Root-Left)*
  - [LeetCode 270 / 272] Closest Binary Search Tree Value I & II (Medium/Hard) — *binary search pruning + k-nearest priority queue*
- [x] **Review & Retrospective:** Audit BST invariant proofs, in-order iterator mechanics, and 3-case deletion boundaries.

---

### 🟢 WEEK 14: Self-Balancing Trees (AVL, Red-Black) & Trie Architecture
*Theme: Rotation mechanics, balance invariants, worst-case height guarantees, and prefix string tries.*

#### Day 92: Self-Balancing Tree Mechanics & From-Scratch AVL Tree
- [x] **Theory:** Height-balancing invariants:
  - Balance Factor $BF(u) = \text{height}(\text{left}) - \text{height}(\text{right}) \in \{-1, 0, +1\}$.
  - The 4 Rotation Cases:
    - **LL Case:** Single Right Rotation (`RotateRight`).
    - **RR Case:** Single Left Rotation (`RotateLeft`).
    - **LR Case:** Double Rotation (`RotateLeft` on child, then `RotateRight` on parent).
    - **RL Case:** Double Rotation (`RotateRight` on child, then `RotateLeft` on parent).
- [x] **From-Scratch Implementation:** Production-grade `AVLTree<T>` in C# with self-balancing `Insert` and `Delete`.
- [x] **Daily Checkpoint:** Prove why an AVL tree with height $H$ has at least $F_{H+2} - 1$ nodes (where $F$ is the Fibonacci sequence), guaranteeing $H \le 1.44 \log_2 N$.

#### Day 93: Red-Black Tree Architecture & Systems Memory Layout
- [x] **Theory:** The 5 Red-Black Invariants:
  1. Every node is either Red or Black.
  2. The root is Black.
  3. Every leaf (`null` sentinel) is Black.
  4. If a node is Red, both its children must be Black (no adjacent Red nodes).
  5. Every path from a node to any of its descendant null leaves contains the same number of Black nodes (**Black-Height Invariant**).
- [x] **Operations:** Color flipping, parent/uncle inspection, restructuring rotations.
- [x] **Systems Architecture:** Why .NET `SortedDictionary<K,V>` and `SortedSet<T>`, Java `TreeMap`, and the Linux kernel Completely Fair Scheduler (CFS) choose Red-Black Trees over AVL Trees.
- [x] **Daily Checkpoint:** Why do Red-Black trees require at most 2 rotations on insertion and 3 rotations on deletion, making them superior to AVL trees for write-intensive workloads?

#### Day 94: Trie (Prefix Tree) Architecture & From-Scratch Implementation
- [x] **Theory:** Digital search trees on strings:
  - Structure: Root is empty; each edge represents a character; nodes contain child pointers and an `IsEnd` terminal flag.
  - Memory trade-off: Fixed `TrieNode[26]` array ($O(1)$ access, high memory) vs dynamic `Dictionary<char, TrieNode>` ($O(1)$ average, low memory for sparse alphabets).
- [x] **From-Scratch Implementation:** Complete `Trie` class in C# with `Insert(word)`, `Search(word)`, and `StartsWith(prefix)`.
- [x] **Core Problems:**
  - [LeetCode 208] Implement Trie (Prefix Tree) (Medium) — *from-scratch implementation*
- [x] **Daily Checkpoint:** For an alphabet of 26 lowercase English letters and $N$ words of average length $L$, compare the memory footprint of storing strings in a `HashSet<string>` vs a `Trie`.

#### Day 95: Trie Prefix Search, Wildcard Matching & Auto-Complete
- [x] **Theory:** Prefix queries and backtracking search:
  - Wildcard query (`.` matches any character): Branching into all non-null children.
  - Auto-complete ranking: Storing top-K frequency suggestions inside Trie nodes.
- [x] **Operations:** DFS backtracking over Trie branches, prefix collection.
- [x] **Core Problems:**
  - [LeetCode 211] Design Add and Search Words Data Structure (Medium) — *wildcard dot DFS*
  - [LeetCode 677] Map Sum Pairs (Medium) — *prefix score summation*
- [x] **Daily Checkpoint:** In [LeetCode 211], what is the worst-case time complexity of searching a word of length $M$ consisting entirely of dots `.....` in a Trie with branching factor 26?

#### Day 96: Word Search II & Trie-Pruned 2D Grid Backtracking
- [x] **Theory:** Backtracking acceleration via Prefix Tree:
  - Searching for multiple dictionary words in a $M \times N$ character board.
  - Brute force: Running DFS from every cell for every word ($O(W \cdot M \cdot N \cdot 4^L)$).
  - Trie optimization: Traverse the board once, advancing simultaneously along the Trie ($O(M \cdot N \cdot 4^L)$).
  - **Pruning Optimization:** Pruning leaf nodes from the Trie as words are found to prevent redundant searches.
- [x] **Core Problems:**
  - [LeetCode 212] Word Search II (Hard) — *the gold standard Trie + Grid Backtracking problem*
- [x] **Daily Checkpoint:** In [LeetCode 212], why is dynamically removing matched words from the Trie (leaf pruning) critical to avoiding Time Limit Exceeded (TLE) on large boards?

#### Day 97: Maximum XOR Pair in Array & Bitwise Binary Trie
- [x] **Theory:** Bitwise Tries for integer optimization:
  - Every 32-bit integer is represented as a 32-level binary string of bits (`0` or `1`).
  - Greedily maximizing XOR: At bit position $i$, if current number has bit $b$, prefer branching to opposite bit $1 - b$ in the Trie!
- [x] **Operations:** Bitwise insertion, greedy opposite-branch descent.
- [x] **Core Problems:**
  - [LeetCode 421] Maximum XOR of Two Numbers in an Array (Medium) — *32-level bitwise Trie*
  - [LeetCode 1707] Maximum XOR With an Element From Array (Hard) — *offline query sorting + monotonic Trie insertion*
- [x] **Daily Checkpoint:** Why does a 32-bit binary Trie allow finding the maximum XOR pair among $N$ integers in $O(32 \cdot N) = O(N)$ time instead of $O(N^2)$?

#### Day 98: Week 14 Timed Synthesis & Advanced Trie Drill
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Simulation (60 mins):** Solve 2 advanced Trie / Balanced Tree problems:
  - [LeetCode 648] Replace Words (Medium) — *shortest root prefix replacement*
  - [LeetCode 336] Palindrome Pairs (Hard) — *Trie + Palindrome suffix inspection*
- [x] **Review & Retrospective:** Master Trie memory optimization techniques, string interning, and bitwise Trie patterns.

---

### 🟢 WEEK 15: Range Aggregation Trees (Segment Tree, Fenwick) & Advanced Trees
*Theme: Interval updates, prefix aggregations, augmented trees, and persistent functional data structures.*

#### Day 99: Fenwick Tree (Binary Indexed Tree / BIT) from Scratch
- [x] **Theory:** The Lowbit Arithmetic discovery:
  - Lowbit formula: `lowbit(i) = i & (-i)`.
  - Array representation: 1-indexed array of length $N+1$.
  - Invariant: `tree[i]` stores the sum of elements in interval $(i - \text{lowbit}(i), i]$.
  - Operations:
    - `Update(i, delta)`: Ascend to parents by adding lowbit: `i += (i & -i)`.
    - `Query(i)`: Descend to prefix by subtracting lowbit: `i -= (i & -i)`.
- [x] **From-Scratch Implementation:** Production-grade `FenwickTree` in C# with point update and range query.
- [x] **Core Problems:**
  - [LeetCode 307] Range Sum Query - Mutable (Medium) — *point update, prefix sum range query*
- [x] **Daily Checkpoint:** Why does two's complement arithmetic `i & (-i)` isolate the lowest set bit in an integer? Prove using binary bit representations.

#### Day 100: Segment Tree Architecture & From-Scratch Array Implementation
- [x] **Theory:** Full binary interval decomposition:
  - Structure: Root represents interval $[0, N-1]$; children represent $[L, M]$ and $[M+1, R]$.
  - Array backing: Sized to $4N$ elements. Child formulas: $2p+1$ (left), $2p+2$ (right).
  - Point Update: $O(\log N)$ updates leaf and recalculates ancestors bottom-up.
  - Range Query: $O(\log N)$ decomposes query $[qL, qR]$ into at most $O(\log N)$ canonical tree segments.
- [x] **From-Scratch Implementation:** Production `SegmentTree` in C# supporting generic associative aggregations (Sum, Min, Max, GCD).
- [x] **Daily Checkpoint:** Why does an array-backed Segment Tree for an array of size $N$ require up to $4N$ elements rather than $2N$? (Prove using tree height $\lceil \log_2 N \rceil$).

#### Day 101: Segment Tree Lazy Propagation: Range Updates in $O(\log N)$
- [x] **Theory:** Deferring interval updates:
  - Without lazy propagation, updating range $[L, R]$ requires visiting all leaves $\implies O(N)$.
  - **Lazy Tag Invariant:** When a tree segment is completely covered by query $[qL, qR]$, update the node's value, store pending update in `lazy[node]`, and return immediately.
  - **PushDown Primitive:** Before descending into children, propagate pending lazy values downward one level.
- [x] **Operations:** Range add update, range query with lazy pushdown.
- [x] **Core Problems:**
  - Range update + range sum query template implementation and verification.
- [x] **Daily Checkpoint:** What happens if `PushDown` is omitted before recursing into child nodes during a Segment Tree range query?

#### Day 102: Interval Trees & Augmented BSTs for Interval Overlap
- [x] **Theory:** Augmenting BST nodes with subtree metadata:
  - Node stores an interval $[low, high]$, keyed by $low$.
  - **Augmentation:** Each node stores $maxEndpoint = \max(high, \text{left}.maxEndpoint, \text{right}.maxEndpoint)$.
  - **Interval Search Query:** Does there exist an interval overlapping $[qLow, qHigh]$?
    - If current node overlaps, return true.
    - If `left != null && left.maxEndpoint >= qLow`, overlap is guaranteed to be found in left subtree!
    - Otherwise, recurse to right subtree.
- [x] **Core Problems:**
  - [LeetCode 252 / 253] Meeting Rooms I & II (Medium) — *interval scheduling*
  - [LeetCode 56] Merge Intervals (Medium) — *structural interval merging*
- [x] **Daily Checkpoint:** In an Interval Tree, prove why we can safely ignore the left subtree if `left.maxEndpoint < qLow`.

#### Day 103: Order-Statistic Tree (Rank Tree) & Advanced Invariants
- [x] **Theory:** Augmenting BST nodes with `subtreeSize`:
  - Invariant: $node.subtreeSize = 1 + left.subtreeSize + right.subtreeSize$.
  - Operations in $O(\log N)$:
    - `Select(k)`: Find the $k$-th smallest element in the tree.
    - `Rank(x)`: Find the position of element $x$ in sorted order.
- [x] **Core Problems:**
  - [LeetCode 315] Count of Smaller Numbers After Self (Hard) — *Fenwick / Order-Statistic Tree*
- [x] **Daily Checkpoint:** Why does C#'s native `SortedSet<T>` fail to support `Select(k)` and `Rank(x)` in $O(\log N)$ time, and how does node size augmentation resolve this?

#### Day 104: Persistent Data Structures & Tree Dynamic Programming
- [x] **Theory:** Immutability and path copying:
  - **Path Copying:** When inserting or mutating a node in a persistent BST, copy only the $O(\log N)$ nodes along the path from root to target; share all other subtrees unmodified!
  - Creates a new root representing version $t$, while previous version $t-1$ remains intact.
  - **Tree DP:** Bottom-up state aggregation on trees.
- [x] **Core Problems:**
  - [LeetCode 337] House Robber III (Medium) — *tree DP: (rob, skip) state tuple*
- [x] **Daily Checkpoint:** In a persistent binary search tree of $N$ nodes, how much auxiliary heap memory is allocated per insertion, and how does Git use this principle for tree commits?

#### Day 105: Phase 4 Milestone Assessment & Big Tech Mock Interview Simulation
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Full Mock Interview Simulation (90 mins total):**
  - **Problem 1 (BST Mutation & Invariants, 45 min):** [LeetCode 450] Delete Node in a BST (Medium/Hard)
  - **Problem 2 (Advanced Prefix Tree / Backtracking, 45 min):** [LeetCode 212] Word Search II (Hard)
- [x] **Phase 4 Comprehensive Retrospective:**
  - Audit personal error log from Days 85–105.
  - Verify complete mastery of BST invariants, self-balancing mechanics, Trie prefix trees, and Segment/Fenwick range aggregators.

---

## 🛠️ Canonical C# Production Templates

### Template 1: Range-Bounded BST Invariant Validation
```csharp
public static bool IsValidBst(TreeNode? root, long min = long.MinValue, long max = long.MaxValue)
{
    if (root == null) return true;
    if (root.val <= min || root.val >= max) return false;

    return IsValidBst(root.left, min, root.val) && 
           IsValidBst(root.right, root.val, max);
}
```

### Template 2: Binary Search Tree In-Order Spine Iterator
```csharp
public class BstIterator
{
    private readonly Stack<TreeNode> _stack = new Stack<TreeNode>();

    public BstIterator(TreeNode? root) => PushLeftSpine(root);

    public bool HasNext() => _stack.Count > 0;

    public int Next()
    {
        TreeNode node = _stack.Pop();
        PushLeftSpine(node.right);
        return node.val;
    }

    private void PushLeftSpine(TreeNode? node)
    {
        while (node != null)
        {
            _stack.Push(node);
            node = node.left;
        }
    }
}
```

### Template 3: Fenwick Tree (Binary Indexed Tree)
```csharp
public class FenwickTree
{
    private readonly int[] _tree;

    public FenwickTree(int size) => _tree = new int[size + 1];

    public void Update(int i, int delta)
    {
        for (; i < _tree.Length; i += i & -i)
            _tree[i] += delta;
    }

    public int Query(int i)
    {
        int sum = 0;
        for (; i > 0; i -= i & -i)
            sum += _tree[i];
        return sum;
    }

    public int RangeQuery(int l, int r) => Query(r) - Query(l - 1);
}
```

---

## ⚙️ Core Operations & Internal Logic Deep-Dive: Ordered Hierarchies, Self-Balancing & Range Trees

To master ordered dynamic sets, balanced search trees, and interval engines beyond basic templates, operations are codified across the **5-Dimension Operational Standard**:

### 1. BST 3-Case Hibbard Deletion (`Delete(T key)`)

```
   DELETE TARGET [20] (Case 3: Two Children)
           [ 50 ]                                [ 50 ]
          /      \                              /      \
       [ 20 ]    [ 70 ]                      [ 25 ]    [ 70 ]  <-- Overwritten by successor!
      /      \               ====>          /      \
   [ 10 ]    [ 30 ]                      [ 10 ]    [ 30 ]
            /                                     /
         [ 25 ] (Successor S)                  [ null ] (S spliced out cleanly via Case 1)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Removes node containing `key` while preserving the global BST ordering property $\forall u \in \text{Left} < \text{node} < \forall v \in \text{Right}$.
  - *Complexity:* Time: $\Theta(H)$ where $H$ is tree height ($\log N \le H \le N$); Auxiliary Space: $\Theta(H)$ recursive or $\Theta(1)$ iterative.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Binary Search Navigation:* Recurse left if `key < curr.Value`, right if `key > curr.Value`.
  2. *Match Found (`curr.Value == key`):*
     - **Case 1 (Leaf Node):** `curr.Left == null && curr.Right == null` $\implies$ return `null`.
     - **Case 2 (Single Child):** Return `curr.Left ?? curr.Right` (bypasses current node directly to child).
     - **Case 3 (Two Children):**
       - Find in-order successor $S$: leftmost node in right subtree (`curr.Right`).
       - Copy value: `curr.Value = S.Value;`.
       - Delete successor from right subtree: `curr.Right = Delete(curr.Right, S.Value);` (guaranteed to hit Case 1 or Case 2 because minimum node has no left child!).
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Step 1: Identify target node [20]. Both children exist (Left: [10], Right: [30]).
  Step 2: Walk right child [30], then leftmost branch -> Successor S is [25].
  Step 3: Overwrite target value: [20] becomes [25].
  Step 4: Recurse into right subtree to delete [25]. Since [25] is a leaf, parent [30].Left = null.
  Structural invariant intact without re-linking 10 and 30!
  ```
- **Dimension 4 (Invariant Preservation Proof - Successor Left-Nullity):**
  - *Successor Minimality Lemma:* Let $S$ be the in-order successor of $u$, defined as $\min(\text{Right}(u))$.
  - If $S.\text{Left} \ne \text{null}$, then $S.\text{Left}.\text{Value} < S.\text{Value}$, contradicting the assumption that $S$ was minimal in $\text{Right}(u)$.
  - Therefore, $S.\text{Left}$ is identically null. Deleting $S$ can never trigger Case 3.
  - Furthermore, since $S \in \text{Right}(u)$, $S > \forall x \in \text{Left}(u)$. And since $S$ is the minimum in $\text{Right}(u)$, $S < \forall y \in (\text{Right}(u) \setminus \{S\})$.
  - Replacing $u$'s value with $S$'s value strictly preserves the global BST ordering property.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Case | Operational Mechanics | Correctness Guarantee |
  | :--- | :--- | :--- |
  | **Deleting Root** | Root reference updated and returned | Preserves whole tree rooted at successor |
  | **Successor is Immediate Right Child** | `curr.Right.Left == null` | `curr.Right` adopts its own right subtree |
  | **Key Not in Tree** | Hits `null` leaf without mutation | Returns unmodified root cleanly |

---

### 2. AVL Self-Balancing 4-Rotation Primitives

```
   RIGHT ROTATION (LL VIOLATION): BalanceFactor(Y) = +2, BalanceFactor(X) = +1
          [ Y ] (BF=+2)                     [ X ] (BF=0)
         /     \                           /     \
      [ X ]    [ C ]       ====>        [ A ]    [ Y ] (BF=0)
     /     \                                    /     \
   [ A ]   [ B ]                              [ B ]   [ C ]
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Restores the AVL height-balance invariant $|h(\text{Left}) - h(\text{Right})| \le 1$ at every node following an insertion or deletion.
  - *Complexity:* Strictly $\Theta(1)$ pointer rewires per rotation; Insertion requires $\le 2$ rotations total; Deletion requires $\le O(\log N)$ rotations along ancestor spine.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Balance Factor Definition:* $BF(u) = \text{Height}(u.\text{Left}) - \text{Height}(u.\text{Right})$.
  2. *Violation Branching:*
     - **LL Case ($BF > 1 \land BF(\text{Left}) \ge 0$):** Single Right Rotation on $u$.
     - **RR Case ($BF < -1 \land BF(\text{Right}) \le 0$):** Single Left Rotation on $u$.
     - **LR Case ($BF > 1 \land BF(\text{Left}) < 0$):** Left Rotate $u.\text{Left}$, then Right Rotate $u$.
     - **RL Case ($BF < -1 \land BF(\text{Right}) > 0$):** Right Rotate $u.\text{Right}$, then Left Rotate $u$.
  3. *Right Rotation Pointer Logic (`RotateRight(Y)`):*
     - `X = Y.Left; B = X.Right;`
     - `X.Right = Y; Y.Left = B;`
     - `Y.Height = 1 + Math.Max(H(Y.Left), H(Y.Right));`
     - `X.Height = 1 + Math.Max(H(X.Left), H(X.Right));`
     - Return `X` (new subtree root).
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Double Rotation LR Trace:
         [ 30 ] (BF=+2)                 [ 30 ] (BF=+2)                [ 20 ] (BF=0)
        /                              /                             /      \
     [ 10 ] (BF=-1)    ──Left Rot──► [ 20 ]          ──Right Rot──►[ 10 ]    [ 30 ]
        \                            /
        [ 20 ]                    [ 10 ]
  ```
- **Dimension 4 (Invariant Preservation Proof - In-Order Invariance):**
  - In original LL tree: in-order sequence is $(A, X, B, Y, C)$.
  - In rotated tree: in-order sequence is $(A, X, B, Y, C)$.
  - Because the in-order projection is strictly identical, the binary search tree property is preserved 100%.
  - *Height Reduction:* The height of the rotated subtree decreases by 1, absorbing the inserted node and terminating height propagation.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Mechanics | Guarantee |
  | :--- | :--- | :--- |
  | **Subtree $B$ is Null** | `Y.Left = null` cleanly | No null reference errors |
  | **Balanced Subtree ($|BF| \le 1$)** | No rotation invoked | $O(1)$ verification |
  | **Cascade during Deletion** | Rotations can propagate up to root | Bounds total cost strictly to $O(\log N)$ |

---

### 3. Red-Black Tree Insertion Uncle Cases

```
   UNCLE IS RED: CASE 1 (COLOR FLIP)
          [ G (B) ]                             [ G (R) ] <-- Push red upward
         /         \                           /         \
      [ P (R) ]   [ U (R) ]     ====>       [ P (B) ]   [ U (B) ]
        /                                     /
     [ Z (R) ]                             [ Z (R) ]
   (Black-height along all leaf paths remains strictly identical!)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Inserts key as RED node, repairing double-red violations while maintaining identical Black-Height along all root-to-leaf paths.
  - *Complexity:* Time: $O(\log N)$ color updates and at most 2 structural rotations; Space: $O(1)$.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  - Let $Z$ be inserted node (RED), $P$ be parent (RED), $G$ be grandparent (BLACK), $U$ be uncle.
  - **Case 1 (Uncle $U$ is RED):**
    - Recolor $P \to \text{BLACK}$, $U \to \text{BLACK}$, $G \to \text{RED}$.
    - Advance pointer $Z = G$; re-evaluate invariant up the tree.
  - **Case 2 (Uncle $U$ is BLACK, Zig-Zag / Triangle):**
    - Rotate $P$ in direction opposite to $Z$ (converts triangle to line).
    - Set $Z = P$; fall through into Case 3.
  - **Case 3 (Uncle $U$ is BLACK, Straight Line):**
    - Recolor $P \to \text{BLACK}$, $G \to \text{RED}$.
    - Rotate $G$ away from $P$.
    - Subtree is now balanced with black root; terminate!
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Case 2 to Case 3 Progression (Zig-Zag to Line to Balanced):
       [ G (B) ]                     [ G (B) ]                     [ P (B) ]
      /         \                   /         \                   /         \
   [ P (R) ]   [ U (B) ]   ──►   [ Z (R) ]   [ U (B) ]   ──►   [ Z (R) ]   [ G (R) ]
      \                          /                                            \
     [ Z (R) ]                [ P (R) ]                                      [ U (B) ]
    (Zig-Zag)                  (Straight Line)                    (Fully Balanced!)
  ```
- **Dimension 4 (Invariant Preservation Proof - Black-Height Preservation):**
  - In Case 1: Grandparent $G$ turns RED ($-1$ black) while children $P$ and $U$ turn BLACK ($+1$ black). Any path through $G$ experiences net $\Delta\text{BH} = 0$.
  - In Case 3: Parent $P$ becomes BLACK and ascends to the root of the local subtree. Both paths (through $Z$ and through $G/U$) retain exactly the same number of black nodes as prior to insertion.
  - Height bounded by $2 \log_2(N + 1)$.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Mutation | Invariant Guarantee |
  | :--- | :--- | :--- |
  | **$G$ is Root** | Root recolored to BLACK unconditionally | Increases Black-Height by 1 uniformly |
  | **Uncle is Null** | Null nodes are BLACK by definition | Treated as Case 2 / Case 3 |

---

### 4. Trie Prefix Pruning & Backtracking Deletion

```
   TRIE DELETION: Remove "tea" while Preserving "ted" and "team"
   
            (root)
              │ 't'
             (t)
              │ 'e'
             (e)
            /   \ 'a'
      'd'  /     (a) [IsEnd=true] ──► Toggle IsEnd = false!
         (d)       \ 'm'              Has child 'm', so node (a) CANNOT be pruned!
                     (m) [IsEnd=true]
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Inserts, searches, and deletes string keys in $O(L)$ time where $L$ is key length; prunes dead nodes bottom-up without corrupting shared prefixes.
  - *Complexity:* Time: $\Theta(L)$; Space: $O(L)$ recursion call stack during deletion.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Prefix Navigation:* Recurse downward index-by-index: `bool shouldPrune = Delete(child, word, depth + 1)`.
  2. *At Target Word End (`depth == word.Length`):*
     - If `!node.IsEndOfWord`, word does not exist $\implies$ return false.
     - Set `node.IsEndOfWord = false`.
     - Return `node.HasNoChildren()` (if true, caller can prune this node).
  3. *Unwinding Bottom-Up:*
     - If child returned true: delete child reference from dictionary/array.
     - Return `!node.IsEndOfWord && node.HasNoChildren()`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Delete "cat" from Trie containing "cat" and "cap":
  Step 1: Descend: root -> 'c' -> 'a' -> 't' (IsEnd=true).
  Step 2: Unmark: 't'.IsEnd = false. Node 't' has 0 children -> Prune 't'!
  Step 3: Unwind to 'a': 'a' still has child 'p' -> Stop pruning!
  Result: "cap" remains intact; orphaned node 't' reclaimed.
  ```
- **Dimension 4 (Invariant Preservation Proof - Shared Prefix Invariant):**
  - A node $u$ is deleted if and only if two conditions are met:
    1. $u.\text{IsEndOfWord} == \text{false}$ (no registered word terminates at $u$).
    2. $\forall c, u.\text{Children}[c] == \text{null}$ ($u$ is not a prefix for any other registered word).
  - Therefore, deletion never removes any node that belongs to an active word path.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Operational Logic | Result |
  | :--- | :--- | :--- |
  | **Word is Prefix of Another ("car" vs "cards")** | Unsets `IsEnd` on 'r'; does not prune 'r' | "cards" completely unharmed |
  | **Another Word is Prefix of Word ("cards" vs "car")** | Prunes 's' then 'd'; halts at 'r' because `r.IsEnd == true` | "car" completely unharmed |

---

### 5. Fenwick Tree (BIT) Lowbit Navigation Paths

```
   POINT UPDATE (i += i & -i): Ascend Ancestor Intervals
   i = 3 (0011): Add to tree[3] (covers [3..3])
   3 + (3 & -3) = 3 + 1 = 4 (0100): Add to tree[4] (covers [1..4])
   4 + (4 & -4) = 4 + 4 = 8 (1000): Add to tree[8] (covers [1..8])
   
   PREFIX QUERY (i -= i & -i): Descend Dyadic Partitions
   i = 7 (0111): Sum tree[7] (covers [7..7])
   7 - (7 & -7) = 7 - 1 = 6 (0110): Sum tree[6] (covers [5..6])
   6 - (6 & -6) = 6 - 2 = 4 (0100): Sum tree[4] (covers [1..4])
   4 - (4 & -4) = 4 - 4 = 0: Halt! Total Sum([1..7]) in 3 steps!
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Maintains cumulative frequencies over a 1-indexed array, supporting point updates and prefix sum queries in logarithmic time.
  - *Complexity:* Time: $O(\log N)$ for `Update` and `Query`; Space: strictly $\Theta(N)$ flat array.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Lowbit Macro:* `lowbit(x) = x & (-x)` (isolates lowest set bit via two's complement).
  2. *Point Update (`Add(int i, int delta)`):*
     - While $i \le N$: `tree[i] += delta; i += (i & -i);`.
  3. *Prefix Query (`Query(int i)`):*
     - `int sum = 0; while (i > 0) { sum += tree[i]; i -= (i & -i); } return sum;`.
  4. *Range Query (`RangeQuery(L, R)`):* `Query(R) - Query(L - 1)`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Binary Tree of Intervals Implicit in Flat Array:
  tree[8] : [1................................................8]
  tree[4] : [1..............4]
  tree[2] : [1......2]          tree[6] : [5......6]
  tree[1] : [1]  tree[3] : [3]  tree[5] : [5]  tree[7] : [7]
  ```
- **Dimension 4 (Invariant Preservation Proof - Dyadic Decomposition):**
  - Every positive integer $i$ has a unique representation as a sum of powers of 2.
  - Subtracting $i \ \& \ (-i)$ clears the least significant set bit, decomposing $[1 \dots i]$ into disjoint intervals of the form $(i - 2^k, i]$.
  - Since bits are peeled off one by one, the number of steps is at most $\text{popcount}(i) \le \lfloor \log_2 N \rfloor + 1$.
  - Disjointness guarantees zero double-counting; exhaustive bit stripping guarantees 100% coverage.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Scenario | Behavior | Guarantee |
  | :--- | :--- | :--- |
  | **Index 0 Query** | Loop terminates immediately ($0 > 0$ false) | Returns 0 |
  | **Index 0 Update** | $0 \ \& \ (-0) == 0 \implies$ infinite loop | Strictly forbidden; must use 1-based indexing |

---

### 6. Segment Tree Canonical Cover & Lazy Propagation

```
   CANONICAL COVER DECOMPOSITION FOR QUERY [2..5] ON ROOT [0..7]:
   
                [0..7] (Partial overlap -> PushDown & Split)
               /      \
           [0..3]     [4..7] (Both partial -> Split)
          /      \   /      \
       [0..1]  [2..3] [4..5] [6..7]
       (Disj)  (CANON) (CANON) (Disj)
   
   Result = Merge(tree[node_2..3], tree[node_4..5])  (Exactly 2 nodes visited at depth 2!)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Supports associative range queries (Sum, Min, Max, GCD) and range updates $[L, R] += \Delta$ in logarithmic time.
  - *Complexity:* Query: $O(\log N)$; Range Update with Lazy: $O(\log N)$; Space: $\Theta(4N)$ flat array.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Query Function (`Query(node, l, r, ql, qr)`):*
     - If $ql \le l \land r \le qr$: return `tree[node]` (Canonical Cover).
     - If $r < ql \lor l > qr$: return identity (e.g. 0).
     - `PushDown(node, l, r);`
     - `int mid = l + (r - l) / 2;`
     - Return `Query(2*node, l, mid, ql, qr) + Query(2*node+1, mid+1, r, ql, qr)`.
  2. *Lazy Propagation (`PushDown(node, l, r)`):*
     - If `lazy[node] != 0`:
       - `lazy[left] += lazy[node]; lazy[right] += lazy[node];`
       - `tree[left] += lazy[node] * leftLen;`
       - `tree[right] += lazy[node] * rightLen;`
       - `lazy[node] = 0;`
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Lazy Tag Propagation:
  Update [0..3] += 5 on node [0..3]:
  tree[node] += 5 * 4 = +20.
  lazy[node] += 5. (Children NOT updated yet - deferred!)
  
  Subsequent Query on [0..1]:
  PushDown executes:
  tree[left] += 5 * 2 = +10, lazy[left] += 5.
  tree[right] += 5 * 2 = +10, lazy[right] += 5.
  lazy[parent] = 0. Children now valid!
  ```
- **Dimension 4 (Invariant Preservation Proof - At-Most-4 Nodes Per Level):**
  - *Theorem:* At each depth level of the Segment Tree, a range query $[ql, qr]$ visits at most 4 nodes.
  - *Proof:* A node is split into children only if its range partially overlaps $[ql, qr]$. Partial overlap can only occur at the left boundary $ql$ and the right boundary $qr$. At most 2 nodes can contain the boundaries. The nodes between them are completely covered (canonical covers) and do not recurse.
  - Thus, at most $2 \times 2 = 4$ nodes are explored per level. Total visited nodes $\le 4 \log_2 N = O(\log N)$.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Flow | Result |
  | :--- | :--- | :--- |
  | **Point Range ($ql == qr$)** | Reaches leaf node directly | Single leaf updated in $O(\log N)$ |
  | **Whole Array Update** | Root is canonical cover; updates root and sets `lazy[1]` | $O(1)$ immediate return |

---

### 7. Interval Tree & Order-Statistic Tree (OST) Invariant Rebalancing

```
   ORDER-STATISTIC TREE: Select(k) by Comparing with Left Subtree Size
   
             [ 20 (size=7) ]           k = 5 (Find 5th smallest element)
            /               \
     [ 10 (size=3) ]    [ 30 (size=3) ]
     
     leftSize = node.Left.size = 3
     Rank of node 20 = leftSize + 1 = 4
     Since k (5) > 4: Search Right Subtree with new k' = k - 4 = 1!
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Augments balanced BST with `size` or `maxHigh` fields to support $O(\log N)$ dynamic rank queries (`Select(k)`, `Rank(x)`) and interval overlap detection.
  - *Complexity:* Query: $\Theta(\log N)$; Insert/Delete: $\Theta(\log N)$ including augmentation recalculation during rotations.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *`Select(k)` Logic:*
     - Let $L = \text{node.Left} == \text{null} \ ? \ 0 : \text{node.Left.Size}$.
     - If $k == L + 1$: return `node.Value` (Current node is the $k$-th element).
     - If $k \le L$: recurse `Select(node.Left, k)`.
     - Else: recurse `Select(node.Right, k - (L + 1))`.
  2. *Rotation Maintenance Invariant:*
     - On rotation, sizes are recalculated bottom-up:
       `node.Size = 1 + Size(node.Left) + Size(node.Right);`
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Size Recalculation on Right Rotation:
         [ Y (size=5) ]                       [ X (size=5) ]
        /              \                     /              \
     [ X (size=3) ]    [ C (size=1) ]  ──► [ A (sz=1) ]  [ Y (size=3) ]
    /              \                                     /            \
  [ A (sz=1) ]    [ B (sz=1) ]                         [ B (sz=1) ]  [ C (sz=1) ]
  
  Recalculation order: First Y (new child), then X (new parent).
  ```
- **Dimension 4 (Invariant Preservation Proof):**
  - In a BST, all nodes in the left subtree precede the current node in in-order sequence.
  - Therefore, exactly $L$ elements in the tree are strictly smaller than `node.Value`.
  - The current node has absolute 1-based rank $L + 1$.
  - If $k > L + 1$, subtracting $L + 1$ exactly accounts for all elements skipped (left subtree plus current node), making the problem strictly invariant across subtrees.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Branch | Outcome |
  | :--- | :--- | :--- |
  | **$k = 1$ (Minimum Element)** | Recurses left until $L = 0$; returns leftmost leaf | Returns minimum in $O(\log N)$ |
  | **$k = N$ (Maximum Element)** | Recurses right until $k = L + 1$ | Returns maximum in $O(\log N)$ |
  | **$k > N$ or $k < 1$** | Out-of-range guard | Throws `ArgumentOutOfRangeException` |

---

### Phase 4 Master Checklist
- [ ] Week 13: Binary Search Tree Architecture, Invariants & Mutations (Days 85–91)
- [ ] Week 14: Self-Balancing Trees (AVL, Red-Black) & Trie Architecture (Days 92–98)
- [ ] Week 15: Range Aggregation Trees (Segment Tree, Fenwick) & Advanced Trees (Days 99–105)
