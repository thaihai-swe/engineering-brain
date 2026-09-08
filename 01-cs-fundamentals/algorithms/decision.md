---
---
# decision
> [!note]+ seanprashad
> ```plain text
> If input array is sorted then
> - Binary search
> - Two pointers
> 
> If asked for all permutations/subsets then
> - Backtracking
> 
> If given a tree then
> - DFS
> - BFS
> 
> If given a graph then
> - DFS
> - BFS
> 
> If given a linked list then
> - Two pointers
> 
> If recursion is banned then
> - Stack
> 
> If must solve in-place then
> - Swap corresponding values
> - Store one or more different values in the same pointer
> 
> If asked for maximum/minimum subarray/subset/options then
> - Dynamic programming
> 
> If asked for top/least K items then
> - Heap
> - QuickSelect
> 
> If asked for common strings then
> - Map
> - Trie
> 
> Else
> - Map/Set for O(1) time & O(n) space
> - Sort input for O(nlogn) time and O(1) space
> ```

> [!note]+ Table
> | **Problem Characteristic** | **Pattern/Technique** | **Comments/Use Case** |   |
> | --- | --- | --- | --- |
> | **Input sorted or can it be sorted?** | Binary Search, Two Pointers, Sliding Window | Binary Search for specific element search, Two Pointers for pairs/triplets, Sliding Window for subarrays/substrings |   |
> | **Permutations, combinations, or subsets?** | Backtracking, Bit Manipulation | Backtracking for generating solutions recursively, Bit Manipulation for combinatorial problems like subset sum |   |
> | **Graph or grid traversal problem?** | DFS, BFS, Dijkstra’s Algorithm, A*, Union-Find | DFS/BFS for traversal, Dijkstra/A* for shortest paths, Union-Find for cycle detection/connectivity |   |
> | **Tree-based problem?** | Tree Traversal (DFS Preorder, Inorder, Postorder), BFS for Level-Order, Lowest Common Ancestor (DFS/Recursion) | DFS for tree traversal, BFS for level-order, Lowest Common Ancestor for ancestor problems |   |
> | **Overlapping subproblems (Dynamic Programming)?** | Dynamic Programming (Memoization, Tabulation) | Memoization for recursive problems, Tabulation for iterative DP solutions |   |
> | **Interval processing problem?** | Sort and Merge Intervals, Sweep-Line Technique | Sorting and merging intervals for scheduling problems, Sweep-Line for overlapping intervals |   |
> | **Linked list problem?** | Fast & Slow Pointers, Cycle Detection, Find Middle Element, 2 pointers | Cycle detection using Floyd's Cycle-Finding Algorithm, middle element using Fast & Slow pointers |   |
> | **Finding k largest/smallest elements?** | Heap (Min-Heap, Max-Heap)<br>Quick select | Min-Heap for smallest elements, Max-Heap for largest elements |   |
> | **Efficient counting or matching?** | Hash Map, Set | Use Hash Map or Set for counting occurrences or checking element existence efficiently |   |
> | **Combinatorial problem?** | Bit Manipulation, Brute Force | Bit Manipulation for combinatorial problems (e.g., subsets), Brute Force for exhaustive search |   |
> | **No other patterns apply?** | Brute Force | When all else fails, apply brute force (often inefficient but guarantees correctness) |   |
> | Recursion is banned | Stack |   |   |
> | Common string | Map<br>Trie |   |   |
> 
> ---

> [!note]+ DSA cheeat sheet
> **Arrays and Strings**
> 
> 1. Two Pointers: Used for finding pairs or elements that meet specific criteria.
> 2. Sliding Window: Maintains a subset of elements within a larger dataset.
> 3. Binary Search: Efficient searching in sorted arrays.
> 4. Prefix Sum: Precompute cumulative sums for quick range queries.
> 
> **Trees**
> 
> 5. Depth-First Search (DFS): Preorder, inorder, and postorder traversals.
> 6. Breadth-First Search (BFS): Level-order traversal.
> 7. Binary Search Tree (BST) operations: Insertion, deletion, and validation.
> 8. Tree construction: From preorder/inorder or postorder/inorder traversals.
> 
> **Hashtables**
> 
> 9. Frequency counting: Track occurrences of elements.
> 10. Two Sum pattern: Find pairs with a specific sum.
> 11. Anagram detection: Compare character frequencies.
> 12. Caching: Store computed results for quick lookup.
> 
> **Graphs**
> 
> 13. Depth-First Search (DFS): Explore paths deeply before backtracking.
> 14. Breadth-First Search (BFS): Explore nodes level by level.
> 15. Topological Sort: Order nodes in a directed acyclic graph.
> 16. Union Find: Detect cycles and connect components.
> 
> **Stacks**
> 
> 17. Parentheses matching: Validate balanced brackets.
> 18. Monotonic stack: Maintain increasing/decreasing order for next greater/smaller element problems.
> 19. Expression evaluation: Evaluate arithmetic expressions.
> 
> **Queues**
> 
> 20. BFS implementation: Level-order traversal in graphs and trees.
> 21. Task scheduling: Manage order of operations.
> 22. Sliding window problems: Maintain a window of elements.
> 
> **Heaps**
> 
> 23. Top K Elements Pattern: Find or manipulate the K largest/smallest elements in a collection.
> 24. Merge K Sorted Pattern: Combine K sorted lists or arrays into a single sorted list.
> 25. Two Heaps Pattern: Use two heaps to track median or balance elements in a stream.
> 26. Sliding Window Median Pattern: Calculate median in a sliding window over a stream of numbers.
> 27. Scheduling Pattern: Manage tasks or intervals using a heap for efficient scheduling.

[LeetCode 500 Pattern Cheat Sheet (PDF)](images/github-com-tiationg-kho-leetcode-pattern-500.pdf)

![LeetCode 500 Pattern Diagram](images/github-com-tiationg-kho-leetcode-pattern-500.png)

> [!note]+ Tree
> ```mermaid
> graph TD
>   A[What is the nature of the problem?] --> B{Is the input sorted or can it be sorted?}
>   B -->|Yes| C[Binary Search - Find specific element]
>   B -->|Yes| D[Two Pointers - Find pairs/triplets]
>   B -->|Yes| E[Sliding Window - Max/Min subarray or substring]
>   B -->|No| F{Does the problem involve permutations, combinations, or subsets?}
>   
>   F -->|Yes| G[Backtracking - Recursive solution generation]
>   F -->|No| H{Is the problem a graph or grid traversal problem?}
>   
>   H -->|Yes| I{Is the problem related to shortest path?}
>   I -->|Yes| J[Dijkstra's Algorithm or A*]
>   I -->|No| K{Is it cycle detection or connectivity?}
>   K --> L[Union-Find or DFS]
>   H -->|No| M{Does the problem involve trees?}
>   
>   M -->|Yes| N[Tree Traversal - DFS Preorder, Inorder, Postorder]
>   M -->|Yes| O[BFS for Level-Order Traversal]
>   M -->|Yes| P[Lowest Common Ancestor - DFS/Recursion]
>   
>   M -->|No| Q{Does the problem involve overlapping subproblems?}
>   Q -->|Yes| R[Dynamic Programming]
>   R -->|Memoization| S[Top-Down DP with recursion]
>   R -->|Tabulation| T[Bottom-Up DP iterative]
>   
>   Q -->|No| U{Is the problem about interval processing?}
>   U -->|Yes| V[Sort and Merge Intervals]
>   U -->|Yes| W[Sweep-Line Technique for Overlaps]
> 
>   U -->|No| X{Does the problem involve a linked list?}
>   X -->|Yes| Y[Fast & Slow Pointers - Cycle Detection]
>   X -->|Yes| Z[Find Middle Element with Fast & Slow Pointers]
> 
>   X -->|No| AA{Does the problem require finding k largest/smallest elements?}
>   AA --> AB[Heap - Min-Heap or Max-Heap]
> 
>   AA -->|No| AC{Is there a need for efficient counting or matching?}
>   AC --> AD[Hash Map or Set]
>   
>   AC -->|No| AE{Is the problem combinatorial in nature?}
>   AE -->|Yes| AF[Bit Manipulation]
>   AE -->|No| AG[Brute Force]
> ```
> 
> ![](images/untitled-diagram-2025-01-15-160909.png)

![](images/untitled-diagram-2025-01-15-160753.svg)

![](images/untitled-diagram-2025-01-15-160753.svg)

> [!note]+ Another tree
> ```mermaid
> graph TD
>   A[What is the nature of the problem?] --> B{Is the input sorted or can it be sorted?}
>   B -->|Yes| C[Binary Search - Find specific element]
>   C --> C1[Use Binary Search for problems requiring efficient search in sorted data]
>   B -->|Yes| D[Two Pointers - Find pairs/triplets]
>   D --> D1[Useful for problems involving pairs, triplets, or subarrays]
>   B -->|Yes| E[Sliding Window - Max/Min subarray or substring]
>   E --> E1[Best for problems with dynamic subarray or substring size]
>   B -->|No| F{Does the problem involve permutations, combinations, or subsets?}
>   
>   F -->|Yes| G[Backtracking - Recursive solution generation]
>   G --> G1[Use for exhaustive search, such as in subsets, permutations]
>   F -->|No| H{Is the problem a graph or grid traversal problem?}
>   
>   H -->|Yes| I{Is the problem related to shortest path?}
>   I -->|Yes| J[Dijkstra's Algorithm or A*]
>   J --> J1[Best for weighted graphs with non-negative edges]
>   I -->|No| K{Is it cycle detection or connectivity?}
>   K --> L[Union-Find or DFS]
>   L --> L1[Union-Find is efficient for dynamic connectivity problems, DFS for small graphs]
>   H -->|No| M{Does the problem involve trees?}
>   
>   M -->|Yes| N[Tree Traversal - DFS Preorder, Inorder, Postorder]
>   N --> N1[DFS is great for recursive tree-based problems]
>   M -->|Yes| O[BFS for Level-Order Traversal]
>   O --> O1[BFS is optimal for finding the shortest path in unweighted graphs]
>   M -->|Yes| P[Lowest Common Ancestor - DFS/Recursion]
>   P --> P1[DFS is optimal for tree-based LCA problems]
>   
>   M -->|No| Q{Does the problem involve overlapping subproblems?}
>   Q -->|Yes| R[Dynamic Programming]
>   R --> R1[Use DP when a problem can be broken down into overlapping subproblems]
>   R -->|Memoization| S[Top-Down DP with recursion]
>   S --> S1[Memoization stores previously computed subproblems]
>   R -->|Tabulation| T[Bottom-Up DP iterative]
>   T --> T1[Tabulation is iterative and often more space-efficient]
>   
>   Q -->|No| U{Is the problem about interval processing?}
>   U -->|Yes| V[Sort and Merge Intervals]
>   V --> V1[Optimal for interval overlap or covering problems]
>   U -->|Yes| W[Sweep-Line Technique for Overlaps]
>   W --> W1[Use sweep-line when dealing with intervals or events]
> 
>   U -->|No| X{Does the problem involve a linked list?}
>   X -->|Yes| Y[Fast & Slow Pointers - Cycle Detection]
>   Y --> Y1[Floyd’s Tortoise and Hare algorithm detects cycles efficiently]
>   X -->|Yes| Z[Find Middle Element with Fast & Slow Pointers]
>   Z --> Z1[Fast & Slow pointers can find the middle in On time]
>   
>   X -->|No| AA{Does the problem require finding k largest/smallest elements?}
>   AA --> AB[Heap - Min-Heap or Max-Heap]
>   AB --> AB1[Use a heap to extract the k largest/smallest elements efficiently]
>   
>   AA -->|No| AC{Is there a need for efficient counting or matching?}
>   AC --> AD[Hash Map or Set]
>   AD --> AD1[Efficient for counting occurrences or checking for duplicates]
> 
>   AC -->|No| AE{Is the problem combinatorial in nature?}
>   AE -->|Yes| AF[Bit Manipulation]
>   AF --> AF1[Use bit manipulation for subset generation or optimization problems]
>   AE -->|No| AG[Brute Force]
>   AG --> AG1[Brute force is a last resort for problems with small inputs or edge cases]
> 
> ```

```mermaid
graph TD
    A[Start: Analyze Problem] --> B{Is input sorted or can it be sorted?}
    B --> |Yes| C[Binary Search, Two Pointers, Two Sum]
    B --> |No| D{Does it involve permutations/subsets?}
    D --> |Yes| E[Backtracking, Bit Manipulation]
    D --> |No| F{Is it a tree problem?}
    F --> |Yes| G[DFS, BFS, LCA]
    F --> |No| H{Is it a graph problem?}
    H --> |Yes| I[DFS, BFS, Dijkstra’s, Union-Find, Topological Sort]
    H --> |No| J{Is it a linked list problem?}
    J --> |Yes| K[Fast & Slow Pointers, Two Pointers]
    J --> |No| L{Does it have overlapping subproblems?}
    L --> |Yes| M[Dynamic Programming: Memoization, Tabulation]
    L --> |No| N{Does it involve intervals?}
    N --> |Yes| O[Sort and Merge, Sweep-Line]
    N --> |No| P{Does it need top/least k elements?}
    P --> |Yes| Q[Heap, QuickSelect]
    P --> |No| R{Does it need efficient counting/matching?}
    R --> |Yes| S[Hash Map, Set, Two Sum]
    R --> |No| T{Does it need next greater/smaller elements?}
    T --> |Yes| U[Monotonic Stack]
    T --> |No| V{Is it combinatorial or string-based?}
    V --> |Yes| W[Backtracking, Bit Manipulation, Trie]
    V --> |No| X[Brute Force]
```