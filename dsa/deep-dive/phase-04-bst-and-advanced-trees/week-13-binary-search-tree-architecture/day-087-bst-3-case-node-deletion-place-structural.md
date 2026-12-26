---
title: "Week 13 — Day 87: BST 3-Case Node Deletion & In-Place Structural Rewiring"
---

# Week 13 — Day 87: BST 3-Case Node Deletion & In-Place Structural Rewiring

Welcome to **Day 87 of your DSA Mastery Journey**!

Yesterday in [Day 86](day-086-bst-search-insertion-successor-predecessor.md), we mastered logarithmic branch pruning, leaf insertion, and $O(1)$-space in-order successor/predecessor navigation without parent pointers.

Today, we conquer the most delicate structural mutation in binary search trees: **The 3-Case Hibbard Deletion Algorithm & Subtree Range Trimming**:
1. **The 3 Topological Cases of BST Deletion ([LeetCode 450]):**
   - **Case 1 (Leaf Node):** Severing parent references with zero child displacement.
   - **Case 2 (Single Child):** Bypassing the deleted node to graft its sole child directly to its parent.
   - **Case 3 (Two Children):** Splicing the in-order successor (or predecessor) to preserve the global ordering invariant.
2. **The Successor Single-Child Guarantee:** Proving mathematically why the in-order successor can *never* possess a left child, guaranteeing that deleting the successor falls strictly into Case 1 or Case 2!
3. **Subtree Range Trimming ([LeetCode 669]):** Pruning out-of-boundary subtrees in a single recursive pass by leveraging the BST ordering trichotomy.
4. **The Knuth-Hibbard Asymmetry Theorem:** Why repeatedly deleting via in-order successors causes trees to become pathological left-heavy skews over time.
5. **Systems Architecture:** Database index page reclamation (B+ Tree underflow merging) and GC reference loitering prevention on the .NET CLR heap.

---

## 🧭 Executive Curriculum Roadmap

```
┌──────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                       DAY 87 ARCHITECTURE                                        │
└──────────────────────────────────────────────────────────────────────────────────────────────────┘
                                                 │
         ┌───────────────────────────────────────┴───────────────────────────────────────┐
         ▼                                                                               ▼
┌─────────────────────────────────┐                                     ┌─────────────────────────────────┐
│     PART I: HIBBARD DELETION    │                                     │     PART II: RANGE TRIMMING     │
│   The 3 Topological Cases       │                                     │     Subtree Branch Bypassing    │
├─────────────────────────────────┤                                     ├─────────────────────────────────┤
│ • LC 450: Delete Node in BST    │                                     │ • LC 669: Trim a BST            │
│ • Case 1: Leaf -> Return null   │                                     │ • Predicate: [low, high] bounds │
│ • Case 2: 1 Child -> Bypass node│                                     │ • If val < low: Prune Left Tree │
│ • Case 3: 2 Children -> Swap    │                                     │   --> Return Trim(node.right)   │
│   with Successor (min of right) │                                     │ • If val > high: Prune Right    │
│ • Invariant: Succ.Left == null! │                                     │   --> Return Trim(node.left)    │
│ • GC Reference Loitering Null   │                                     │ • Pure Functional In-Place Rewire│
└─────────────────────────────────┘                                     └─────────────────────────────────┘
```

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 5W1H Executive Architecture Blueprint

- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definition:* Given a target value $K$ and root of BST $T$, remove the node containing key $K$ and return the new root such that the **Global BST Invariant** holds for all remaining nodes.
  - *Core Invariants:*
    1. **Structural Continuity Invariant:** For every node $u$ remaining in $T$, all keys in $\text{Left}(u) < u.val <$ all keys in $\text{Right}(u)$.
    2. **Successor Left-Child Nullity Invariant:** For any node $u$ with $u.right \ne null$, let $s = \text{Successor}(u) = \min(u.right)$. Then $s.left$ is **strictly `null`**.
    3. **Range Trimming Invariant:** Any node $u$ with $u.val < low$ cannot have any valid nodes in its left subtree; its entire left subtree can be discarded. Similarly, any node with $u.val > high$ cannot have valid nodes in its right subtree.
  - *Misconception Check:* Candidates often attempt to swap values for Case 3 (`node.val = successor.val`) in systems where nodes are mutable objects. While valid in LeetCode, in real-world production systems (or concurrent memory architectures), mutating node keys invalidates external references and hash keys. In production, **pointer splicing** (rewiring left/right references to physically move the successor node) is strictly required.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Prevents rebuilding the tree from scratch ($O(N)$) upon record removal; achieves dynamic deletion in $O(H)$ time.
  - *Mathematical Advantage:* By substituting the deleted node with its in-order successor, all nodes in the left subtree remain strictly smaller than the successor, and all remaining nodes in the right subtree remain strictly greater.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Dynamic sorted indexes requiring real-time record removal, interval trimming, or eviction policies (LRU/TTL index pruning).
  - *When to Avoid / Failure Modes:* In unrotated plain BSTs, repeated deletions and insertions lead to tree degeneration (Hibbard asymmetry), requiring self-balancing AVL or Red-Black rotations.
  - *Signal Words:* "Delete node in BST", "trim BST", "remove range", "prune nodes outside interval".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* When removing a node in C#, references to the removed node must be cleared to allow the .NET Generational Garbage Collector (Gen 0 GC) to reclaim its ~40 bytes of heap memory. Leaving references creates **Memory Loitering**.
  - *Production Systems:* B+ Tree leaf page key deletion in database storage engines (MySQL InnoDB, SQLite). When a page falls below 50% capacity (underflow), storage engines merge sibling pages.
- **5. WHO (20–30s Interview Spoken Drill Script):**
  - *Spoken Script:* "To delete a node from a BST in O(H) time, I handle three topological cases. If the node is a leaf, I return null to sever it. If it has one child, I return that child to bypass the node. If it has two children, I find its in-order successor—the minimum of its right subtree. The successor is guaranteed to have no left child, so I copy its value to the current node and recursively delete the successor from the right subtree, reducing Case 3 into Case 1 or 2."
  - *Interviewer Evaluation Lens:* Checks whether candidate cleanly identifies all 3 cases, proves why the successor has no left child, handles the root deletion edge case, and understands pointer rewiring vs value swapping.
- **6. HOW (Operations, Implementation & State Trace):**
  - *Cost Model:* Time: $O(H)$ where $H$ is tree height; Auxiliary Space: $O(H)$ recursive call stack (or $O(1)$ iterative).
  - *State Transition Trace (Delete `Node(5)` with two children in `[5, 3, 6, 2, 4, null, 7]`):*
    - Find `5`: Has two children (`3` and `6`).
    - Find Successor: $\min(6) = 6$ (since $6.left == null$).
    - Value Swap: `Node(5).val = 6`.
    - Recurse Right: Delete `6` from right subtree $\implies$ Case 2 (has right child 7) $\implies$ returns `7`.
    - Result: `Node(6)` with left `3` and right `7`. Valid BST!

---

### 1.1 Physical Mental Model — The Corporate Succession & Bypass Surgery

**Analogy: Corporate Org Chart Restructuring**

Imagine an organizational chart where every executive must satisfy the BST rule: all employees in their left wing earn less, and all in their right wing earn more. What happens when someone leaves the company?

```
Org Chart Deletion Cases:

Case 1 (Leaf - Intern):
  Node has no subordinates. Simply sever their contract (return null to parent).
  The desk vanishes with zero impact on the rest of the company.

Case 2 (Single Child - Department Lead):
  Node has exactly one subordinate branch. Perform bypass surgery:
  Rewire the parent's pointer directly to the single child branch.
  [Grandparent] ──> [Child]  (The resigning manager is bypassed!)

Case 3 (Two Children - CEO Resignation!):
  The CEO (node with two subtrees) resigns! You CANNOT simply delete the CEO desk,
  because two massive wings (left earning less, right earning more) would be orphaned.

  Who takes the CEO chair?
  --> The IN-ORDER SUCCESSOR: The lowest-earning person in the right wing (min of right)!
```

**Why the In-Order Successor is the PERFECT Replacement:**
1. Since they come from the right wing, they earn more than **everyone in the left wing**.
2. Since they are the *minimum* in the right wing, they earn less than **everyone else remaining in the right wing**.
3. **The Left-Child Guarantee:** As the lowest earner in that right wing, they cannot have anyone earning less beneath them—meaning their `left` pointer is **guaranteed to be null**!
4. Therefore, pulling them out of their old spot is always easy: it is strictly a Case 1 (leaf) or Case 2 (single right child)!

```
Case 3 Visual Step-by-Step:
Step 1: Locate node to delete [ 5 ] (has left [3] and right [7])
Step 2: Find Successor: slide right to [7], then all the way left -> [ 6 ]
Step 3: Copy [ 6 ] into [ 5 ]'s seat
Step 4: Delete old [ 6 ] from right wing (it has no left child, trivial bypass!)

Before:                               After Successor Promotion:
         [ 5 ]*                                  [ 6 ] 👑
        /     \                                 /     \
     [ 3 ]   [ 7 ]             ===>          [ 3 ]   [ 7 ]
    /   \    /   \                          /   \       \
  [ 2 ] [ 4 ][ 6 ][ 8 ]                   [ 2 ] [ 4 ]   [ 8 ]
             ▲
     (Successor leaves old desk)
```

---

### 1.2 The 3 Topological Cases of Hibbard Deletion

```
Case 1: Delete Leaf Node [ 2 ]
      [ 5 ]                  [ 5 ]
     /     \     ===>       /     \
  [ 3 ]   [ 7 ]          [ 3 ]   [ 7 ]
  /
[ 2 ]* (Sever -> null)

---------------------------------------------------------------------------------
Case 2: Delete Node with One Child [ 3 ]
      [ 5 ]                  [ 5 ]
     /     \     ===>       /     \
  [ 3 ]*  [ 7 ]          [ 4 ]   [ 7 ]  <── Child [ 4 ] bypassed directly to [ 5 ]
     \
     [ 4 ]

---------------------------------------------------------------------------------
Case 3: Delete Node with Two Children [ 5 ]
         [ 5 ]*                                  [ 6 ] (Successor Promoted!)
        /     \                                 /     \
     [ 3 ]   [ 7 ]             ===>          [ 3 ]   [ 7 ]
    /   \    /   \                          /   \       \
  [ 2 ] [ 4 ][ 6 ][ 8 ]                   [ 2 ] [ 4 ]   [ 8 ]
             ▲
     Successor (min of right)
```

---

### 1.2 Mathematical Proof: The Successor Left-Child Nullity Invariant

> **Theorem (Successor Left-Child Invariant):**
> Let $u$ be any node in a Binary Search Tree with $u.right \ne null$. Let $s$ be the in-order successor of $u$. Then $s.left == null$.
>
> **Proof by Contradiction:**
> 1. By definition of in-order traversal, the in-order successor of $u$ is the node with the minimum value in $u$'s right subtree:
>    $$s = \arg\min_{v \in \text{RightSubtree}(u)} \text{val}(v)$$
> 2. Suppose for contradiction that $s.left \ne null$, and let $w = s.left$.
> 3. By the BST Global Ordering Invariant, every node in the left subtree of $s$ must be strictly less than $s$:
>    $$\text{val}(w) < \text{val}(s)$$
> 4. Since $w$ is a descendant of $s$, and $s \in \text{RightSubtree}(u)$, it follows that $w \in \text{RightSubtree}(u)$.
> 5. But then $w$ is a node in $u$'s right subtree with $\text{val}(w) < \text{val}(s)$, which directly contradicts that $s$ is the minimum value in $u$'s right subtree.
> 6. Therefore, $s.left$ must be strictly `null`. $\blacksquare$

**Corollaries:**
- Because $s.left == null$, deleting the successor $s$ from the right subtree can **never** trigger Case 3.
- Deleting $s$ is guaranteed to trigger **Case 1 (if $s$ is a leaf)** or **Case 2 (if $s$ has a right child)**.

---

### 1.3 Subtree Range Trimming Mechanics ([LeetCode 669])

In [LeetCode 669], we are given a BST and an interval $[low, high]$. We must trim the tree so that all remaining elements fall within $[low, high]$:

```
Given Range: [1, 3]

Original Tree:                         Trimmed Tree:
        [ 3 ]                                [ 3 ]
       /     \                              /
    [ 0 ]*   [ 4 ]*                       [ 2 ]
     \                                    /
     [ 2 ]                             [ 1 ]
     /
  [ 1 ]
```

#### Pruning Decisions:
1. **If `node.val < low`:**
   - Because of the BST invariant, all nodes in `node.left` are also $< low$ (too small).
   - Therefore, `node` and its entire left subtree must be discarded!
   - We bypass `node` and return `TrimBST(node.right, low, high)`.
2. **If `node.val > high`:**
   - All nodes in `node.right` are also $> high$ (too large).
   - `node` and its entire right subtree are discarded.
   - We bypass `node` and return `TrimBST(node.left, low, high)`.
3. **If `low <= node.val <= high`:**
   - `node` survives. We recursively trim both children:
     - `node.left = TrimBST(node.left, low, high);`
     - `node.right = TrimBST(node.right, low, high);`
   - Return `node`.

---

### 1.4 ⚙️ Core Operations Deep-Dive: Hibbard 3-Case Deletion & Successor Splicing

#### Dimension 1: Operation Contract & Big-O Bounds

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                HIBBARD DELETION CONTRACT SPECIFICATION                            │
├───────────────┬───────────────────────────────┬───────────────────────────────────┬───────────────┤
│ CASE          │ PRECONDITIONS                 │ POSTCONDITIONS / GUARANTEES       │ TIME & SPACE  │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ Case 1 (Leaf) │ node.Left == null &&          │ Parent pointer to node set null;  │ Time: O(H)    │
│               │ node.Right == null            │ node garbage collected; BST valid.│ Space: O(H)   │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ Case 2        │ Exactly one child non-null    │ Sole child grafted directly to    │ Time: O(H)    │
│ (Single Child)│ (node.Left ^ node.Right)      │ parent; node unlinked; BST valid. │ Space: O(H)   │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ Case 3        │ Both children non-null;       │ Successor key promoted to node;   │ Time: O(H)    │
│ (Two Children)│ node.Left != null && Right !=0│ successor deleted via Case 1 or 2.│ Space: O(H)   │
└───────────────┴───────────────────────────────┴───────────────────────────────────┴───────────────┘
```

- **Time Complexity Bounds:**
  - *Tree Descent:* $O(H)$ comparisons to locate the target node.
  - *Successor Search (Case 3):* $O(H)$ downward traversal to find minimum of right subtree.
  - *Total Time:* Strictly $\Theta(H)$, which is $O(\log N)$ in balanced BSTs and $O(N)$ in skewed degeneracies.
- **Space Complexity:** $\Theta(H)$ recursion stack frames; can be optimized to $\Theta(1)$ auxiliary space with iterative pointer parent tracking.

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
                          ┌──────────────────────────┐
                          │   DeleteNode(node, key)  │
                          └─────────────┬────────────┘
                                        │
                                node == null ?
                                        │
                 ┌──────────────────────┴──────────────────────┐
                 ▼ (YES)                                       ▼ (NO)
            RETURN NULL                             Compare key with node.Value
                                                               │
                 ┌─────────────────────────────────────────────┼─────────────────────────────────────────────┐
                 ▼                                             ▼                                             ▼
          [ key < node.Val ]                            [ key > node.Val ]                            [ key == node.Val ]
                 │                                             │                                       (TARGET LOCATED)
                 ▼                                             ▼                                             │
      node.Left = DeleteNode(...)                   node.Right = DeleteNode(...)                             │
      RETURN node                                   RETURN node                                               │
                                                               ┌─────────────────────────────────────────────┴──────────────────┐
                                                               ▼                                                                ▼
                                                node.Left == null ?                                             Both Children Non-Null ?
                                                RETURN node.Right (Case 1 or 2)                                 (CASE 3: SUCCESSOR SPLICING)
                                                               │ (node.Left != null)                                            │
                                                node.Right == null ?                                                            ▼
                                                RETURN node.Left (Case 2)                                       s = FindMin(node.Right)
                                                                                                                node.Value = s.Value
                                                                                                                node.Right = DeleteNode(node.Right, s.Value)
                                                                                                                RETURN node
```

1. **Recursive Execution Protocol:**
   - **Step 1 (Descent Phase):** If `key < node.Value`, assign `node.Left = DeleteNode(node.Left, key)`. If `key > node.Value`, assign `node.Right = DeleteNode(node.Right, key)`. Return `node`.
   - **Step 2 (Case 1 & 2 Short-Circuit):** If `key == node.Value`:
     - If `node.Left == null`: return `node.Right` (handles leaf returning null, or single right child).
     - If `node.Right == null`: return `node.Left` (handles single left child).
   - **Step 3 (Case 3 Successor Promotion):** When both children exist:
     - Find successor: `s = GetMin(node.Right)` (walk left from `node.Right`).
     - Copy payload: `node.Value = s.Value`.
     - Splice successor out of right subtree: `node.Right = DeleteNode(node.Right, s.Value)`.
     - Return `node`.

---

#### Dimension 3: Visual ASCII State Transitions (Case 3 Pointer Rewiring)

```
SCENARIO: Delete Root [ 5 ] (Two Children) in BST

STEP 1: BEFORE DELETION (Target Located; Find Successor)
                 [ 5 ]* (Target to delete)
                /     \
            [ 3 ]     [ 8 ]
           /     \    /   \
         [ 2 ]  [ 4 ][ 6 ] [ 9 ]
                        \
                        [ 7 ]
         In-order successor of 5 is [ 6 ] (minimum of right subtree).

STEP 2: MICRO-MUTATION 1 (PAYLOAD PROMOTION)
         Copy successor value (6) into target node (5):
                 [ 6 ] (New Value!)
                /     \
            [ 3 ]     [ 8 ]
           /     \    /   \
         [ 2 ]  [ 4 ][ 6 ]* [ 9 ]  <── Now delete duplicate [ 6 ] from right!
                        \
                        [ 7 ]

STEP 3: MICRO-MUTATION 2 (BYPASS SUCCESSOR VIA CASE 2)
         Because 6 has no left child, 8.Left adopts 6.Right directly:
                 [ 6 ]
                /     \
            [ 3 ]     [ 8 ]
           /     \    /   \
         [ 2 ]  [ 4 ][ 7 ] [ 9 ]  <── [ 7 ] grafted directly to [ 8 ]! [ 6 ] unlinked.
```

---

#### Dimension 4: Invariant Preservation Proof

**Theorem (Global Invariant Preservation under Successor Substitution):**
Replacing $u.\text{Value}$ with $s.\text{Value} = \min(\text{RightSubtree}(u))$ and deleting $s$ strictly preserves the global BST ordering property across all nodes in the tree.

*Proof:*
1. **Left Subtree Invariance:**
   Prior to deletion, $\forall v \in \text{LeftSubtree}(u), v.\text{Value} < u.\text{Value}$.
   Because $s \in \text{RightSubtree}(u)$, we have $u.\text{Value} < s.\text{Value}$.
   By transitivity:
   $$\forall v \in \text{LeftSubtree}(u), v.\text{Value} < u.\text{Value} < s.\text{Value}$$
   Thus, all keys in the left subtree remain strictly smaller than the newly promoted key $s.\text{Value}$.

2. **Right Subtree Invariance:**
   By definition of minimum:
   $$\forall w \in \text{RightSubtree}(u) \setminus \{s\}, w.\text{Value} > s.\text{Value}$$
   Because $s$ is deleted from the right subtree, all remaining nodes in the right subtree are strictly greater than $s.\text{Value}$.

3. **Successor Deletion Simplicity:**
   By the Successor Left-Child Invariant (Section 1.2), $s.\text{Left} == \text{null}$.
   Deleting $s$ from $\text{RightSubtree}(u)$ only ever triggers Case 1 (if $s.\text{Right} == \text{null}$) or Case 2 (if $s.\text{Right} \ne \text{null}$).
   Neither case can induce a secondary recursive Case 3 deletion.
   Therefore, the tree structure is guaranteed to satisfy the BST invariant globally. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Scenario | Input Condition | Algorithmic Flow | Guarantee |
| :--- | :--- | :--- | :--- |
| **Deleting Root Node (Leaf)** | $N = 1$, delete root | Returns `null` | Tree becomes empty; zero dangling references |
| **Deleting Root Node (Two Children)** | Root has left and right | Successor promoted to root; right subtree rewired | New root retains global sorted invariant |
| **Successor is Direct Right Child** | `node.Right.Left == null` | `node.Right` is promoted; `node.Right` becomes `node.Right.Right` | Handled seamlessly without extra branch |
| **Successor Has Right Subtree** | $s.\text{Right} \ne null$ | $s.\text{Right}$ adopted by $s$'s parent left pointer | Zero orphaned nodes; no data loss |
| **Key Absent from Tree** | Key not in BST | Traversal reaches `null`; returns original tree | Tree unmodified; safe runtime return |

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container Extensions

Below is the complete `BinarySearchTree<T>` container extended with production-grade recursive and iterative 3-case deletion, complete with memory reference cleanup:

```csharp
using System;
using System.Collections.Generic;

namespace BstFundamentals
{
    public class BinarySearchTreeDeletionExtensions<T> where T : IComparable<T>
    {
        public BstNode<T>? Root { get; set; }
        public int Count { get; private set; }

        /// <summary>
        /// Approach 1: Functional Recursive 3-Case Hibbard Deletion.
        /// Rewires parent pointers seamlessly using recursive return values.
        /// Time Complexity: O(H).
        /// Auxiliary Space: O(H) call stack frames.
        /// </summary>
        public bool Remove(T value)
        {
            if (value == null) throw new ArgumentNullException(nameof(value));

            int initialCount = Count;
            Root = DeleteRecursive(Root, value);
            return Count < initialCount;
        }

        private BstNode<T>? DeleteRecursive(BstNode<T>? node, T value)
        {
            if (node == null) return null;

            int cmp = value.CompareTo(node.Value);

            if (cmp < 0)
            {
                node.Left = DeleteRecursive(node.Left, value);
            }
            else if (cmp > 0)
            {
                node.Right = DeleteRecursive(node.Right, value);
            }
            else
            {
                // Target Node Found! Execute 3-Case Deletion:
                Count--;

                // Case 1: Leaf Node
                if (node.Left == null && node.Right == null)
                {
                    return null;
                }

                // Case 2: One Child (Left is null, Right exists)
                if (node.Left == null)
                {
                    return node.Right;
                }

                // Case 2: One Child (Right is null, Left exists)
                if (node.Right == null)
                {
                    return node.Left;
                }

                // Case 3: Two Children
                // Find in-order successor (minimum in right subtree)
                BstNode<T> successor = FindMin(node.Right);

                // Overwrite current node's value with successor's value
                node.Value = successor.Value;

                // Recursively delete successor from right subtree (guaranteed Case 1 or 2)
                node.Right = DeleteRecursive(node.Right, successor.Value);

                // Re-increment Count because the inner recursive call will decrement Count again
                Count++;
            }

            return node;
        }

        /// <summary>
        /// Approach 2: Strictly Iterative In-Place Pointer Rewiring.
        /// Zero stack frames; completely avoids recursion limits.
        /// Time Complexity: O(H).
        /// Auxiliary Space: Strictly O(1).
        /// </summary>
        public bool RemoveIterative(T value)
        {
            if (value == null || Root == null) return false;

            BstNode<T>? curr = Root;
            BstNode<T>? parent = null;

            // Step 1: Locate target node and its parent
            while (curr != null && curr.Value.CompareTo(value) != 0)
            {
                parent = curr;
                curr = value.CompareTo(curr.Value) < 0 ? curr.Left : curr.Right;
            }

            if (curr == null) return false; // Value not found

            // Step 2: Handle Case 3 (Two Children) by reducing to Case 1 or 2
            if (curr.Left != null && curr.Right != null)
            {
                // Find in-order successor and its parent
                BstNode<T> succParent = curr;
                BstNode<T> succ = curr.Right;

                while (succ.Left != null)
                {
                    succParent = succ;
                    succ = succ.Left;
                }

                // Copy successor value to current node
                curr.Value = succ.Value;

                // Now target to physically delete is 'succ'
                curr = succ;
                parent = succParent;
            }

            // Step 3: Handle Case 1 (Leaf) & Case 2 (Single Child) for node 'curr'
            BstNode<T>? replacement = curr.Left ?? curr.Right;

            if (parent == null)
            {
                // Deleting root node
                Root = replacement;
            }
            else if (parent.Left == curr)
            {
                parent.Left = replacement;
            }
            else
            {
                parent.Right = replacement;
            }

            // Sever deleted node pointers to prevent memory loitering
            curr.Left = null;
            curr.Right = null;
            Count--;

            return true;
        }

        private BstNode<T> FindMin(BstNode<T> node)
        {
            while (node.Left != null) node = node.Left;
            return node;
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 The Knuth-Hibbard Deletion Asymmetry Theorem

In 1962, Thomas C. Hibbard introduced the standard 3-case BST deletion algorithm. For decades, computer scientists assumed that performing random insertions and Hibbard deletions on a BST preserved average $O(\log N)$ height.

> **Theorem (Knuth-Hibbard Asymmetry Theorem):**
> Successive random insertions and Hibbard deletions that consistently replace two-child nodes with their **in-order successor** do *not* leave trees randomly distributed. Instead, they systematically introduce **left-heavy skew**, causing average tree height to degenerate from $\Theta(\log N)$ to $\mathbf{\Theta(\sqrt{N})}$.
>
> **Mathematical Intuition:**
> 1. In Case 3, the successor is always chosen from the **right subtree**.
> 2. The successor is deleted from the right subtree, reducing the size of the right subtree by 1.
> 3. The left subtree is left completely untouched.
> 4. Over thousands of random delete/insert cycles, right subtrees become statistically shorter than left subtrees.
> 5. Donald Knuth proved in *The Art of Computer Programming (Vol. 3)* that after $O(N^2)$ operations, the height degrades to $\Theta(\sqrt{N})$.

```
Symmetric Initial Tree               After 10,000 Hibbard Deletions (Left Skew)
           [ 50 ]                                    [ 50 ]
         /        \                                 /      \
      [ 25 ]    [ 75 ]                           [ 25 ]   [ 60 ]
      /    \    /    \                           /    \        \
   [ 10 ] [ 35 ][ 60 ][ 90 ]                  [ 10 ] [ 35 ]   [ 75 ]
                                              /
                                           [ 5 ]
```

**Architectural Countermeasure:**
To eliminate Hibbard skew, production plain BSTs toggle between the in-order successor and the in-order predecessor on alternating deletions (or randomly with probability $p = 0.5$). For absolute worst-case guarantees, **self-balancing trees (AVL / Red-Black)** must be used.

---

### 3.2 Time & Space Complexity Analysis

| Algorithm Phase | Best Case (Balanced) | Average Case (Random) | Worst Case (Skewed) | Auxiliary Space |
| :--- | :--- | :--- | :--- | :--- |
| **Locating Node to Delete** | $\Theta(1)$ (Root) | $\Theta(\log N)$ | $\Theta(N)$ | $O(1)$ Iterative / $O(H)$ Recursive |
| **Finding Successor (Case 3)**| $\Theta(1)$ | $\Theta(\log N)$ | $\Theta(N)$ | $O(1)$ |
| **Total Deletion Time ([LC 450])**| $\Theta(1)$ | $\Theta(\log N)$ | $\Theta(N)$ | $O(1)$ Iterative / $O(H)$ Recursive |
| **Range Trimming ([LC 669])** | $\Theta(N)$ | $\Theta(N)$ | $\Theta(N)$ | $O(H)$ Stack Frames |

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 [LeetCode 450] Delete Node in a BST

```csharp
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

    public static class BstDeletionSolution
    {
        /// <summary>
        /// Deletes a node with the given key from a BST.
        /// Time Complexity: O(H).
        /// Auxiliary Space: O(H) recursion stack.
        /// </summary>
        public static TreeNode? DeleteNode(TreeNode? root, int key)
        {
            if (root == null) return null;

            if (key < root.val)
            {
                root.left = DeleteNode(root.left, key);
            }
            else if (key > root.val)
            {
                root.right = DeleteNode(root.right, key);
            }
            else
            {
                // Target Node Found!
                // Case 1 & 2: At most one child
                if (root.left == null) return root.right;
                if (root.right == null) return root.left;

                // Case 3: Two children
                // Find in-order successor (smallest in right subtree)
                TreeNode successor = GetMin(root.right);

                // Overwrite value
                root.val = successor.val;

                // Delete successor from right subtree
                root.right = DeleteNode(root.right, successor.val);
            }

            return root;
        }

        private static TreeNode GetMin(TreeNode node)
        {
            while (node.left != null) node = node.left;
            return node;
        }
    }
}
```

---

### 4.2 [LeetCode 669] Trim a Binary Search Tree

```csharp
namespace BstFundamentals
{
    public static class BstTrimmingSolution
    {
        /// <summary>
        /// Trims BST so that all node values lie within [low, high].
        /// Time Complexity: Strictly O(N) visiting each valid node once.
        /// Auxiliary Space: O(H) recursion call stack.
        /// </summary>
        public static TreeNode? TrimBST(TreeNode? root, int low, int high)
        {
            if (root == null) return null;

            // If root value is strictly less than low:
            // All nodes in left subtree are also < low, so prune root + left subtree!
            if (root.val < low)
            {
                return TrimBST(root.right, low, high);
            }

            // If root value is strictly greater than high:
            // All nodes in right subtree are also > high, so prune root + right subtree!
            if (root.val > high)
            {
                return TrimBST(root.left, low, high);
            }

            // Root value is valid; trim left and right subtrees recursively
            root.left = TrimBST(root.left, low, high);
            root.right = TrimBST(root.right, low, high);

            return root;
        }
    }
}
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 1: Symmetric Deletion with In-Order Predecessor
- **Problem:** Implement BST deletion replacing Case 3 nodes with their **in-order predecessor** instead of successor.
- **Hint:** In Case 3, find the maximum node in the left subtree: `TreeNode pred = GetMax(root.left)`. Set `root.val = pred.val`, then delete `pred.val` from the left subtree: `root.left = DeleteNode(root.left, pred.val)`.
- **Target Complexity:** Time: $O(H)$, Auxiliary Space: $O(H)$.

### Exercise 2: Split BST ([LeetCode 776])
- **Problem:** Given root of BST and target integer $V$, split the tree into two subtrees: one with values $\le V$ and one with values $> V$.
- **Hint:** If `root.val <= V`, `root` and its entire left subtree belong to the $\le V$ tree. Recurse on `root.right` to split it into two subtrees: `[rightSmall, rightLarge]`. Set `root.right = rightSmall`, and return `[root, rightLarge]`.
- **Target Complexity:** Time: $O(H)$, Auxiliary Space: $O(H)$.

### Exercise 3: Prune BST Leaf Nodes Not Satisfying Condition
- **Problem:** Remove all leaf nodes whose value is an odd integer.
- **Hint:** Use bottom-up postorder traversal: `root.left = Prune(root.left); root.right = Prune(root.right);`. After children are pruned, check if `root` has now become a leaf (`left == null && right == null`) and is odd (`root.val % 2 != 0`). If so, return `null`.
- **Target Complexity:** Time: $O(N)$, Auxiliary Space: $O(H)$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### Real-World Systems Design: B+ Tree Page Reclamation in Database Engines

In relational database storage engines (PostgreSQL, MySQL InnoDB, SQLite), table rows are stored inside B+ Tree leaf pages (typically 4KB or 16KB blocks on disk):

```
       B+ Tree Internal Node [ Page 10 ]
                 /            \
     [ Leaf Page 1 ]         [ Leaf Page 2 ]
     Keys: [ 10, 20 ]        Keys: [ 30, 40, 50, 60 ]
```

When a SQL `DELETE` statement executes:
1. **Mark as Deleted:** The storage engine removes the key from the leaf page.
2. **Page Underflow Threshold:** If the leaf page's data volume falls below a fixed threshold (e.g. 50% capacity), the engine cannot leave empty disk blocks wasted.
3. **Redistribution or Sibling Merge:**
   - **Borrow Key:** If the sibling page has excess keys, borrow a key (like BST successor rotation).
   - **Merge Pages:** If the sibling page is also underfilled, merge both pages into a single 4KB page and delete the separator key from the parent index node (recursive deletion up the tree).

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: The Successor Left-Child Guarantee
**Question:** In Case 3 of BST deletion, why is the in-order successor strictly guaranteed to have NO left child (`successor.left == null`)?
<details>
<summary><b>View Architectural Answer</b></summary>

The in-order successor of node $u$ is defined as the node with the minimum value in $u$'s right subtree. 
To find the minimum value in any binary search tree, we start at the subtree root and walk repeatedly left: `while (curr.left != null) curr = curr.left;`.
The loop terminates only when `curr.left == null`.
If the successor had a left child, that left child would contain a value strictly smaller than the successor, which contradicts that the successor was the minimum element in that right subtree. Therefore, `successor.left` is guaranteed to be `null`.
</details>

---

### Checkpoint 2: Value Overwriting vs. Pointer Rewiring in Production Systems
**Question:** In [LeetCode 450], Case 3 is commonly implemented as:
```csharp
root.val = successor.val;
root.right = DeleteNode(root.right, successor.val);
```
Why is this key-overwriting pattern considered an anti-pattern in production systems with object identity or concurrency?
<details>
<summary><b>View Architectural Answer</b></summary>

1. **Object Identity & Reference Mutation:** If external callers hold references to the `successor` node or the `root` node, overwriting `root.val` mutates the identity of an existing object without notifying callers.
2. **Heavy Payload Copies:** If each node contains a large payload object (e.g. 100KB struct or domain entity), copying values incurs memory copies.
3. **Concurrent Tree Synchronization:** In lock-free or fine-grained locking BSTs (e.g. concurrent database indexes), modifying a node's key in-place while readers are concurrently searching breaks reader invariants. Physical pointer splicing of the successor node preserves object identity and immutability.
</details>

---

### Checkpoint 3: The Knuth-Hibbard Left-Skew Phenomenon
**Question:** If a plain BST undergoes 100,000 random insertions and 100,000 Hibbard deletions, why does the tree degenerate into a left-skewed shape with height $\Theta(\sqrt{N})$ instead of remaining $O(\log N)$?
<details>
<summary><b>View Architectural Answer</b></summary>

Hibbard deletion is structurally asymmetric. Whenever a two-child node is deleted, the algorithm always removes the in-order successor from the **right subtree**. Over time, this consistently removes nodes from right subtrees while leaving left subtrees untouched. 
Statistically, right branches become shorter, while left branches grow progressively deeper. As proven by Donald Knuth, this structural asymmetry degrades average path length from $O(\log N)$ to $\Theta(\sqrt{N})$.
</details>

---

### Checkpoint 4: Range Trimming Pruning Completeness
**Question:** In [LeetCode 669], when `root.val < low`, why is it mathematically safe to discard the entire left subtree without inspecting any of its nodes?
<details>
<summary><b>View Architectural Answer</b></summary>

By the Global BST Invariant, for any node $u$, every node $v$ in its left subtree satisfies $\text{val}(v) < \text{val}(u)$.
If $\text{val}(u) < low$, then by transitivity:
$$\forall v \in \text{LeftSubtree}(u): \text{val}(v) < \text{val}(u) < low$$
Every single descendant in the left subtree is strictly less than $low$. None of them can ever satisfy the range condition $[low, high]$. Therefore, the entire left subtree can be pruned in $O(1)$ operations.
</details>

---

### Daily Mastery Checklist
- [x] Mastered the 3 topological cases of the Hibbard Deletion Algorithm ([LeetCode 450]).
- [x] Formally proved the Successor Left-Child Nullity Invariant ($s.left == null$).
- [x] Implemented recursive rewiring and iterative pointer splicing for BST deletion.
- [x] Solved Subtree Range Trimming ([LeetCode 669]) in $O(N)$ time and $O(H)$ space.
- [x] Analyzed the Knuth-Hibbard Asymmetry Theorem and understood why plain BSTs degenerate to $\Theta(\sqrt{N})$.
- [x] Connected BST deletion to database B+ Tree underflow page merges.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 087 (Week 13)` |
| **Title** | Week 13 — Day 87: BST 3-Case Node Deletion & In-Place Structural Rewiring |
| **Phase / Week** | Phase 04 Bst And Advanced Trees — Week 13 Binary Search Tree Architecture |
| **Direct Prerequisite** | [day-086-bst-search-insertion-successor-predecessor](day-086-bst-search-insertion-successor-predecessor.md) |
| **Primary Concrete Artifacts** | `BinarySearchTreeDeletionExtensions<T>`, `TreeNode`, `BstDeletionSolution`, `BstTrimmingSolution` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `BinarySearchTreeDeletionExtensions<T>`, `TreeNode`, `BstDeletionSolution`, `BstTrimmingSolution`.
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
| **Baseline Comparison** | Benchmark custom `BinarySearchTreeDeletionExtensions<T>`, `TreeNode`, `BstDeletionSolution`, `BstTrimmingSolution` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use B-tree / flat node-block fanout (e.g., 16–64 keys per cache-aligned node) or compressed Radix/Patricia Trie to reduce pointer chasing and memory footprint.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
