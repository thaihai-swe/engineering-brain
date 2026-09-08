---
---
# decision-technique-and-patterns

![](images/w2s0myiuq78f1.jpeg)

> [!note]+ Analyze problem
> - **Action**: Read the problem to understand input/output, constraints, and edge cases.
> - **Key Questions**:
>     - What is the input type (array, string, tree, graph, linked list, etc.)?
>     - Are there constraints on time/space complexity (e.g., O(n) time, O(1) space)?
>     - Are there specific patterns (e.g., sorted input, permutations, k largest elements)?
>     - What are the edge cases (e.g., empty input, single element, duplicates, invalid inputs)?
> - **Best Practice**: Write down edge cases and test cases to guide solution design.

| **Problem Type** | **Characteristics** | **Techniques** | **Why Use? (Justification)** |
| --- | --- | --- | --- |
| Arrays/Strings | Sorted input, pairs, substrings | Binary Search, Two Pointers, Two Sum, Sliding Window, Monotonic Stack, Prefix Sum, Caching | Efficient for sorted data, pair-finding, dynamic windows, next element queries, or optimization. |
| Linked Lists | Cycles, middle element, in-place operations | Fast & Slow Pointers (Floyd’s), Two Pointers | Detect cycles (Floyd’s is O(n)) or manipulate lists efficiently. |
| Trees | Traversals, BST, LCA, construction | DFS, BFS, Recursion, Tree Construction | Handle hierarchical structures, shortest paths, or tree building from traversals. |
| Graphs | Paths, cycles, connectivity | DFS, BFS, Dijkstra’s, A*, Union-Find, Topological Sort | Traverse, find shortest paths, detect cycles, or order nodes in graphs. |
| Dynamic Programming | Overlapping subproblems | Memoization, Tabulation | Solve complex problems by breaking into smaller subproblems. |
| Heaps | Top/least k, median, scheduling | Min-Heap, Max-Heap, Two Heaps, QuickSelect | Manage priorities or sorted elements efficiently (O(k log n) for top k). |
| Stacks/Queues | Brackets, monotonic order, BFS, expressions | Stack, Monotonic Stack, Queue, Expression Evaluation | Handle LIFO/FIFO, next element queries, traversals, or arithmetic expressions. |
| Intervals | Overlaps, scheduling | Sort and Merge, Sweep-Line | Process overlapping or sequential events efficiently. |
| Combinatorial | Permutations, subsets | Backtracking, Bit Manipulation | Generate or optimize combinations (Bit Manipulation is O(2^n)). |
| Common Strings | Prefixes, substrings | Trie, Hash Map | Find or match string patterns (Trie is optimal for prefixes). |

> [!note]+ **Identify the Data Structure or Problem Type**
> - **Action**: Categorize the problem based on the primary data structure or pattern.
> - **Decision Points**:
>     - **Arrays/Strings**:
>         - Sorted or sortable input? → **Binary Search** (O(log n) time) or **Two Pointers** (O(n) time) for pairs/triplets.
>         - Need pairs summing to a target? → **Two Sum** (Hash Map, O(n) time).
>         - Dynamic window? → **Sliding Window** for max/min subarray or substring.
>         - Next greater/smaller elements? → **Monotonic Stack** (O(n) time).
>         - Count frequencies or match elements? → **Hash Map/Set** (O(1) lookup) or **Caching** for computed results.
>         - Cumulative sums? → **Prefix Sum** (O(1) range queries).
>     - **Linked Lists**:
>         - Find cycles or middle elements? → **Fast & Slow Pointers** (e.g., Floyd’s Cycle-Finding Algorithm).
>         - In-place operations? → **Two Pointers** or swap values.
>     - **Trees**:
>         - Traversal? → **DFS** (preorder, inorder, postorder) or **BFS** (level-order).
>         - BST operations (e.g., validation)? → Recursive or iterative algorithms.
>         - Lowest common ancestor? → **DFS/Recursion**.
>         - Construct tree from traversals? → **Tree Construction** (e.g., preorder/inorder).
>     - **Graphs**:
>         - Traversal? → **DFS** (deep exploration) or **BFS** (shortest path in unweighted graphs).
>         - Shortest path in weighted graphs? → **Dijkstra’s Algorithm** or **A**.
>         - Cycle detection or connectivity? → **Union-Find** or **DFS**.
>         - Node ordering? → **Topological Sort** for directed acyclic graphs.
>     - **Dynamic Programming (DP)**:
>         - Overlapping subproblems? → **Memoization** (top-down) or **Tabulation** (bottom-up).
>     - **Heaps**:
>         - Top/least k elements? → **Min-Heap** or **Max-Heap**.
>         - Merge sorted lists or find medians? → **Heap** or **Two Heaps**.
>         - Large inputs? → **QuickSelect** for kth element.
>     - **Stacks/Queues**:
>         - Validate brackets or evaluate expressions? → **Stack** (e.g., Expression Evaluation for arithmetic).
>         - Next greater/smaller elements? → **Monotonic Stack**.
>         - Level-order traversal or task scheduling? → **Queue**.
>     - **Intervals**:
>         - Overlapping intervals? → **Sort and Merge Intervals** or **Sweep-Line Technique**.
>     - **Combinatorial Problems**:
>         - Permutations or subsets? → **Backtracking** or **Bit Manipulation**.
>     - **Common Strings**:
>         - Common prefixes or substrings? → **Trie** or **Hash Map**.

```mermaid
graph TD
    A[Start: Analyze Problem] --> B{Is input sorted or can it be sorted?}
    B --> |Yes| C[Binary Search, Two Pointers, Two Sum]
    B --> |No| D{Does it involve permutations/subsets?}
    D --> |Yes| E[Backtracking, Bit Manipulation]
    D --> |No| F{Is it a tree problem?}
    F --> |Yes| G[DFS, BFS, LCA, Tree Construction]
    F --> |No| H{Is it a graph problem?}
    H --> |Yes| I{Is it shortest path?}
    I --> |Yes| J[Dijkstra’s, A*]
    I --> |No| K{Is it cycle detection or connectivity?}
    K --> |Yes| L[Union-Find, DFS]
    K --> |No| M[DFS, BFS, Topological Sort]
    H --> |No| N{Is it a linked list problem?}
    N --> |Yes| O[Fast & Slow Pointers: Floyd’s, Two Pointers]
    N --> |No| P{Does it have overlapping subproblems?}
    P --> |Yes| Q[Dynamic Programming: Memoization, Tabulation]
    P --> |No| R{Does it involve intervals?}
    R --> |Yes| S[Sort and Merge, Sweep-Line]
    R --> |No| T{Does it need top/least k elements?}
    T --> |Yes| U[Heap, QuickSelect]
    T --> |No| V{Does it need counting/matching?}
    V --> |Yes| W[Hash Map, Set, Two Sum, Caching]
    V --> |No| X{Does it need next greater/smaller elements?}
    X --> |Yes| Y[Monotonic Stack]
    X --> |No| Z{Is it combinatorial or string-based?}
    Z --> |Yes| AA[Backtracking, Bit Manipulation, Trie]
    Z --> |No| AB{Is it expression evaluation?}
    AB --> |Yes| AC[Stack]
    AB --> |No| AD[Brute Force]
```