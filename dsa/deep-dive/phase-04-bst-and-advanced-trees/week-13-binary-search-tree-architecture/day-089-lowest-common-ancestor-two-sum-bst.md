---
title: "Week 13 — Day 89: Lowest Common Ancestor & Two Sum in BST"
---

# Week 13 — Day 89: Lowest Common Ancestor & Two Sum in BST

Welcome to **Day 89 of your DSA Mastery Journey**!

Yesterday in [Day 88](day-088-bst-construction-conversion-range-queries.md), we mastered balanced BST construction from sorted arrays and linked lists via median partitioning and simulated in-order traversal.

Today, we exploit the global BST ordering contract to solve complex multi-pointer search problems:
1. **The BST Split Point Principle ([LeetCode 235]):** Finding the Lowest Common Ancestor (LCA) in strictly $O(1)$ auxiliary space and $O(H)$ time by tracking where targets bifurcate.
2. **The Controlled Spine Iterator ([LeetCode 173]):** Implementing `BSTIterator` in amortized $O(1)$ time and $O(H)$ auxiliary space via lazy left-spine pushes.
3. **Dual-Iterator Two-Pointer Convergence ([LeetCode 653]):** Solving Two-Sum on a BST in strictly $O(H)$ auxiliary space by coordinating forward and reverse in-order iterators, eliminating the $O(N)$ heap memory of hash sets.
4. **Systems Architecture:** Database index bidirectional cursor navigation (`FETCH NEXT` / `FETCH PRIOR`), and RocksDB / LevelDB LSM-tree iterator mechanics.

---

## 🧭 Executive Curriculum Roadmap

```
┌──────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                       DAY 89 ARCHITECTURE                                        │
└──────────────────────────────────────────────────────────────────────────────────────────────────┘
                                                 │
         ┌───────────────────────────────────────┴───────────────────────────────────────┐
         ▼                                                                               ▼
┌─────────────────────────────────┐                                     ┌─────────────────────────────────┐
│        PART I: BST LCA          │                                     │     PART II: DUAL ITERATORS     │
│    The Split Point Invariant    │                                     │   Two-Pointer BST Convergence   │
├─────────────────────────────────┤                                     ├─────────────────────────────────┤
│ • LC 235: Lowest Common Ancestor│                                     │ • LC 173: BSTIterator           │
│ • p, q < root -> Branch Left    │                                     │ • Lazy Left-Spine Push Stack    │
│ • p, q > root -> Branch Right   │                                     │ • Amortized O(1) Next() Proof   │
│ • Bifurcation (Split) -> LCA!   │                                     │ • LC 653: Two Sum IV on BST     │
│ • Zero Recursion: O(1) Aux Space│                                     │ • Forward + Reverse Iterators   │
│ • Compare with LC 236 (General) │                                     │ • Strict O(H) Aux Space vs O(N) │
└─────────────────────────────────┘                                     └─────────────────────────────────┘
```

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 5W1H Executive Architecture Blueprint

- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definition:*
    - **BST Lowest Common Ancestor (LC 235):** Find the lowest node $u$ in BST $T$ such that both $p$ and $q$ are descendants of $u$ (where a node can be a descendant of itself).
    - **Controlled BST Iterator (LC 173):** An iterator over the in-order traversal of a BST providing `Next()` and `HasNext()` in amortized $O(1)$ time and $O(H)$ memory.
    - **BST Two-Sum (LC 653):** Determine if there exist two distinct nodes $u, v \in T$ such that $u.val + v.val = k$.
  - *Core Invariants:*
    1. **The BST Split Point Invariant:** The Lowest Common Ancestor of two nodes $p$ and $q$ (with $p.val < q.val$) is the **first node $u$ encountered from the root** that satisfies:
       $$p.val \le u.val \le q.val$$
    2. **Spine Stack Invariant:** The top of the forward iterator stack is always the minimum unvisited node in the tree. The top of the reverse iterator stack is always the maximum unvisited node.
    3. **Two-Pointer Convergence Invariant:** Advancing the forward iterator increases the candidate sum; advancing the reverse iterator decreases the candidate sum.
  - *Misconception Check:* Candidates frequently copy general binary tree LCA ([LeetCode 236]) for [LeetCode 235]. While functionally correct, LC 236 uses bottom-up post-order DFS that traverses both subtrees and uses $O(H)$ recursion stack. In a BST, the ordering property allows a **top-down greedy walk in strictly $O(1)$ auxiliary space**!
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Eliminates the need to materialize the entire tree into a flat array or allocate an $O(N)$ hash set to solve Two-Sum or range traversals.
  - *Complexity Advantage:* Reduces auxiliary space from $O(N)$ to $O(H)$ ($\approx 20$ stack frames for $1,000,000$ nodes), while achieving optimal $O(1)$ amortized iteration step time.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Finding closest common ancestors in sorted hierarchies, streaming tree iterators, or multi-element sum queries on ordered trees.
  - *When to Avoid / Failure Modes:* If the tree is an unordered general binary tree, split-point routing fails completely; general post-order LCA must be used.
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* Iterative BST LCA uses exactly zero heap allocations and 0 stack frames (CPU registers only). The BST iterator maintains an explicit `Stack<TreeNode>` containing at most $H$ node references.
  - *Production Systems:* Relational database cursor pagination (`FETCH NEXT` and `FETCH PRIOR`), index seek point determination, and LSM-tree multi-version merge iterators (RocksDB / Pebble).
- **5. WHO (20–30s Interview Spoken Drill Script):**
  - *Spoken Script:* "To find the Lowest Common Ancestor in a BST, I start at the root and exploit the ordering invariant: if both targets are smaller than the current node, the LCA must be in the left subtree. If both are larger, it must be in the right subtree. The moment the paths split—meaning one target is smaller and the other is larger, or the current node equals one of the targets—the current node is guaranteed to be the LCA. This runs in O(H) time and strictly O(1) space without recursion."
  - *Interviewer Evaluation Lens:* Checks whether the candidate immediately recognizes that BST LCA does not require general postorder DFS, articulates the split-point invariant, and implements Two-Sum in $O(H)$ space using dual spine iterators.
- **6. HOW (Operations, Implementation & State Trace):**
  - *Cost Model:*
    - BST LCA ([LC 235]): Time: $O(H)$; Auxiliary Space: Strictly $O(1)$.
    - BST Iterator ([LC 173]): `Next()` Amortized $O(1)$ time; Auxiliary Space: $O(H)$.
    - BST Two-Sum ([LC 653]): Time: $O(N)$; Auxiliary Space: $O(H)$ dual iterators.
  - *State Transition Trace (LCA of `2` and `8` in root `6`):*
    - Root `6`: $2 < 6$ and $8 > 6$. Paths diverge!
    - Node `6` is the Split Point $\implies$ Return `Node(6)` in $O(1)$ comparisons!

---

### 1.1 Physical Mental Model — Highway Interchange Forks & Squeezing Bench Fingers

**Analogy 1 — BST LCA: The Last Shared Highway Interchange**

Imagine two travelers, $p$ and $q$, driving from a common starting city (root) toward their respective hometowns. Every highway interchange has signs dividing destinations by house number:
- If both destination numbers are smaller than the sign, both cars drive together down the **West Ramp** (advance `curr = curr.left`).
- If both destination numbers are larger than the sign, both cars drive together down the **East Ramp** (advance `curr = curr.right`).
- The **exact moment the cars must take different ramps** (or one car reaches their house), they separate forever! That final shared interchange is guaranteed to be the **Lowest Common Ancestor**!

```
Interchange Routing for LCA(p=0, q=4) in tree with root 6:

                  [ City 6 ]  (Both 0 and 4 are < 6 -> Both turn WEST)
                  /        \
          [ City 2 ]       [ City 8 ]
          /        \
      [ City 0 ]  [ City 4 ]
          ▲           ▲
          │           │
       (p=0 < 2)   (q=4 > 2)  <-- SPLIT! One turns West, one turns East!
                                  City [ 2 ] is the LCA! 🎯
```

**Why BST LCA is so much faster than General Tree LCA:**
In a general binary tree, you don't know where $p$ and $q$ are, so you must explore both subtrees with postorder DFS ($O(H)$ space). In a BST, the key numbers tell you which ramp they took immediately—**top-down search in strictly $O(1)$ auxiliary space**!

---

**Analogy 2 — BST Two-Sum: Squeezing from Both Ends of the Bench**

To find two numbers that sum to $K$, you could dump the tree into a sorted array and run two pointers ($O(N)$ memory). But you can do this **directly on the tree in $O(H)$ memory** using two controlled iterators:
- **Left Finger (Forward Iterator):** Starts at the minimum element (push left spine onto stack).
- **Right Finger (Reverse Iterator):** Starts at the maximum element (push right spine onto stack).

```
Tree Keys: [ 0, 2, 4, 6, 7, 8, 9 ]   Target Sum K = 11

Left Finger:  [ 0 ] ──> [ 2 ] ──> [ 4 ] ...  (Advancing INCREASES sum)
Right Finger: [ 9 ] ──> [ 8 ] ──> [ 7 ] ...  (Advancing DECREASES sum)

Iteration 1: 0 + 9 = 9  < 11 -> Advance Left  (now at 2)
Iteration 2: 2 + 9 = 11 == 11 -> MATCH FOUND! [2, 9] 🎉
```

**Memory efficiency:** Each iterator only stores one spine of the tree ($H$ nodes on stack), using negligible memory compared to allocating an entire $N$-element array or hash set.

---

### 1.2 The BST Split Point Principle ([LeetCode 235])

In a general binary tree, finding LCA requires post-order bottom-up search. But in a BST, the tree's keys enforce spatial partitioning:

```
                      [ 6 ]  <── Split Point! (2 < 6 < 8) -> LCA is 6!
                    /       \
                [ 2 ]       [ 8 ]
               /     \     /     \
             [ 0 ]  [ 4 ] [ 7 ]  [ 9 ]
```

#### Decision Rules:
Starting from `curr = root`:
1. **Both Targets Left ($p.val < curr.val \land q.val < curr.val$):**
   - Both nodes reside in the left subtree.
   - Advance: `curr = curr.left`.
2. **Both Targets Right ($p.val > curr.val \land q.val > curr.val$):**
   - Both nodes reside in the right subtree.
   - Advance: `curr = curr.right`.
3. **Split Point Reached (Bifurcation or Match):**
   - If $p.val \le curr.val \le q.val$ (or $q.val \le curr.val \le p.val$):
   - $p$ and $q$ branch into different subtrees, OR `curr` equals one of the targets.
   - **`curr` is uniquely guaranteed to be the Lowest Common Ancestor!**

---

### 1.2 Binary Search Tree Iterator ([LeetCode 173])

A standard in-order traversal can be flattened into an array of $N$ elements upfront. However, this consumes $O(N)$ heap memory and cannot be used for streaming or early-exit pipelines.

The **Controlled Spine Iterator** maintains an explicit `Stack<TreeNode>` containing only the **left spine** of the current subtree:

```
Initial State: Push Left Spine from Root [ 7 ]
       [ 7 ]
      /     \           Stack (Bottom -> Top):
   [ 3 ]   [ 15 ]       [ 7 ]
  /     \               [ 3 ] ◄── Top (Next smallest)
null   null

1. Next() pops [ 3 ]. Value = 3.
   3 has no right child.
   Stack now has: [ 7 ].

2. Next() pops [ 7 ]. Value = 7.
   7 has right child [ 15 ]!
   PushLeftSpine(15):
   Stack now has: [ 15 ], [ 9 ].
```

---

### 1.3 Two-Pointer Convergence via Dual BST Iterators ([LeetCode 653])

In a sorted array, the classic Two-Sum problem is solved using two pointers `left = 0` and `right = N - 1` in $O(N)$ time and $O(1)$ space.

In a BST, we can simulate the exact same two-pointer algorithm directly on the tree structure:
- **Forward Iterator (`BstIterator`):** Mimics `left++`, yielding elements in ascending order ($x_1 < x_2 < \dots$).
- **Reverse Iterator (`BstReverseIterator`):** Mimics `right--`, yielding elements in descending order ($x_n > x_{n-1} > \dots$).

```
        Forward Iterator (Left)                  Reverse Iterator (Right)
                 [ 5 ]                                    [ 5 ]
                /     \                                  /     \
             [ 3 ]   [ 6 ]                            [ 3 ]   [ 6 ]
            /     \       \                          /     \       \
         [ 2 ]   [ 4 ]   [ 7 ]                    [ 2 ]   [ 4 ]   [ 7 ]
           ▲                                                        ▲
         currL = 2                                                currR = 7

Sum = 2 + 7 = 9. If Target = 9 -> Found!
If Sum < Target -> currL = forward.Next()
If Sum > Target -> currR = reverse.Next()
```

- **Memory Comparison:** A `HashSet<int>` stores up to $N$ integers ($\approx 8 \text{ MB}$ for $10^6$ nodes). Dual iterators store only $2H$ pointers on the call stack ($\approx 320 \text{ bytes}$)!

---

### 1.4 ⚙️ Core Operations Deep-Dive: Split-Point LCA Bifurcation & Dual-Spine Convergence

#### Dimension 1: Operation Contract & Big-O Bounds

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                           BST SEARCH & ITERATOR CONTRACT SPECIFICATION                            │
├───────────────┬───────────────────────────────┬───────────────────────────────────┬───────────────┤
│ OPERATION     │ PRECONDITIONS                 │ POSTCONDITIONS / GUARANTEES       │ TIME & SPACE  │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ LCA(root, p,q)│ Valid BST root; p, q exist in │ Returns unique Lowest Common      │ Time: O(H)    │
│               │ tree; p.val != q.val          │ Ancestor in strictly O(1) space.  │ Space: Θ(1)   │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ BST Two-Sum   │ Valid BST root; target sum k  │ Returns true iff distinct u, v    │ Time: O(N)    │
│ (Dual-Spine)  │                               │ exist such that u.val + v.val == k│ Space: O(H)   │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ BSTIterator   │ Valid BST root;               │ Yields elements in ascending      │ Time: O(1) am.│
│ Next()        │ HasNext() == true             │ order; stack depth <= H.          │ Space: O(H)   │
└───────────────┴───────────────────────────────┴───────────────────────────────────┴───────────────┘
```

- **Time Complexity Bounds:**
  - *LCA:* Single pointer walk from root $\implies \Theta(H)$ operations. In balanced BST, $\Theta(\log N)$; worst-case $\Theta(N)$.
  - *BSTIterator `Next()`:* Amortized $\Theta(1)$ per step. Exactly $N$ pushes and $N$ pops over full traversal of $N$ nodes $\implies 2N/N = 2$ operations per `Next()`.
  - *BST Two-Sum:* $O(N)$ time with dual-pointer convergence, bounded by $2N$ total iterator steps.
- **Space Complexity:**
  - *LCA:* Strictly $\Theta(1)$ auxiliary space (zero recursion stack, zero heap allocation).
  - *Dual-Spine Iterators:* $\Theta(H)$ auxiliary stack frames ($2H$ total pointers across forward and reverse iterators).

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
                       ┌─────────────────────────┐
                       │   FindLCA(root, p, q)   │
                       │   curr = root           │
                       └────────────┬────────────┘
                                    │
                         p.val < curr.val AND q.val < curr.val ?
                                    │
            ┌───────────────────────┴───────────────────────┐
            ▼ (YES: Both Left)                              ▼ (NO)
      curr = curr.Left                        p.val > curr.val AND q.val > curr.val ?
      (Continue loop)                                       │
                                             ┌──────────────┴──────────────┐
                                             ▼ (YES: Both Right)           ▼ (NO: Bifurcation!)
                                       curr = curr.Right             SPLIT POINT REACHED:
                                       (Continue loop)               RETURN curr
```

1. **Iterative Split-Point LCA Algorithm:**
   - Initialize `curr = root`.
   - While `curr != null`:
     - If both $p.\text{val} < curr.\text{val}$ and $q.\text{val} < curr.\text{val}$: both nodes lie in the left subtree. Advance `curr = curr.Left`.
     - Else if both $p.\text{val} > curr.\text{val}$ and $q.\text{val} > curr.\text{val}$: both nodes lie in the right subtree. Advance `curr = curr.Right`.
     - Else: The split point is reached ($p \le curr \le q$ or $q \le curr \le p$). Return `curr`.

2. **Dual-Spine Two-Sum Convergence Algorithm:**
   - Initialize `leftIter = new BstIterator(root, forward: true)`.
   - Initialize `rightIter = new BstIterator(root, forward: false)`.
   - Fetch `valL = leftIter.Next()` and `valR = rightIter.Next()`.
   - While `valL < valR`:
     - `sum = valL + valR`.
     - If `sum == k`: return `true` (valid pair found).
     - If `sum < k`: `valL = leftIter.Next()` (advance left upward).
     - Else: `valR = rightIter.Next()` (advance right downward).
   - Return `false` (no such pair exists).

---

#### Dimension 3: Visual ASCII State Transitions (Bifurcation Split Point)

```
TARGET NODES: p = [ 0 ], q = [ 4 ]
TREE:
                 [ 6 ] (Root)
                /     \
            [ 2 ]     [ 8 ]
           /     \    /   \
        [ 0 ]   [ 4 ][ 7 ] [ 9 ]

STEP 1: ROOT [ 6 ]
   - p (0) < 6? YES.
   - q (4) < 6? YES.
   - Action: Both targets are left! Advance: curr = curr.Left ([ 2 ]).

STEP 2: NODE [ 2 ]
   - p (0) < 2? YES (Branches LEFT).
   - q (4) > 2? YES (Branches RIGHT).
   - Action: BIFURCATION DETECTED!
             p is in LeftSubtree(2), while q is in RightSubtree(2)!
   - RESULT: Terminate immediately! Node [ 2 ] is the unique LCA!
             Time: Exactly 2 pointer hops! Space: O(1)!
```

---

#### Dimension 4: Invariant Preservation Proof

**Theorem (Uniqueness and Correctness of the BST Split Point):**
In a Binary Search Tree, for any two nodes $p$ and $q$, the lowest ancestor $u$ whose value lies between $p.\text{Value}$ and $q.\text{Value}$ inclusive ($\min(p.\text{val}, q.\text{val}) \le u.\text{val} \le \max(p.\text{val}, q.\text{val})$) is the unique Lowest Common Ancestor of $p$ and $q$.

*Proof:*
1. **Common Ancestorship:**
   Let $u$ be the first node encountered on the search path from the root where the condition holds.
   Since the search path from root to $u$ stepped in the same direction for both $p$ and $q$, both $p$ and $q$ reside in the subtree rooted at $u$. Thus, $u$ is a common ancestor of $p$ and $q$.

2. **Lowest (Minimality) Guarantee:**
   - Without loss of generality, assume $p.\text{val} \le q.\text{val}$.
   - If $p.\text{val} < u.\text{val} < q.\text{val}$, then by the global BST ordering invariant:
     $$p \in \text{LeftSubtree}(u) \quad \text{and} \quad q \in \text{RightSubtree}(u)$$
     Because $p$ and $q$ reside in disjoint subtrees of $u$, no descendant of $u$ can contain both $p$ and $q$. Thus, no common ancestor exists below $u$.
   - If $p.\text{val} == u.\text{val}$, then $p$ is $u$ itself, and $q \in \text{RightSubtree}(u)$. Since $p$ is an ancestor of $q$, $u = p$ is trivially the lowest common ancestor.
   - Symmetrically, if $q.\text{val} == u.\text{val}$, $u = q$ is the lowest common ancestor.
   Therefore, $u$ is the unique Lowest Common Ancestor. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Scenario | Input Configuration | Behavior | Result |
| :--- | :--- | :--- | :--- |
| **Target is Ancestor of Other** | $p = 2, q = 4$; $2$ is parent of $4$ | Stops at node 2 ($p == curr$) | Returns node 2 ($O(H)$ time) |
| **Both Targets Equal to Root** | $p == root \lor q == root$ | Condition $p \le root \le q$ triggers at depth 0 | Returns `root` in $O(1)$ |
| **No Pair Sum Exists in Two-Sum** | All pairs sum $\ne k$ | Pointers cross (`valL >= valR`) | Returns `false` safely |
| **Two-Sum Single Duplicate Node** | $k = 2 \times node.val$ | Condition `valL < valR` blocks pairing node with itself | Prevents false positive self-match |
| **Degenerate Left Spine Tree** | Linked list skew | Loops down $H$ levels without stack overflow | $O(N)$ time and $O(1)$ space |

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Algorithms

Below are the complete, production-grade implementations for BST LCA, BST Iterator, and the Dual-Iterator Two-Sum solver:

```csharp
using System;
using System.Collections.Generic;

namespace BstFundamentals
{
    public class TreeNode
    {
        public int val;
        public TreeNode? left;
        public TreeNode? right;

        public TreeNode(int val = 0, TreeNode? left = null, TreeNode? right = null)
        {
            this.val = val;
            this.left = left;
            this.right = right;
        }
    }

    // =========================================================================
    // 1. Lowest Common Ancestor of a BST ([LeetCode 235])
    // Time Complexity: O(H).
    // Auxiliary Space: Strictly O(1) iterative top-down walk.
    // =========================================================================
    public static class BstLcaSolver
    {
        public static TreeNode? LowestCommonAncestor(TreeNode? root, TreeNode p, TreeNode q)
        {
            TreeNode? curr = root;

            while (curr != null)
            {
                // Both targets in Left Subtree
                if (p.val < curr.val && q.val < curr.val)
                {
                    curr = curr.left;
                }
                // Both targets in Right Subtree
                else if (p.val > curr.val && q.val > curr.val)
                {
                    curr = curr.right;
                }
                // Split Point reached! (One left, one right, or curr == p, or curr == q)
                else
                {
                    return curr;
                }
            }

            return null;
        }
    }

    // =========================================================================
    // 2. Binary Search Tree In-Order Iterator ([LeetCode 173])
    // Supports Next() in amortized O(1) time and HasNext() in O(1) time.
    // Auxiliary Space: Strictly O(H) bound by tree height.
    // =========================================================================
    public class BSTIterator
    {
        private readonly Stack<TreeNode> _stack = new Stack<TreeNode>();

        public BSTIterator(TreeNode? root)
        {
            PushLeftSpine(root);
        }

        public bool HasNext()
        {
            return _stack.Count > 0;
        }

        public int Next()
        {
            TreeNode node = _stack.Pop();

            // If the popped node has a right child, its entire left spine must be pushed
            if (node.right != null)
            {
                PushLeftSpine(node.right);
            }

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

    // =========================================================================
    // 3. Binary Search Tree Reverse In-Order Iterator
    // Pushes Right Spine to yield elements in strictly descending order.
    // =========================================================================
    public class BSTReverseIterator
    {
        private readonly Stack<TreeNode> _stack = new Stack<TreeNode>();

        public BSTReverseIterator(TreeNode? root)
        {
            PushRightSpine(root);
        }

        public bool HasPrev()
        {
            return _stack.Count > 0;
        }

        public int Prev()
        {
            TreeNode node = _stack.Pop();

            if (node.left != null)
            {
                PushRightSpine(node.left);
            }

            return node.val;
        }

        private void PushRightSpine(TreeNode? node)
        {
            while (node != null)
            {
                _stack.Push(node);
                node = node.right;
            }
        }
    }

    // =========================================================================
    // 4. Two Sum IV - Input is a BST ([LeetCode 653])
    // Optimal Dual-Iterator Two-Pointer Solution.
    // Time Complexity: O(N) single pass.
    // Auxiliary Space: Strictly O(H) using two spine stacks.
    // =========================================================================
    public static class BstTwoSumSolver
    {
        public static bool FindTarget(TreeNode? root, int k)
        {
            if (root == null) return false;

            BSTIterator forward = new BSTIterator(root);
            BSTReverseIterator reverse = new BSTReverseIterator(root);

            if (!forward.HasNext() || !reverse.HasPrev()) return false;

            int leftVal = forward.Next();
            int rightVal = reverse.Prev();

            while (leftVal < rightVal)
            {
                int currentSum = leftVal + rightVal;

                if (currentSum == k)
                {
                    return true;
                }
                else if (currentSum < k)
                {
                    if (!forward.HasNext()) break;
                    leftVal = forward.Next(); // Advance left pointer
                }
                else
                {
                    if (!reverse.HasPrev()) break;
                    rightVal = reverse.Prev(); // Advance right pointer
                }
            }

            return false;
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Formal Proof: The BST Split Point Theorem

> **Theorem (BST Split Point Theorem):**
> Let $T$ be a valid Binary Search Tree, and let $p$ and $q$ be two nodes in $T$ with $p.val < q.val$. The first node $u$ encountered on the downward path from the root satisfying:
> $$p.val \le u.val \le q.val$$
> is the **Lowest Common Ancestor** of $p$ and $q$.
>
> **Proof:**
> 1. Let $w$ be any ancestor of $u$ on the path from root. 
> 2. Since the search reached $u$, at every ancestor $w$, either:
>    - $p.val < w.val \land q.val < w.val$ (both branched left), or
>    - $p.val > w.val \land q.val > w.val$ (both branched right).
> 3. Therefore, both $p$ and $q$ belong to the same subtree of $w$, meaning $w$ is indeed a common ancestor of $p$ and $q$, but not the *lowest*.
> 4. Now consider node $u$, where $p.val \le u.val \le q.val$:
>    - **Case 1 ($p.val < u.val < q.val$):** By the BST invariant, $p$ must reside in $\text{LeftSubtree}(u)$, and $q$ must reside in $\text{RightSubtree}(u)$. Since $\text{LeftSubtree}(u)$ and $\text{RightSubtree}(u)$ are completely disjoint subgraphs, no descendant of $u$ can contain both $p$ and $q$. Thus, $u$ is the lowest common ancestor.
>    - **Case 2 ($u.val == p.val$):** Since $q.val > p.val$, $q$ resides in $\text{RightSubtree}(u)$. Since a node is allowed to be a descendant of itself, $u = p$ is the lowest common ancestor.
>    - **Case 3 ($u.val == q.val$):** Symmetrically, $u = q$ is the lowest common ancestor.
> 5. Therefore, the first node $u$ satisfying $p.val \le u.val \le q.val$ is uniquely the LCA. $\blacksquare$

---

### 3.2 Amortized $O(1)$ Complexity Proof of `BSTIterator.Next()`

> **Theorem (`BSTIterator` Amortized Step Cost):**
> Across any full in-order traversal of $N$ nodes using `BSTIterator`, the total time spent executing `Next()` is $\Theta(N)$, yielding an amortized cost of:
> $$\frac{\Theta(N)}{N} = \mathbf{O(1) \text{ amortized per call}}$$
>
> **Proof by Aggregate Accounting:**
> 1. Consider the tree's nodes and directed edges.
> 2. Each node $u$ in the tree is pushed onto the stack **exactly once** during the entire lifetime of the iterator (either during initial construction or when descending the left spine of its parent's right child).
> 3. Each node $u$ is popped from the stack **exactly once** in `Next()`.
> 4. No node is ever pushed twice or popped twice.
> 5. The total number of stack operations across all $N$ calls to `Next()` is exactly:
>    $$\text{Total Pushes} = N, \quad \text{Total Pops} = N \implies \text{Total Stack Ops} = 2N$$
> 6. Amortized cost per operation:
>    $$T_{\text{amortized}} = \frac{2N}{N} = 2 = O(1) \quad \blacksquare$$

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 [LeetCode 235] Execution Trace

#### Input:
`root = [6, 2, 8, 0, 4, 7, 9, null, null, 3, 5]`, `p = 2`, `q = 4`.

```
                      [ 6 ]
                    /       \
                [ 2 ]       [ 8 ]
               /     \     /     \
             [ 0 ]  [ 4 ] [ 7 ]  [ 9 ]
                   /     \
                 [ 3 ]  [ 5 ]
```

#### Step-by-Step Top-Down Walk:
1. **Start at `curr = Node(6)`:**
   - $p.val = 2 < 6$
   - $q.val = 4 < 6$
   - Both targets are strictly less than 6! Advance to left child: `curr = curr.left` (Node 2).
2. **At `curr = Node(2)`:**
   - $p.val = 2 == curr.val$!
   - Condition $p.val \le curr.val \le q.val$ is satisfied ($2 \le 2 \le 4$).
   - Split point reached!
3. **Return `Node(2)`.**

Total comparisons: 2 steps. Space: $O(1)$!

---

### 4.2 [LeetCode 653] Dual-Iterator Two-Sum Trace

#### Input:
`root = [5, 3, 6, 2, 4, null, 7]`, `target = 9`.

```
Sorted In-Order Elements: [ 2, 3, 4, 5, 6, 7 ]
```

#### Pointer Convergence Trace:

| Step | Forward Val (`leftVal`) | Reverse Val (`rightVal`) | Current Sum | Comparison to $k = 9$ | Action Taken |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | `2` | `7` | $2 + 7 = 9$ | **$9 == 9$** | **Target Found! Return `true`.** |

If target was `k = 28` (not present):
- Pointers advance iteratively from both ends until `leftVal >= rightVal`, terminating in $O(N)$ time with strictly $O(H)$ auxiliary space.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 1: Lowest Common Ancestor with Missing Keys (BST Variant)
- **Problem:** Given root of BST and values `p` and `q`, find the LCA. However, `p` or `q` might **not** exist in the tree! If either key is missing, return `null`.
- **Hint:** Two-pass algorithm: (1) Verify both `p` and `q` exist using `Find(p)` and `Find(q)` in $O(H)$ time. (2) If both exist, run the standard split-point LCA in $O(H)$ time and $O(1)$ space.
- **Target Complexity:** Time: $O(H)$, Auxiliary Space: $O(1)$.

### Exercise 2: Two Sum BST in Two Separate Trees ([LeetCode 1214])
- **Problem:** Given roots of two BSTs `root1` and `root2`, return `true` if there exist $u \in \text{root1}$ and $v \in \text{root2}$ such that $u.val + v.val = \text{target}$.
- **Hint:** Standard forward iterator on `root1` and reverse iterator on `root2`. If $val_1 + val_2 < \text{target}$, advance iterator 1. If $val_1 + val_2 > \text{target}$, advance iterator 2.
- **Target Complexity:** Time: $O(N_1 + N_2)$, Auxiliary Space: $O(H_1 + H_2)$.

### Exercise 3: In-Order Successor using `BSTIterator`
- **Problem:** Implement an in-order successor function using `BSTIterator`.
- **Hint:** Initialize `BSTIterator(root)`. While `iterator.HasNext()`: call `int val = iterator.Next()`. If `val == p.val`, the next call to `iterator.Next()` returns the successor.
- **Target Complexity:** Time: $O(N)$ worst case, Auxiliary Space: $O(H)$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### Real-World Systems Design: Bidirectional Cursor Pagination in Storage Engines

In enterprise databases (PostgreSQL, SQL Server, MySQL InnoDB) and key-value storage engines (RocksDB, LevelDB), queries use cursors to navigate sorted indexes:

```sql
DECLARE cur SCROLL CURSOR FOR SELECT * FROM Transactions ORDER BY Timestamp;
FETCH NEXT FROM cur;     -- Forward in-order step
FETCH PRIOR FROM cur;    -- Reverse in-order step
```

```
Storage Engine Index Iterator Architecture:
┌────────────────────────────────────────────────────────┐
│                   Index Cursor Engine                  │
├───────────────────────────┬────────────────────────────┤
│ Forward Iterator:         │ Reverse Iterator:          │
│ • Maintains parent stack  │ • Maintains parent stack   │
│ • Reads next key in O(1)  │ • Reads prev key in O(1)   │
│ • Lazy page prefetch      │ • Lazy page prefetch       │
└───────────────────────────┴────────────────────────────┘
```

By maintaining a bounded stack of ancestor page coordinates (height $\le 4$ in typical B+ Trees), the storage engine supports bidirectional pagination in **amortized $O(1)$ memory and time**, without scanning the table.

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: BST LCA Space Advantage over General Trees
**Question:** Why does [LeetCode 235] (BST LCA) execute in strictly $O(1)$ auxiliary space, whereas [LeetCode 236] (General Binary Tree LCA) requires $O(H)$ auxiliary space?
<details>
<summary><b>View Architectural Answer</b></summary>

In a general binary tree, node values carry no spatial routing information. The algorithm has no way of knowing whether target $p$ is in the left or right subtree without traversing both. Therefore, it must perform a post-order bottom-up search, pushing stack frames down both branches ($O(H)$ auxiliary space).

In a Binary Search Tree, comparison with the current node deterministically tells us which subtree contains the targets ($val < curr.val \implies$ Left, $val > curr.val \implies$ Right). Because we only ever descend a single path, we can replace recursion with a simple `while` loop, updating a single pointer variable in a CPU register in strictly $O(1)$ auxiliary memory.
</details>

---

### Checkpoint 2: Amortized vs. Worst-Case `Next()` Cost
**Question:** In [LeetCode 173], what is the worst-case time complexity of a *single* call to `Next()`, and why does this not violate the amortized $O(1)$ requirement?
<details>
<summary><b>View Architectural Answer</b></summary>

The worst-case time complexity of a single `Next()` call is $O(H)$ (e.g. when popping a node whose right child has a long left spine extending to depth $H$). 
However, amortized analysis looks at the cost over a sequence of $N$ operations. Since each node in the tree is pushed onto the stack exactly once and popped exactly once over all $N$ invocations of `Next()`, the total work across all $N$ calls is bounded by $2N$. The average cost per operation is $2N / N = 2 = O(1)$ amortized.
</details>

---

### Checkpoint 3: Dual Iterator vs. HashSet Memory Trade-Off
**Question:** In [LeetCode 653] (Two Sum in BST), under what production conditions is the Dual-Iterator approach strictly superior to a `HashSet<int>` approach?
<details>
<summary><b>View Architectural Answer</b></summary>

The Dual-Iterator approach is strictly superior when:
1. **Memory is constrained:** On an embedded system or large database index with $10,000,000$ nodes, a `HashSet<int>` allocates $\approx 80 \text{ MB}$ of managed heap memory and causes significant GC pressure. Dual iterators allocate only two small stacks bounded by tree height ($\approx 2 \times 30 \times 8 \text{ B} \approx 480 \text{ bytes}$), an $99.99\%$ memory reduction!
2. **Early Exit is Likely:** If the target sum is formed by elements near the extremes (e.g. minimum and maximum), the dual iterators terminate after just a few steps, while the HashSet approach might unnecessarily traverse and allocate thousands of nodes before reaching the pair.
</details>

---

### Checkpoint 4: Split Point with Target Identical to Root
**Question:** In [LeetCode 235], what happens if $p$ is the root of the tree and $q$ is in the right subtree? How does the split-point condition handle this?
<details>
<summary><b>View Architectural Answer</b></summary>

At the root, $p.val == root.val$.
The condition `p.val < curr.val && q.val < curr.val` evaluates to `false` (since $p.val$ is not $< curr.val$).
The condition `p.val > curr.val && q.val > curr.val` evaluates to `false`.
The algorithm enters the `else` block and immediately returns `root` ($p$). 
This is mathematically correct: by definition of LCA, a node is allowed to be a descendant of itself. Thus, $p$ is its own ancestor and also an ancestor of $q$.
</details>

---

### Daily Mastery Checklist
- [x] Solved Lowest Common Ancestor in a BST ([LeetCode 235]) in $O(H)$ time and strictly $O(1)$ auxiliary space.
- [x] Proved the BST Split Point Theorem from first principles.
- [x] Implemented `BSTIterator` ([LeetCode 173]) with lazy left-spine push in amortized $O(1)$ time.
- [x] Implemented `BSTReverseIterator` with right-spine push for descending traversal.
- [x] Solved Two Sum IV ([LeetCode 653]) using dual iterators in $O(N)$ time and strictly $O(H)$ space.
- [x] Connected bidirectional BST iterators to database cursor navigation (`FETCH PRIOR`).

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 089 (Week 13)` |
| **Title** | Week 13 — Day 89: Lowest Common Ancestor & Two Sum in BST |
| **Phase / Week** | Phase 04 Bst And Advanced Trees — Week 13 Binary Search Tree Architecture |
| **Direct Prerequisite** | [day-088-bst-construction-conversion-range-queries](day-088-bst-construction-conversion-range-queries.md) |
| **Primary Concrete Artifacts** | `TreeNode`, `BstLcaSolver`, `BSTIterator`, `BSTReverseIterator` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `TreeNode`, `BstLcaSolver`, `BSTIterator`, `BSTReverseIterator`.
- **Prerequisite Math & Syntax Refresher:** Strict/weak total order axioms, binary search tree ordering invariant, AVL height recurrence ($N_h = N_{h-1} + N_{h-2} + 1 \ge F_{h+3}-1 \implies h < 1.44 \log_2 n$), and Red-Black black-height bound ($h \le 2 \log_2(n+1)$).
- **In Scope:** BST search/insert/delete, AVL & Red-Black rotations, Trie prefix trees, and ordered-set operations.
- **Out of Scope:** Disk-paged B+/LSM-trees (Phase 14) and persistent functional trees.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** dynamic ordered set/map or prefix dictionary; **Interface:** `Search`, `Insert`, `Delete`, `Successor`/`Predecessor`, `StartsWith`; **Representation:** pointer-based BST/RB/AVL nodes or Trie child array/map; **Implementation:** rotation-preserving rebalance routines and explicit duplicate policy.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: transitive, antisymmetric `IComparer<T>`. Clarify duplicate key policy (reject, overwrite, or store multiplicity count). Edge inputs: deleting root with 0/1/2 children, deleting min/max, empty prefix in Trie.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM for integer keys; for string/Trie keys of length $L$, account for character-comparison cost $O(L)$ per node comparison ($O(L \log N)$ in BST vs $O(L)$ in Trie).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 7-key insertion sequence triggering LL, RR, LR, and RL rotations (or RB color-flip + single rotation). | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty tree, deleting the sole root node, duplicate key insertion, and prefix that is itself a complete word in a Trie. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Sorted ascending insertion `1, 2, ..., N` into an unbalanced BST (degrading height to $N$ and operations to $\Theta(N)$) vs self-balancing AVL/RB maintaining $O(\log N)$. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** BST ordering invariant (`max(left) < node.Key < min(right)`) preserved by every rotation, plus balance invariant (`|bf| <= 1` for AVL; equal black-height & no consecutive red nodes for RB).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Collections.Generic.SortedSet<T>`, `System.Collections.Generic.SortedDictionary<TKey, TValue>`, `System.Collections.Generic.SortedList<TKey, TValue>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Collections/src/System/Collections/Generic/SortedSet.cs` (left-leaning/standard Red-Black tree implementation)
  - `src/libraries/System.Collections/src/System/Collections/Generic/SortedList.cs` (compact sorted-array alternative)
- **Runtime Guarantees, Optimizations & Limitations:** `SortedSet<T>` and `SortedDictionary<TKey, TValue>` are backed by a **Red-Black tree** with guaranteed $O(\log N)$ lookup/insert/delete and $O(1)$ amortized in-order iteration. `SortedList<TKey, TValue>` uses two sorted arrays ($O(\log N)$ lookup, $O(N)$ insert/delete, much lower memory).

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random keys, strictly ascending keys, and zipfian hot-key lookups. |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^4, 10^5\}$ comparing unbalanced BST, AVL/RB, `SortedSet<T>`, and `HashSet<T>`. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `TreeNode`, `BstLcaSolver`, `BSTIterator`, `BSTReverseIterator` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use B-tree / flat node-block fanout (e.g., 16–64 keys per cache-aligned node) or compressed Radix/Patricia Trie to reduce pointer chasing and memory footprint.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
