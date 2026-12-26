---
title: "Week 36 — Day 247: Tree DP Foundations: Postorder Subtree Aggregation, Tree Diameter, Maximum Path Sum & House Robber III"
---

# Week 36 — Day 247: Tree DP Foundations: Postorder Subtree Aggregation, Tree Diameter, Maximum Path Sum & House Robber III

---

## 1. TEACH: Tree Acyclicity, Postorder Aggregation & State Tuples

### The Structural Superpower: Trees as Natural Directed Acyclic Graphs

In general graph dynamic programming, determining the order of state evaluation is often the hardest challenge. On arbitrary cyclic graphs, states can form circular dependencies, requiring either system-of-equations solvers (e.g., Gaussian Elimination for Markov chains) or multi-pass relaxation (e.g., Bellman-Ford).

A **tree**, by fundamental mathematical definition, is a connected, undirected graph with exactly $V$ vertices and $V - 1$ edges:
1. **Acyclicity:** There are strictly **zero cycles**.
2. **Unique Paths:** Between any two vertices $u$ and $v$, there exists **exactly one simple path**.
3. **Rooting Transformation:** Choosing any arbitrary vertex $r$ as the "root" imposes a deterministic parent-child hierarchy on every edge, turning the tree into a **Directed Acyclic Graph (DAG)** directed from leaves to root (or root to leaves).

Because a rooted tree is an acyclic DAG, the topological ordering of subproblems is **innately guaranteed** by a standard **Depth-First Search (DFS) Postorder Traversal**:

```
POSTORDER TRAVERSAL DEPENDENCY GUARANTEE:
           [ Parent Node u ]  <--- Evaluated LAST
             /           \
   [ Left Child v1 ]   [ Right Child v2 ]  <--- Evaluated FIRST
         /      \             \
     [Leaf]    [Leaf]        [Leaf]  <--- Base Cases
```

A parent node $u$ is visited in the postorder step **if and only if** the dynamic programming states for all of its children have been completely evaluated and frozen. 

Furthermore, unlike general graph traversals, **Tree DP requires zero visited hash sets or boolean arrays**. Because each child has exactly one parent, passing the parent reference `(TreeNode curr, TreeNode parent)` or following binary tree left/right pointers guarantees that the traversal never retreats backwards.

---

### Multi-Dimensional State Tuples: Avoiding Global State Pollution

A common anti-pattern among junior engineers is storing intermediate Tree DP states in global variables or static dictionaries (`Dictionary<TreeNode, int>`). This creates:
1. Heap allocation overhead and garbage collection pauses.
2. Thread-safety hazards in concurrent environments.
3. Cache-unfriendly pointer hopping across heap memory.

**The State Tuple Pattern:**
In modern idiomatic Tree DP (especially in C# with value tuples `(int A, int B)` or `readonly record struct`), the recursive function returns a **multi-dimensional state vector** directly up the call stack:

$$\text{Dfs}(u) \implies \langle S_1(u), \, S_2(u), \, \dots, \, S_k(u) \rangle$$

Because C# value tuples are allocated directly on the thread's execution stack, this pattern achieves **zero heap allocation** during the entire tree traversal.

---

### Case Study: Maximum Independent Set on Trees ([LeetCode 337] House Robber III)

In graph theory, an **Independent Set** is a subset of vertices such that no two vertices in the subset share an edge. The Maximum Weight Independent Set problem is NP-hard on general graphs, but on trees it is solvable in strictly $\mathcal{O}(N)$ linear time via Tree DP.

In [LeetCode 337], a thief cannot rob two directly linked houses (parent and child). We wish to maximize total loot.

At any node $u$, we define a 2-dimensional state tuple:
$$\text{State}(u) = \langle \text{rob}(u), \, \text{notRob}(u) \rangle$$

- $\text{rob}(u)$: The maximum loot obtainable from the subtree rooted at $u$, **given that node $u$ IS robbed.**
- $\text{notRob}(u)$: The maximum loot obtainable from the subtree rooted at $u$, **given that node $u$ IS NOT robbed.**

#### Postorder Transitions
Let node $u$ have left child $L$ and right child $R$. Recursively compute:
$$\langle \text{rob}_L, \, \text{notRob}_L \rangle = \text{Dfs}(u.\text{left})$$
$$\langle \text{rob}_R, \, \text{notRob}_R \rangle = \text{Dfs}(u.\text{right})$$

Now evaluate transitions for node $u$:

1. **If node $u$ is robbed:**
   Neither child $L$ nor child $R$ can be robbed. The thief *must* take the $\text{notRob}$ states from both subtrees:
   $$\mathbf{rob}(u) = u.\text{val} + \text{notRob}_L + \text{notRob}_R$$

2. **If node $u$ is NOT robbed:**
   Children $L$ and $R$ are completely unrestricted! For each child independently, the thief can choose whether robbing or not robbing that child yields higher loot:
   $$\mathbf{notRob}(u) = \max(\text{rob}_L, \, \text{notRob}_L) + \max(\text{rob}_R, \, \text{notRob}_R)$$

The base case for a null node is trivially $\langle 0, 0 \rangle$.
At the root of the tree, the overall maximum loot is:
$$\text{MaxLoot} = \max(\text{rob}(\text{root}), \, \text{notRob}(\text{root}))$$

Time Complexity: $\mathcal{O}(N)$ (every node visited exactly once).
Space Complexity: $\mathcal{O}(H)$ stack frames, where $H$ is tree height.

---

### The Branch Extension vs. Turning Arch Invariant ([LeetCode 124] & [LeetCode 543])

In tree path optimization problems, candidates frequently conflate two fundamentally different paths:

```
          [ Ancestor ]
               |
         [ Current Node u ]
           /           \
     [ Left Branch ]   [ Right Branch ]
```

1. **The Turning Arch (Global Candidate):**
   A path that travels up the left subtree, passes through current node $u$, and travels down the right subtree. 
   - This path **turns** at node $u$.
   - **Crucial Rule:** This turning path can **never** be extended upward to node $u$'s parent, because a simple graph path cannot branch into a "T" or "Y" shape!
   - Therefore, the turning path only updates a **global running maximum**.

2. **The Branch Extension (Return to Parent):**
   The path that the parent node can actually use to extend its own path.
   - The parent can only choose **at most one** child branch (either left or right).
   - Therefore, the recursive function must return **only a single linear branch**:
     $$\text{BranchReturn}(u) = u.\text{val} + \max(0, \, \max(\text{leftBranch}, \, \text{rightBranch}))$$

---

## 2. IMPLEMENT: Production-Grade Tree DP Engine (.NET 8+)

Below is the complete, self-contained C# (.NET 8+) implementation container housing `TreeDpEngine`. It provides:
1. `Rob`: [LeetCode 337] House Robber III via zero-allocation value tuples.
2. `MaxPathSum`: [LeetCode 124] Binary Tree Maximum Path Sum with negative-gain branch pruning.
3. `DiameterOfBinaryTree`: [LeetCode 543] Diameter of Binary Tree.
4. `TreeDiameterNary`: Generalization to arbitrary unrooted $N$-ary trees using adjacency lists.
5. Self-validating test harness in `Main()` with rich assertions.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace DynamicProgramming.TreeDP
{
    /// <summary>
    /// Definition for a binary tree node used across standard Tree DP problems.
    /// </summary>
    public sealed class TreeNode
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

    /// <summary>
    /// Production-grade Tree Dynamic Programming Engine implementing postorder aggregations,
    /// independent sets, maximum path sums, and tree diameters.
    /// </summary>
    public static class TreeDpEngine
    {
        // ====================================================================
        // SECTION A: HOUSE ROBBER III (LeetCode 337 - Independent Set)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 337 (House Robber III): Maximum loot from binary tree
        /// where adjacent parent-child nodes cannot be robbed together.
        /// Uses zero-heap-allocation value tuples (int Rob, int NotRob).
        /// Complexity: O(N) time, O(H) stack memory.
        /// </summary>
        /// <param name="root">Root of the binary tree.</param>
        /// <returns>Maximum loot obtainable.</returns>
        public static int Rob(TreeNode? root)
        {
            var (rob, notRob) = DfsRob(root);
            return Math.Max(rob, notRob);
        }

        private static (int Rob, int NotRob) DfsRob(TreeNode? node)
        {
            if (node == null)
            {
                return (0, 0);
            }

            // Postorder traversal: evaluate subtrees first
            var (leftRob, leftNotRob) = DfsRob(node.left);
            var (rightRob, rightNotRob) = DfsRob(node.right);

            // Choice 1: Rob this node -> children cannot be robbed
            int robThis = node.val + leftNotRob + rightNotRob;

            // Choice 2: Do not rob this node -> children can be robbed or not robbed independently
            int notRobThis = Math.Max(leftRob, leftNotRob) + Math.Max(rightRob, rightNotRob);

            return (robThis, notRobThis);
        }

        // ====================================================================
        // SECTION B: BINARY TREE MAXIMUM PATH SUM (LeetCode 124)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 124 (Binary Tree Maximum Path Sum):
        /// Finds the maximum path sum between any two nodes in a non-empty binary tree.
        /// Complexity: O(N) time, O(H) stack memory.
        /// </summary>
        /// <param name="root">Root of the binary tree.</param>
        /// <returns>Global maximum path sum.</returns>
        public static int MaxPathSum(TreeNode? root)
        {
            ArgumentNullException.ThrowIfNull(root);

            int globalMax = int.MinValue;
            DfsMaxPath(root, ref globalMax);
            return globalMax;
        }

        /// <summary>
        /// Returns the maximum single-branch path sum extendable to the parent,
        /// while updating globalMax with any turning path through this node.
        /// </summary>
        private static int DfsMaxPath(TreeNode? node, ref int globalMax)
        {
            if (node == null)
            {
                return 0;
            }

            // Postorder traversal: compute branch gains from left and right children
            // Clamp negative branch sums to 0 (ignoring negative subtrees)
            int leftGain = Math.Max(0, DfsMaxPath(node.left, ref globalMax));
            int rightGain = Math.Max(0, DfsMaxPath(node.right, ref globalMax));

            // Turning arch path through the current node:
            int currentArchSum = node.val + leftGain + rightGain;
            if (currentArchSum > globalMax)
            {
                globalMax = currentArchSum;
            }

            // Return to parent: can only extend ONE branch upward
            return node.val + Math.Max(leftGain, rightGain);
        }

        // ====================================================================
        // SECTION C: DIAMETER OF BINARY TREE (LeetCode 543)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 543 (Diameter of Binary Tree):
        /// Computes the length of the longest path between any two nodes (measured in edges).
        /// Complexity: O(N) time, O(H) stack memory.
        /// </summary>
        public static int DiameterOfBinaryTree(TreeNode? root)
        {
            if (root == null) return 0;

            int maxDiameter = 0;
            DfsDiameter(root, ref maxDiameter);
            return maxDiameter;
        }

        private static int DfsDiameter(TreeNode? node, ref int maxDiameter)
        {
            if (node == null)
            {
                return 0;
            }

            int leftDepth = DfsDiameter(node.left, ref maxDiameter);
            int rightDepth = DfsDiameter(node.right, ref maxDiameter);

            // Path length turning at node: sum of left and right depths (measured in edges)
            int currentDiameter = leftDepth + rightDepth;
            if (currentDiameter > maxDiameter)
            {
                maxDiameter = currentDiameter;
            }

            // Return height (node count) to parent
            return 1 + Math.Max(leftDepth, rightDepth);
        }

        // ====================================================================
        // SECTION D: GENERAL UNROOTED N-ARY TREE DIAMETER
        // ====================================================================

        /// <summary>
        /// Computes the diameter of an arbitrary unrooted N-ary tree given as an edge list.
        /// Arbitrarily roots the tree at node 0 and evaluates postorder diameter in a single DFS pass.
        /// Complexity: O(N) time, O(N) space.
        /// </summary>
        public static int TreeDiameterNary(int n, int[][] edges)
        {
            if (n <= 1) return 0;

            // Build adjacency list
            List<int>[] adj = new List<int>[n];
            for (int i = 0; i < n; i++) adj[i] = new List<int>();

            foreach (var edge in edges)
            {
                adj[edge[0]].Add(edge[1]);
                adj[edge[1]].Add(edge[0]);
            }

            int maxDiameter = 0;
            DfsNary(0, -1, adj, ref maxDiameter);
            return maxDiameter;
        }

        private static int DfsNary(int u, int parent, List<int>[] adj, ref int maxDiameter)
        {
            // Maintain top two maximum branch depths from children
            int max1 = 0;
            int max2 = 0;

            foreach (int v in adj[u])
            {
                if (v == parent) continue; // Avoid back-edge to parent

                int depth = DfsNary(v, u, adj, ref maxDiameter);

                if (depth > max1)
                {
                    max2 = max1;
                    max1 = depth;
                }
                else if (depth > max2)
                {
                    max2 = depth;
                }
            }

            // Path turning at node u combines the top two deepest branches
            if (max1 + max2 > maxDiameter)
            {
                maxDiameter = max1 + max2;
            }

            return 1 + max1;
        }

        // ====================================================================
        // SECTION E: VERIFICATION HARNESS & TEST SUITE
        // ====================================================================

        public static void Main()
        {
            Console.WriteLine("Executing TreeDpEngine verification suite...");

            // 1. House Robber III Verification
            // Tree 1: [3, 2, 3, null, 3, null, 1]
            //       3
            //      / \
            //     2   3
            //      \   \
            //       3   1
            // Rob 3 + 3 + 1 = 7
            var t1 = new TreeNode(3,
                new TreeNode(2, null, new TreeNode(3)),
                new TreeNode(3, null, new TreeNode(1))
            );
            Debug.Assert(Rob(t1) == 7, $"Tree 1 loot must be 7, got {Rob(t1)}");

            // Tree 2: [3, 4, 5, 1, 3, null, 1]
            //       3
            //      / \
            //     4   5
            //    / \   \
            //   1   3   1
            // Rob 4 + 5 = 9
            var t2 = new TreeNode(3,
                new TreeNode(4, new TreeNode(1), new TreeNode(3)),
                new TreeNode(5, null, new TreeNode(1))
            );
            Debug.Assert(Rob(t2) == 9, $"Tree 2 loot must be 9, got {Rob(t2)}");

            // 2. Binary Tree Maximum Path Sum Verification
            // Tree 3: [1, 2, 3] -> 1 + 2 + 3 = 6
            var t3 = new TreeNode(1, new TreeNode(2), new TreeNode(3));
            Debug.Assert(MaxPathSum(t3) == 6, $"Tree 3 max path must be 6, got {MaxPathSum(t3)}");

            // Tree 4: [-10, 9, 20, null, null, 15, 7] -> 15 + 20 + 7 = 42
            var t4 = new TreeNode(-10,
                new TreeNode(9),
                new TreeNode(20, new TreeNode(15), new TreeNode(7))
            );
            Debug.Assert(MaxPathSum(t4) == 42, $"Tree 4 max path must be 42, got {MaxPathSum(t4)}");

            // Tree 5: All negative values [-3] -> -3
            var t5 = new TreeNode(-3);
            Debug.Assert(MaxPathSum(t5) == -3, $"Single negative node must yield -3, got {MaxPathSum(t5)}");

            // 3. Diameter of Binary Tree Verification
            // Tree 6: [1, 2, 3, 4, 5] -> 3 edges (path: 4 - 2 - 1 - 3 or 5 - 2 - 1 - 3)
            var t6 = new TreeNode(1,
                new TreeNode(2, new TreeNode(4), new TreeNode(5)),
                new TreeNode(3)
            );
            Debug.Assert(DiameterOfBinaryTree(t6) == 3, $"Tree 6 diameter must be 3, got {DiameterOfBinaryTree(t6)}");

            // 4. General N-ary Tree Diameter Verification
            // Edges: [[0, 1], [0, 2], [2, 3], [2, 4], [2, 5]]
            // Longest path: 1 - 0 - 2 - 3 (length 3 edges)
            int[][] naryEdges = new int[][]
            {
                new[] { 0, 1 },
                new[] { 0, 2 },
                new[] { 2, 3 },
                new[] { 2, 4 },
                new[] { 2, 5 }
            };
            int naryDiam = TreeDiameterNary(6, naryEdges);
            Debug.Assert(naryDiam == 3, $"N-ary tree diameter must be 3, got {naryDiam}");

            Console.WriteLine("All TreeDpEngine assertions verified successfully.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic Invariants & The 5-Dimension Staff Deep-Dive

### Invariant 1: Postorder Subtree Independence (The Cut-and-Paste Proof)

Why does evaluating subtrees in postorder guarantee global optimality?

**Theorem (Subtree Optimality Isolation):**
Let $T_u$ be the subtree rooted at node $u$. In any valid rooted tree, the vertices of $T_u$ have **strictly zero edges** connecting them to any vertex outside $T_u$, with the sole exception of the single edge connecting $u$ to its parent $p(u)$.

**Proof:**
Suppose there exists an edge connecting some descendant $w \in T_u$ ($w \ne u$) to a vertex $x \notin T_u$. 
Then there exist two distinct simple paths between $w$ and $u$:
1. The path entirely inside $T_u$ climbing from $w$ up to $u$.
2. The path through edge $(w, x)$, through ancestors outside $T_u$, down to $p(u)$, and into $u$.

The existence of two distinct simple paths between $w$ and $u$ implies the presence of a fundamental cycle, which contradicts the axiom that $T$ is an acyclic tree.

Therefore, no descendant in $T_u$ can interact with any node outside $T_u$ except through node $u$. Once node $u$ aggregates the summarized state tuple of its children, the internal structure of $T_u$ can be completely forgotten.

---

### Invariant 2: The Non-Adjacent Partition Invariant (Bipartite Tree Invariant)

Every tree is a **bipartite graph**. That is, its vertices can be partitioned into two disjoint sets $V_{\text{even}}$ and $V_{\text{odd}}$ according to their depth from the root:
$$\text{Depth}(u) \equiv \text{Depth}(v) \pmod 2 \implies (u, v) \notin E$$

In House Robber III, robbing a node prohibits robbing its direct neighbors. The choice to rob node $u$ decouples the problem:
- If $u$ is chosen, all children $v \in \text{children}(u)$ are forced into the non-robbed state: $\text{notRob}(v)$.
- If $u$ is not chosen, each child $v$ is free to optimize its state independently: $\max(\text{rob}(v), \text{notRob}(v))$.

Because the children do not share edges with each other, the maximization distributes across the sum:
$$\sum_{v} \max(\text{rob}(v), \text{notRob}(v)) \equiv \max_{\text{choices}} \left( \sum_{v} \text{choice}(v) \right)$$
This enables strict $\mathcal{O}(N)$ dynamic programming without any combinatorial branching.

---

### Invariant 3: Clamping Negative Path Contributions

In [LeetCode 124] (Maximum Path Sum), nodes can have negative values. 

If a child subtree returns a negative maximum branch gain (e.g., $\text{leftGain} = -5$), adding this child branch to the parent would **reduce** the total path sum. 

**The Clamping Invariant:**
$$\text{EffectiveGain}(v) = \max(0, \, \text{DfsMaxPath}(v))$$

Clamping to $0$ represents the decision to **terminate the path** at the current node rather than extending it into an unprofitable, negative subtree. This ensures that even if all nodes in the tree are negative, the algorithm will correctly select the single largest individual negative node rather than accumulating negative sums.

---

### The 5-Dimension Staff Deep-Dive

| Dimension | General Graph DP | Tree DP with Tuples | Naive Tree Memoization (`Dictionary`) | Re-rooting Tree DP (All-Nodes) |
| :--- | :--- | :--- | :--- | :--- |
| **1. Time Complexity** | $\mathcal{O}(V + E)$ to $\mathcal{O}(V^2)$ depending on cycles. | $\mathbf{\mathcal{O}(N)}$ strict linear. Every edge traversed exactly twice (down and up). | $\mathcal{O}(N)$ amortized, but degraded by hash table lookup constants. | $\mathbf{\mathcal{O}(N)}$ in two DFS passes (Pass 1: Bottom-up, Pass 2: Top-down re-rooting). |
| **2. Auxiliary Space** | $\mathcal{O}(V)$ visited array + $\mathcal{O}(V)$ queue/stack. | $\mathbf{\mathcal{O}(H)}$ call stack frames only. For balanced trees, $\mathcal{O}(\log N)$. | $\mathcal{O}(N)$ heap memory storing nodes and values in hash map. | $\mathcal{O}(N)$ arrays storing subtree and outer-tree metrics. |
| **3. Memory Allocation** | Heavy: queue nodes, adjacency lists, visited sets. | **Zero Heap Allocations:** Value tuples `(int, int)` allocate on CPU stack registers. | High: Thousands of boxing operations and bucket array rehashes. | Low: Fixed-size flat arrays allocated once. |
| **4. Cycle Detection** | Mandatory: visited sets, topological in-degrees, or color states. | **Zero Cycle Checks Needed:** Tree topology guarantees acyclicity ($E = V - 1$). | Zero cycle checks needed. | Zero cycle checks needed. |
| **5. Failure Modes** | Infinite recursion loops if cycle detection is missed. | Deep skewed trees ($N = 10^5$) can cause StackOverflowException in unconfigured CLR stacks. | Memory limits exceeded on large trees due to object overhead. | Complex state subtractions when removing root contribution. |

---

## 4. DEMONSTRATE: Visual State Transitions & Subtree Wavefront Traces

### Trace 1: House Robber III on Tree `[3, 2, 3, null, 3, null, 1]`

Consider the tree structure:
```
         [3]_A
        /     \
    [2]_B     [3]_C
      \         \
      [3]_D     [1]_E
```

#### Step-by-Step Postorder State Wavefront:

1. **Leaf Nodes (Base Cases):**
   - Node D (val = 3):
     - $\text{left} = \text{null} \implies (0, 0)$
     - $\text{right} = \text{null} \implies (0, 0)$
     - $\text{rob}(D) = 3 + 0 + 0 = 3$
     - $\text{notRob}(D) = \max(0,0) + \max(0,0) = 0$
     - **Tuple D:** $\langle 3, 0 \rangle$
   - Node E (val = 1):
     - **Tuple E:** $\langle 1, 0 \rangle$

2. **Intermediate Nodes:**
   - Node B (val = 2):
     - $\text{left} = \text{null} \implies (0, 0)$
     - $\text{right} = \text{Node D} \implies \langle 3, 0 \rangle$
     - $\text{rob}(B) = 2 + 0 + \text{notRob}(D) = 2 + 0 + 0 = 2$
     - $\text{notRob}(B) = \max(0,0) + \max(\text{rob}(D), \text{notRob}(D)) = 0 + \max(3, 0) = 3$
     - **Tuple B:** $\langle 2, 3 \rangle$
   - Node C (val = 3):
     - $\text{left} = \text{null} \implies (0, 0)$
     - $\text{right} = \text{Node E} \implies \langle 1, 0 \rangle$
     - $\text{rob}(C) = 3 + 0 + \text{notRob}(E) = 3 + 0 + 0 = 3$
     - $\text{notRob}(C) = 0 + \max(1, 0) = 1$
     - **Tuple C:** $\langle 3, 1 \rangle$

3. **Root Node A (val = 3):**
   - $\text{left} = \text{Node B} \implies \langle 2, 3 \rangle$
   - $\text{right} = \text{Node C} \implies \langle 3, 1 \rangle$
   - $\text{rob}(A) = 3 + \text{notRob}(B) + \text{notRob}(C) = 3 + 3 + 1 = \mathbf{7}$
   - $\text{notRob}(A) = \max(2, 3) + \max(3, 1) = 3 + 3 = \mathbf{6}$
   - **Tuple A:** $\langle 7, 6 \rangle$

**Final Result:** $\max(\text{rob}(A), \text{notRob}(A)) = \max(7, 6) = \mathbf{7}$.
Optimal Robbery: Rob Node A ($3$), Node D ($3$), and Node E ($1$) $\implies 3 + 3 + 1 = 7$.

---

### Trace 2: Maximum Path Sum on Tree with Negative Root

Consider tree $T$:
```
          [-10]
          /   \
        [9]   [20]
              /  \
            [15]  [7]
```

```
Postorder Traversal Trace:
1. Node 9:
   leftGain = 0, rightGain = 0
   Turning arch: 9 + 0 + 0 = 9 -> globalMax = 9
   Return to parent: 9 + max(0, 0) = 9

2. Node 15:
   leftGain = 0, rightGain = 0
   Turning arch: 15 + 0 + 0 = 15 -> globalMax = 15
   Return to parent: 15

3. Node 7:
   leftGain = 0, rightGain = 0
   Turning arch: 7 + 0 + 0 = 7
   Return to parent: 7

4. Node 20:
   leftGain = max(0, 15) = 15
   rightGain = max(0, 7) = 7
   Turning arch: 20 + 15 + 7 = 42 -> globalMax = 42!
   Return to parent: 20 + max(15, 7) = 20 + 15 = 35

5. Root Node -10:
   leftGain = max(0, 9) = 9
   rightGain = max(0, 35) = 35
   Turning arch: -10 + 9 + 35 = 34 (Does not beat 42)
   Return: -10 + 35 = 25

FINAL GLOBAL MAXIMUM: 42 (Path: 15 -> 20 -> 7).
```

---

## 5. PRACTICE: Canonical Tree DP Problems & Comparative Solutions

### Problem 1: Binary Tree Maximum Path Sum ([LeetCode 124] - Hard)

- **Problem Statement:** A path in a binary tree is a sequence of nodes where each pair of adjacent nodes has an edge connecting them. A node can only appear at most once. Return the maximum path sum of any non-empty path.
- **Key Invariant:** Clamping negative child gains to zero ensures subtrees with negative total sums are excluded.

```csharp
public int MaxPathSum(TreeNode root) 
{
    int maxVal = int.MinValue;
    GetBranchSum(root, ref maxVal);
    return maxVal;
}

private int GetBranchSum(TreeNode node, ref int maxVal) 
{
    if (node == null) return 0;

    int left = Math.Max(0, GetBranchSum(node.left, ref maxVal));
    int right = Math.Max(0, GetBranchSum(node.right, ref maxVal));

    maxVal = Math.Max(maxVal, node.val + left + right);

    return node.val + Math.Max(left, right);
}
```

---

### Problem 2: House Robber III ([LeetCode 337] - Medium)

- **Problem Statement:** Determine the maximum amount of money the thief can rob without alerting the police by robbing directly-linked parent and child houses.
- **Key Strategy:** Zero-heap value tuple recursion returning `(rob, notRob)`.

```csharp
public int Rob(TreeNode root) 
{
    var res = Dfs(root);
    return Math.Max(res.rob, res.notRob);
}

private (int rob, int notRob) Dfs(TreeNode node) 
{
    if (node == null) return (0, 0);

    var l = Dfs(node.left);
    var r = Dfs(node.right);

    int rob = node.val + l.notRob + r.notRob;
    int notRob = Math.Max(l.rob, l.notRob) + Math.Max(r.rob, r.notRob);

    return (rob, notRob);
}
```

---

### Problem 3: Diameter of Binary Tree ([LeetCode 543] - Easy)

- **Problem Statement:** Given the root of a binary tree, return the length of the diameter of the tree (number of edges on the longest path between any two nodes).
- **Key Insight:** The diameter turning at node $u$ is `leftDepth + rightDepth`. The height returned to parent is `1 + max(leftDepth, rightDepth)`.

```csharp
public int DiameterOfBinaryTree(TreeNode root) 
{
    int diameter = 0;
    GetDepth(root, ref diameter);
    return diameter;
}

private int GetDepth(TreeNode node, ref int diameter) 
{
    if (node == null) return 0;

    int left = GetDepth(node.left, ref diameter);
    int right = GetDepth(node.right, ref diameter);

    diameter = Math.Max(diameter, left + right);

    return 1 + Math.Max(left, right);
}
```

---

## 6. CONNECT: DOM Reflow Engines & Distributed Cluster Metric Rollups

### 1. Browser DOM Rendering: Dirty Tree Layout Passes (Reflow & Paint)

In modern web browser rendering engines (Chromium Blink, WebKit, Gecko):
- The Document Object Model (DOM) and the Render Tree form an $N$-ary tree of HTML layout boxes.
- When JavaScript mutates a DOM node (e.g., changing text content or adding a child element), the engine must calculate the physical pixel width, height, and screen coordinates of every element on screen—a process known as **Reflow / Layout**.
- To execute reflow in 16 milliseconds (60 FPS), browser engines execute a **Two-Pass Tree DP**:
  1. **Pass 1 (Bottom-Up Postorder Measurement):** Each child layout box computes its minimum and preferred intrinsic dimensions (`min-content`, `max-content`, margins, padding) and bubbles a state tuple up to its parent. The parent computes its own bounding box by aggregating the bounding boxes of all children.
  2. **Pass 2 (Top-Down Preorder Positioning):** The parent determines the final $(X, Y)$ coordinate offsets of its children and distributes layout context downward.

```
BROWSER LAYOUT REFLOW (Postorder Aggregation):
        [ Body Container ]  (Aggregates total height)
           /            \
    [ Header (50px) ]  [ Content Div ]  <--- Height = sum of child paragraphs
                          /          \
                     [ P1 (30px) ]  [ P2 (45px) ]
```

---

### 2. Distributed Cluster Metric Rollups & Gossip Aggregators

In distributed cloud orchestrators (Kubernetes, Apache Mesos, HashiCorp Consul, ZooKeeper):
- Thousands of worker nodes form an overlay tree topology to monitor cluster health, CPU utilization, and memory headroom.
- If every worker node broadcast its metrics directly to the primary leader, the leader would experience network I/O saturation (the $N^2$ broadcast storm).
- Instead, the cluster executes a **Hierarchical Tree DP Aggregator**:
  - Each leaf node publishes its local metrics tuple: $\langle \text{CpuUsed}, \text{MemUsed}, \text{ActivePods} \rangle$.
  - Intermediate rack supervisors aggregate metrics from their subtrees in postorder.
  - The root master receives a single summary state tuple representing the entire datacenter in $\mathcal{O}(\log N)$ network round-trips.

---

## 7. CHECKPOINT: Comprehensive Self-Assessment & Mastery Key

### Technical Verification Questions

#### Question 1
Why does Tree Dynamic Programming eliminate the need for visited hash sets or boolean arrays during traversal?
- **A)** Because tree nodes can only store positive integers.
- **B)** Because a tree is connected and acyclic ($V - 1$ edges); every node has exactly one parent, so passing a parent reference or following directed child pointers guarantees no back-edges exist.
- **C)** Because trees automatically sort their vertices in binary search order.
- **D)** Because DFS on trees executes on the GPU.

#### Question 2
In Tree DP, what is the fundamental difference between the **value returned to the parent** and the **global turning path**?
- **A)** The value returned to the parent is always smaller than 0.
- **B)** The value returned to the parent must be a single linear path extendable upward, while the turning path combines both left and right child branches through the current node and can never be extended to ancestors.
- **C)** The value returned to the parent represents edge count, while the turning path represents node count.
- **D)** There is no difference; both values are identical.

#### Question 3
In House Robber III ([LC 337]), why does the thief compute `Math.Max(leftRob, leftNotRob)` when the current node is **not** robbed?
- **A)** Because robbing the left child is illegal.
- **B)** Because when the current parent node is not robbed, the left child is completely unrestricted and can be either robbed or not robbed to maximize loot.
- **C)** Because the left child always has more money than the right child.
- **D)** Because value tuples require taking the maximum of their components.

#### Question 4
In Binary Tree Maximum Path Sum ([LC 124]), why do we apply `Math.Max(0, Dfs(child))` to the branch return values?
- **A)** To avoid dividing by zero.
- **B)** Because if a subtree has a negative maximum path sum, extending our path into that subtree would decrease our total sum; clamping to 0 allows us to prune negative subtrees.
- **C)** Because the problem statement guarantees all node values are positive.
- **D)** To reset the call stack depth counter.

#### Question 5
What is the space complexity of Tree DP using C# value tuples `(int, int)` on a balanced binary tree of $N$ nodes?
- **A)** $\mathcal{O}(N)$ heap memory.
- **B)** $\mathcal{O}(\log N)$ call stack memory, with strictly zero heap allocations.
- **C)** $\mathcal{O}(N^2)$ due to recursive frame duplication.
- **D)** $\mathcal{O}(1)$ total memory.

#### Question 6
What is the definition of the diameter of a binary tree?
- **A)** The number of leaf nodes in the tree.
- **B)** The length of the longest simple path between any two nodes in the tree, measured either in edges or nodes.
- **C)** The maximum depth of the root node.
- **D)** The sum of all node values along the leftmost path.

#### Question 7
In an unrooted $N$-ary tree represented by an edge list, how does Tree DP compute the tree diameter in a single DFS pass?
- **A)** By finding the shortest path between every pair of nodes using Floyd-Warshall.
- **B)** By arbitrarily choosing any node (e.g., node 0) as the root, and having each node track the top two deepest child branches, summing them to test the turning diameter.
- **C)** By sorting edges in descending order of weight.
- **D)** By converting the tree into a complete binary tree.

#### Question 8
Why does returning a value tuple `(int Rob, int NotRob)` up the call stack outperform storing intermediate DP states in a `Dictionary<TreeNode, int>`?
- **A)** Value tuples are stored directly in CPU registers and stack frames, eliminating hash collisions, boxing overhead, and garbage collection pressure.
- **B)** Dictionaries cannot store tree nodes as keys.
- **C)** Value tuples run on multiple CPU cores in parallel automatically.
- **D)** Value tuples can hold an infinite number of integers.

#### Question 9
How does a browser DOM layout engine utilize Tree DP principles during page reflow?
- **A)** By downloading images in random order.
- **B)** By executing a bottom-up postorder pass where child boxes calculate their intrinsic sizes and bubble them up to parents, followed by a top-down preorder positioning pass.
- **C)** By converting all HTML elements into a flat string.
- **D)** By running a Dijkstra shortest-path query over CSS selectors.

#### Question 10
If an interview problem requires calculating an optimal metric for *every node* as if that node were the root of the tree in $\mathcal{O}(N)$ total time, what advanced Tree DP technique is required?
- **A)** Running $N$ independent DFS passes from every node ($\mathcal{O}(N^2)$).
- **B)** Re-rooting Dynamic Programming (All-Nodes Tree DP): A two-pass traversal where Pass 1 computes subtree values bottom-up, and Pass 2 propagates outer-tree values top-down.
- **C)** Binary lifting on ancestor tables.
- **D)** Converting the tree into a Hamiltonian cycle.

---

### Mastery Key & Detailed Explanations

1. **B is correct.** A tree's defining topological property is acyclicity. Because each non-root node has exactly one parent, keeping track of the parent pointer or traversing downward along directed child pointers guarantees that edges are never traversed backward, eliminating visited collections.
2. **B is correct.** A path cannot bifurcate. If a node connects to its parent, it can only pull from *one* of its children. Therefore, the recursive call returns a single branch. However, a complete path may turn at the current node (using both left and right children); this turning path cannot be extended to ancestors, so it only updates the global answer.
3. **B is correct.** Bipartite independent set rules state that two adjacent nodes cannot both be selected. If parent $u$ is not robbed, no constraint is placed on its children: each child $v$ can independently choose whether robbing or not robbing yields greater loot.
4. **B is correct.** If a branch has a negative sum, including it in our path hurts our total score. Taking $\max(0, \text{gain})$ allows the path to stop at the current node, pruning unprofitable negative branches.
5. **B is correct.** Value tuples are value types (`struct`) allocated inline in the activation record (stack frame) of the function call. For a balanced tree, call stack depth is $\mathcal{O}(\log N)$, and zero heap objects are created.
6. **B is correct.** Tree diameter is the length of the longest path between any two vertices in the tree. In LeetCode 543, it is measured by the number of edges along the path.
7. **B is correct.** The diameter is independent of the choice of root. Rooting at node 0 allows postorder traversal where the longest path turning at node $u$ is the sum of the depths of its two deepest child subtrees ($h_1 + h_2$).
8. **A is correct.** Dictionary lookup incurs hashing, bucket indexing, pointer dereferencing, and heap allocation. Returning stack-allocated value tuples avoids heap allocation and keeps state updates localized within CPU cache lines.
9. **B is correct.** The DOM box model is evaluated hierarchically. A parent's dimensions depend on its contents (postorder bottom-up pass), while child positions depend on parent offsets and margins (preorder top-down pass).
10. **B is correct.** Re-rooting DP (also known as the Up-Down algorithm) computes answers for all $N$ potential roots in $\mathcal{O}(N)$ total time by computing subtree values in Pass 1 and dynamically adding/subtracting root contributions as the root slides across edges in Pass 2.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 247 (Week 36)` |
| **Title** | Week 36 — Day 247: Tree DP Foundations: Postorder Subtree Aggregation, Tree Diameter, Maximum Path Sum & House Robber III |
| **Phase / Week** | Phase 08 Dynamic Programming — Week 36 Bitmask Dp Tree Dp Digit Dp |
| **Direct Prerequisite** | [day-246-bitmask-dp-foundations-state-compression-n-20](day-246-bitmask-dp-foundations-state-compression-n-20.md) |
| **Primary Concrete Artifacts** | `TreeNode`, `TreeDpEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `TreeNode`, `TreeDpEngine`.
- **Prerequisite Math & Syntax Refresher:** Optimal substructure, overlapping subproblems, DAG topological evaluation order, Bellman recurrence equations, and state-space compression (rolling 1D rows).
- **In Scope:** 1D/2D/string/knapsack/interval/bitmask/tree/digit/probability DP, top-down memoization vs bottom-up tabulation, and solution reconstruction.
- **Out of Scope:** Convex-hull / Knuth / Aliens DP optimizations (covered in Phase 14).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** optimal value (or count/probability) over a finite state DAG; **Interface:** `Solve(input)`, `ReconstructPath()`; **Representation:** memo table (`dp[]` / `dp[,]`) or rolling rows (`prev[]`, `curr[]`) + parent pointers; **Implementation:** topological nested loops with explicit base cases.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: subproblem dependency graph must be acyclic (DAG). Distinguish `UNVISITED` sentinel from valid `0` or negative optimal values; specify `INF`/`-INF` sentinels that cannot overflow when incremented.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Time = $(\#\text{states}) \times (\text{avg transitions per state})$. Explicitly flag **pseudopolynomial** complexity (e.g., $O(nW)$ in 0/1 Knapsack is exponential in the bit-length $\log_2 W$ of capacity $W$) and separate table space from rolling-array auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small $4 \times 5$ DP table (e.g., 4 items, capacity 5, or 2 short strings) filled cell-by-cell with transition arrows. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty input, capacity $W = 0$, unreachable target state (`INF`), and all-negative values in Kadane/path DP. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | 0/1 Knapsack iterated forward instead of backward in 1D rolling array (counterexample turning 0/1 into Unbounded Knapsack by reusing an item twice) and large $W = 10^9$ blowing up pseudopolynomial $O(nW)$ memory. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Tabulation invariant: before computing `dp[s]`, every predecessor state `dp[s']` on which `s` depends has already been finalized to its true optimal value.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** No DP framework in .NET BCL; relies on flat `T[]` arrays, `Span<T>`, and `ArrayPool<T>` for rolling-buffer allocation.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Array.cs` (`Array.Fill`, `Array.Copy` for rolling-row resets)
- **Runtime Guarantees, Optimizations & Limitations:** Top-down `Dictionary<State, long>` memoization incurs hashing and boxing overhead; bottom-up flat 1D arrays (`dp[i * stride + j]`) or rolling rows (`prev`/`curr`) eliminate GC allocations and enable hardware prefetching.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Random weights/strings, worst-case full-table evaluation, and sparse reachable states (comparing memoization vs tabulation). |
| **Scaling Sizes (`n`)** | $N \in \{10^2, 10^3, 5 \times 10^3\}$ (or $N \in \{12, 16, 20\}$ for $O(2^N)$ bitmask DP). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `TreeNode`, `TreeDpEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Flatten 2D `dp[,]` into 1D `T[]`, apply rolling-row space reduction (from $O(NM)$ to $O(\min(N, M))$) when reconstruction isn't needed, and keep inner loops sequential in memory.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
