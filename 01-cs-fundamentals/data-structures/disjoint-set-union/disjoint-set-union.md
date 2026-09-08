# disjoint-set-union

## **Disjoint Set Union (DSU) — Complete Mastery Guide**

---

### **1. Deep Conceptual Explanation**

#### **The Core Problem: What Problem Does DSU Solve?**

Imagine you have a group of people, and you want to track which people are friends with each other (connected). You need to efficiently answer two questions:

- **"Are person A and person B friends (directly or indirectly)?"** → **Find**
- **"Make person A and person B friends."** → **Union**

This is exactly what DSU does.

**Real-World Analogy:**

Think of it as **company mergers**:

- Initially, each person works for their own company.
- When two companies merge, all employees are now in the same mega-company.
- When someone asks "Are employee X and employee Y in the same company?", you need to check if they're in the same merged entity.

#### **Core Concepts**

**1. Parent Pointer Representation:**

Each element maintains a pointer to its "parent" in a forest structure. All elements in the same set share the same root (representative).

```
Initial state (5 elements):
[0]  [1]  [2]  [3]  [4]
 |    |    |    |    |
(each points to itself)

After union(0,1) and union(2,3):
    0          2
    |          |
    1          3    [4]
```

**2. Two Critical Operations:**

| Operation       | Purpose                                                 | Target Complexity |
| --------------- | ------------------------------------------------------- | ----------------- |
| **Find(x)**     | Returns the representative/root of the set containing x | Nearly O(1)       |
| **Union(x, y)** | Merges the sets containing x and y                      | Nearly O(1)       |

#### **Why This Matters: Complexity**

| Data Structure      | Find                   | Union           | Notes                                 |
| ------------------- | ---------------------- | --------------- | ------------------------------------- |
| Naive linked list   | O(n)                   | O(n)            | Too slow                              |
| **DSU (basic)**     | **O(n)** in worst case | **O(n)**        | Tree without optimizations            |
| **DSU (optimized)** | **Nearly O(1)**        | **Nearly O(1)** | With path compression + union by rank |

The magic is in two **optimization techniques**:

**A. Path Compression**

When we find an element's root, we update all elements on the path to point directly to the root. This flattens the tree structure.

```
Before path compression:
4 → 3 → 2 → 1 (root)
     ^
     searching for root of 4

After path compression:
4 ↘
3 ↘
2 ↘ → 1 (root)
All now directly point to root
```

**B. Union by Rank**

When merging two trees, attach the smaller tree under the larger one's root. This prevents creating tall, skewed trees.

```
Before union by rank (bad):
    1           2 (smaller tree)
    |           |
    3           X

Naive merge might create:
    1
    |
    3
    |
    2
    |
    X  (bad: tall tree)

Union by rank attaches smaller under larger:
    1 (rank=2)
    |
    +--3
    |
    +--2
        |
        X  (better: balanced)
```

#### **Complexity Analysis with Optimizations**

With **both path compression AND union by rank**, the amortized time complexity is **O(α(n))** where α is the inverse Ackermann function—so small it's effectively constant for all practical purposes.

```
For n operations on m elements:
Time = O((m + n) α(n))

In practice, for datasets we'll ever encounter:
α(n) ≤ 4 (even for n = 2^65536)

So it's essentially O(1) amortized!
```

---

### **2. From-Scratch Implementation Walkthrough**

I'll build this incrementally: naive → optimized.

#### **Version 1: Naive DSU (No Optimizations)**

```csharp
public class DisjointSetUnionNaive
{
    private int[] parent;

    public DisjointSetUnionNaive(int n)
    {
        parent = new int[n];
        // Each element is initially its own parent
        for (int i = 0; i < n; i++)
        {
            parent[i] = i;
        }
    }

    /// <summary>
    /// Find the root/representative of the set containing x
    /// Time: O(n) worst case (linear chain)
    /// </summary>
    public int Find(int x)
    {
        // Keep following parent pointers until we reach the root
        // (element that is its own parent)
        if (parent[x] != x)
        {
            parent[x] = Find(parent[x]); // This is path compression already!
        }
        return parent[x];
    }

    /// <summary>
    /// Merge the sets containing x and y
    /// Time: O(n) due to two Find operations
    /// </summary>
    public void Union(int x, int y)
    {
        int rootX = Find(x);
        int rootY = Find(y);

        if (rootX != rootY)
        {
            // Attach rootY's tree under rootX
            parent[rootY] = rootX;
        }
    }
}
```

**Key Insight:** Even this simple version can be slow because Union always attaches one tree under another without considering size. We could end up with a chain: 0→1→2→3→...→n

#### **Version 2: Optimized DSU (Union by Rank + Path Compression)**

```csharp
public class DisjointSetUnionOptimized
{
    private int[] parent;
    private int[] rank;  // Track "height" of tree at each node

    public DisjointSetUnionOptimized(int n)
    {
        parent = new int[n];
        rank = new int[n];

        for (int i = 0; i < n; i++)
        {
            parent[i] = i;
            rank[i] = 0;  // Initially all trees have rank 0 (single node)
        }
    }

    /// <summary>
    /// Find root with PATH COMPRESSION
    /// After this call, all nodes on the path point directly to root
    /// Amortized: O(α(n)) ≈ O(1)
    /// </summary>
    public int Find(int x)
    {
        if (parent[x] != x)
        {
            // Recursively find root AND update parent to point there
            // This is the path compression magic!
            parent[x] = Find(parent[x]);
        }
        return parent[x];
    }

    /// <summary>
    /// Union two sets using UNION BY RANK
    /// Always attach smaller tree under larger tree
    /// Amortized: O(α(n)) ≈ O(1)
    /// </summary>
    public void Union(int x, int y)
    {
        int rootX = Find(x);
        int rootY = Find(y);

        if (rootX == rootY)
            return;  // Already in same set

        // Union by rank: attach smaller (lower rank) tree under larger
        if (rank[rootX] < rank[rootY])
        {
            parent[rootX] = rootY;
        }
        else if (rank[rootX] > rank[rootY])
        {
            parent[rootY] = rootX;
        }
        else
        {
            // Equal ranks: attach one under the other, increase winner's rank
            parent[rootY] = rootX;
            rank[rootX]++;
        }
    }

    /// <summary>
    /// Check if two elements are in the same set
    /// </summary>
    public bool AreConnected(int x, int y)
    {
        return Find(x) == Find(y);
    }
}
```

#### **Walkthrough Example**

Let's trace through operations step-by-step:

```csharp
// Initialize DSU with 6 elements
var dsu = new DisjointSetUnionOptimized(6);
// parent: [0, 1, 2, 3, 4, 5]
// rank:   [0, 0, 0, 0, 0, 0]

// Operation 1: Union(0, 1)
dsu.Union(0, 1);
// Find(0) = 0, Find(1) = 1
// rank[0] == rank[1], so parent[1] = 0, rank[0]++
// parent: [0, 0, 2, 3, 4, 5]
// rank:   [1, 0, 0, 0, 0, 0]

// Operation 2: Union(2, 3)
dsu.Union(2, 3);
// Find(2) = 2, Find(3) = 3
// rank[2] == rank[3], so parent[3] = 2, rank[2]++
// parent: [0, 0, 2, 2, 4, 5]
// rank:   [1, 0, 1, 0, 0, 0]

// Operation 3: Union(0, 2) - merge two larger trees
dsu.Union(0, 2);
// Find(0) = 0, Find(2) = 2
// rank[0] == rank[2] == 1, so parent[2] = 0, rank[0]++
// parent: [0, 0, 0, 2, 4, 5]  ← Note: 3 still points to 2, but that's fine
// rank:   [2, 0, 1, 0, 0, 0]

// Operation 4: Find(3) - triggers path compression
int root = dsu.Find(3);
// Find(3) → parent[3] = 2, so recurse
// Find(2) → parent[2] = 0, so recurse
// Find(0) → parent[0] = 0, return 0
// In recursion unwind: parent[2] = 0 (already), parent[3] = 0 ✓
// Now tree is flattened: 3 → 0 directly!
```

#### **Unit Tests Demonstrating Functionality**

```csharp
public void TestDSU()
{
    var dsu = new DisjointSetUnionOptimized(5);

    // Test 1: Initially, no elements are connected
    Assert.False(dsu.AreConnected(0, 1));
    Assert.False(dsu.AreConnected(2, 4));

    // Test 2: After union, elements are connected
    dsu.Union(0, 1);
    Assert.True(dsu.AreConnected(0, 1));

    // Test 3: Transitive connectivity
    dsu.Union(1, 2);
    Assert.True(dsu.AreConnected(0, 2));  // 0-1-2 now connected

    // Test 4: Multiple disjoint sets
    dsu.Union(3, 4);
    Assert.True(dsu.AreConnected(3, 4));
    Assert.False(dsu.AreConnected(0, 3));  // Different sets

    // Test 5: Union already-connected elements (no-op)
    dsu.Union(0, 1);  // Already connected
    Assert.True(dsu.AreConnected(0, 1));
}
```

---

### **3. Code Patterns & Templates**

#### **Pattern 1: Connected Components Counter**

When you need to count distinct groups:

```csharp
public class ConnectedComponentsCounter
{
    private DisjointSetUnionOptimized dsu;
    private int components;

    public ConnectedComponentsCounter(int n)
    {
        dsu = new DisjointSetUnionOptimized(n);
        components = n;  // Start with n components
    }

    public void AddEdge(int x, int y)
    {
        // Only decrement if we're ACTUALLY merging two different components
        if (dsu.Find(x) != dsu.Find(y))
        {
            dsu.Union(x, y);
            components--;  // One fewer component now
        }
    }

    public int GetComponentCount() => components;
}
```

**Use Case:** Number of friend groups, connected regions in a grid, etc.

#### **Pattern 2: Cycle Detection in Undirected Graphs**

```csharp
public class CycleDetector
{
    public bool HasCycle(int n, int[][] edges)
    {
        var dsu = new DisjointSetUnionOptimized(n);

        foreach (var edge in edges)
        {
            int u = edge[0], v = edge[1];

            // If both endpoints of edge are already in same set,
            // adding this edge creates a cycle
            if (dsu.AreConnected(u, v))
            {
                return true;
            }

            dsu.Union(u, v);
        }

        return false;
    }
}
```

**Why this works:** In a cycle-free graph (forest), each edge connects two different components. The first time we see an edge where both endpoints are already connected, we've found a cycle.

#### **Pattern 3: Kruskal's Algorithm (Minimum Spanning Tree)**

```csharp
public class KruskalsAlgorithm
{
    // Edge class
    private class Edge : IComparable<Edge>
    {
        public int u, v, weight;
        public int CompareTo(Edge other) => this.weight - other.weight;
    }

    public int MinimumSpanningTreeWeight(int n, int[][] edges)
    {
        var edgeList = edges.Select(e => new Edge
        {
            u = e[0],
            v = e[1],
            weight = e[2]
        }).ToArray();

        // Sort edges by weight (greedy: smallest first)
        System.Array.Sort(edgeList);

        var dsu = new DisjointSetUnionOptimized(n);
        int mstWeight = 0;
        int edgesAdded = 0;

        foreach (var edge in edgeList)
        {
            // Skip if this edge creates a cycle
            if (dsu.AreConnected(edge.u, edge.v))
                continue;

            // Add edge to MST
            dsu.Union(edge.u, edge.v);
            mstWeight += edge.weight;
            edgesAdded++;

            if (edgesAdded == n - 1)
                break;  // MST complete
        }

        return mstWeight;
    }
}
```

**Key Insight:** By processing edges in weight order and rejecting edges that would create cycles, Kruskal's greedily builds the minimum spanning tree.

---

### **4. Real-World Applications & System Design Context**

#### **1. Social Networks – Friend Networks**

```
Scenario: Facebook has 2 billion users. You need to:
- Merge friend groups when two users become friends
- Answer "Are X and Y connected through any friend path?"

Without DSU: O(n) per operation (BFS/DFS)
With DSU: O(α(n)) ≈ O(1) per operation

At scale: DSU saves billions of operations!
```

#### **2. Network Connectivity – Percolation Theory**

```
Problem: In a grid, which cells are connected to the edges?

Example (5x5 grid with obstacles):
. = empty, # = wall, * = connected to top

*****
*###*
*#.#*
*###*
*****

Use DSU to efficiently determine percolation clusters
in real-time games/simulations.
```

#### **3. Detecting Communities in Graphs**

```
LinkedIn's recommendation engine:
- Each person is a node
- Connections are edges via DSU
- Find all connected components (communities)
- Recommend people within the same community first
```

#### **4. Image Processing – Connected Components**

```
Medical imaging: Find all connected regions in a CT scan

Algorithm:
1. For each pixel, if same color as neighbor, union them
2. Count components to identify separate tumors/organs
3. Analyze size/shape of each component
```

#### **5. Maze Generation Algorithm**

```
Randomized Prim's Algorithm uses DSU:
- Start with all cells disconnected
- Randomly pick pairs and union if different components
- Stop when one component contains all cells
```

---

### **5. Interview Practice Strategy**

#### **LeetCode Problem Progression**

**Easy (Build Foundation):**

1. [547] Number of Provinces—DSU basics
2. [1319] Number of Operations to Make Network Connected—Connected components
3. [1382] Balance a Binary Search Tree—Different context but similar patterns

**Medium (Core Concepts):**

4. [200] Number of Islands—Connected components in grid
5. [261] Graph Valid Tree—Cycle detection + components
6. [399] Evaluate Division—DSU with weighted edges
7. [684] Redundant Connection—Find cycle by edge

**Hard (Advanced Mastery):**

8. [765] Couples Holding Hands—DSU with creative modeling
9. [1579] Remove Max Number of Edges to Keep Graph Fully Connected—MST variant
10. [1697] Checking Existence of Edge Length Limited Paths—DSU + sorting

#### **Problem-Solving Framework for DSU Problems**

When you see a DSU problem:

```
Step 1: Identify the question pattern
   └─ "Connected?" → Find/AreConnected
   └─ "Merge relationship?" → Union
   └─ "Count groups?" → Connected components
   └─ "Is there a cycle?" → Try DSU instead of DFS

Step 2: Map problem entities to DSU nodes
   └─ What represents a "node"? (person, cell, number, etc)
   └─ What represents an "edge"? (friendship, adjacency, etc)

Step 3: Simulate manually with 3-4 examples
   └─ Build DSU, show operations
   └─ Verify outputs with brute force

Step 4: Code with optimized DSU
   └─ Use rank-based union
   └─ Don't forget path compression in Find

Step 5: Optimize if needed
   └─ Handle edge cases (no edges, fully connected, etc)
   └─ Consider space/time trade-offs
```

#### **Time Allocation for Interview**

```
Problem Difficulty | Time Allocation
─────────────────────────────────────
Easy              | 8-12 minutes
Medium            | 18-25 minutes
Hard              | 30-40 minutes

Breakdown (for Medium):
- Understanding: 3-5 min
- Approach discussion: 2-3 min
- Coding: 10-12 min
- Testing: 3-5 min
```

---

### **6. Interview Question Banks**

#### **Technical Deep-Dive Questions**

1. **"Explain why path compression improves all subsequent Find operations"**
   - Answer: It flattens the tree structure, reducing path length from O(n) to O(1)

2. **"When would you use DSU vs. DFS for connectivity?"**
   - DSU: When you need repeated connectivity queries on a dynamic graph
   - DFS: When you need more info (like path details) or one-time queries

3. **"Why is union by rank better than union by size?"**
   - Rank is cheaper to maintain (just increment)
   - Size requires updating when attaching nodes
   - Both achieve same amortized complexity

4. **"What's the inverse Ackermann function α(n)?"**
   - Grows so slowly, α(n) ≤ 4 for all practical n
   - Makes DSU operations effectively constant time

#### **Implementation Questions**

5. **"Implement DSU from scratch"**
   - Show both naive and optimized
   - Explain optimizations as you code

6. **"Write cycle detection for undirected graphs using DSU"**
   - Template given above in Pattern 2

7. **"Implement Kruskal's algorithm"**
   - Sort edges, use DSU to avoid cycles

#### **Optimization Questions**

8. **"How would you modify DSU to track size of each component?"**
```csharp
// Add this tracking:
private int[] componentSize;

// In Union method:
componentSize[rootX] += componentSize[rootY];
```

9. **"How would you find the largest connected component?"**
```csharp
public int FindLargestComponent()
{
    return Enumerable.Range(0, parent.Length)
        .Where(i => Find(i) == i)
        .Select(i => componentSize[i])
        .Max();
}
```

#### **Scale Questions**

10. **"You have 1 billion users connecting. How many operations until 1 component?"**
    - Answer: ~1 billion unions minimum, O(α(n)) each = effectively O(n)
    - Space: O(n) for parent array
    - Feasible on single machine with proper memory management

11. **"How would you distribute DSU across multiple servers?"**
    - Shard users by ID range
    - Local DSU per shard
    - Gossip protocol to eventually merge components across shards
    - Consistency model: eventual (requires careful thought)

---

### **7. Common Pitfalls & Optimization**

#### **Pitfall 1: Forgetting Path Compression**

```csharp
// ❌ WRONG - No path compression
public int Find(int x)
{
    if (parent[x] != x)
        return Find(parent[x]);  // Doesn't update parent!
    return parent[x];
}

// ✅ CORRECT - Path compression
public int Find(int x)
{
    if (parent[x] != x)
        parent[x] = Find(parent[x]);  // Updates parent to root
    return parent[x];
}
```

**Impact:** First version degrades to O(n) in worst case; second is O(α(n))

#### **Pitfall 2: Forgetting to Check Before Union**

```csharp
// ❌ INEFFICIENT - Always unions
foreach (var edge in edges)
    dsu.Union(edge.u, edge.v);  // Wastes cycles on already-connected nodes

// ✅ BETTER - Check first
foreach (var edge in edges)
{
    if (!dsu.AreConnected(edge.u, edge.v))
        dsu.Union(edge.u, edge.v);
}
```

**Impact:** Saves redundant operations; especially matters with cycle detection

#### **Pitfall 3: Not Handling Self-connected Objects**

```csharp
// ❌ Can crash or infinite loop
public void Union(int x, int y)
{
    parent[Find(x)] = Find(y);  // What if x == y?
}

// ✅ Safe
public void Union(int x, int y)
{
    int rootX = Find(x);
    int rootY = Find(y);
    if (rootX != rootY)
        parent[rootX] = rootY;
}
```

#### **Debugging Edge Cases**

```csharp
// Test 1: Single element
var dsu = new DisjointSetUnionOptimized(1);
Assert.True(dsu.AreConnected(0, 0));  // Element connects to itself

// Test 2: Empty operations
var dsu = new DisjointSetUnionOptimized(5);
Assert.False(dsu.AreConnected(0, 1));  // No union, should be false

// Test 3: Repeated unions
dsu.Union(0, 1);
dsu.Union(0, 1);  // Should be idempotent
Assert.True(dsu.AreConnected(0, 1));

// Test 4: Large chains
var dsu = new DisjointSetUnionOptimized(1000);
for (int i = 0; i < 999; i++)
    dsu.Union(i, i + 1);  // Creates chain: 0-1-2-...-999
// After find, should be compressed!
int root = dsu.Find(999);
Assert.Equal(0, root);
```

---

### **8. Learning Path & Resources**

#### **Next Topics in Progression**

```
Current: Disjoint Set Union ✓
   ↓
Next: Minimum Spanning Trees (MST)
   - Kruskal's Algorithm (uses DSU)
   - Prim's Algorithm (uses priority queue)
   - Real-world: Network design, travel planning
   ↓
Then: Advanced Graph Algorithms
   - Shortest paths (Dijkstra, Bellman-Ford)
   - Topological sorting
   - Strongly connected components
```

#### **Practice Schedule**

```
Day 1: Concepts + naive implementation
   - 30 min reading
   - 20 min implementing basic Find/Union
   - 10 min testing

Day 2: Optimizations + medium problems
   - 20 min learning path compression + rank
   - 40 min implementing optimized version
   - 20 min solving 1-2 medium LeetCode problems

Day 3: Patterns + hard problems
   - 30 min studying MST/cycle detection patterns
   - 50 min solving 2-3 problems
   - 20 min reviewing and optimizing solutions

Day 4: Mock interviews
   - 15 min review of key concepts
   - 45 min timed problem solving (with pressure)
   - 20 min review and communication coaching
```

#### **Quality Resources**

| Resource                    | Best For                | Link                        |
| --------------------------- | ----------------------- | --------------------------- |
| Visualgo.net                | Visual DSU animation    | https://visualgo.net/id/dsu |
| Abdul Bari (Youtube)        | Hindi/English deep dive | Search "Disjoint Set Union" |
| Algorithms book (Sedgewick) | Rigorous theory         | Chapter on Union-Find       |
| GeeksforGeeks               | Quick reference         | Detailed with images        |

---

### **9. Complexity Deep Dive & Performance Analysis**

#### **Amortized Complexity Proof Sketch**

```
With path compression + union by rank:

Claim: m operations on n elements take O((m+n)α(n)) time

Why?
1. Rank ensures max tree height is O(log n)
2. Path compression flattens on each Find
3. Combined effect: No element's depth increases "much"
4. Amortized: effectively O(α(n)) per operation

Where α is inverse Ackermann (≤4 for all practical n)
```

#### **Benchmarking vs. Alternatives**

```csharp
// Benchmark DSU vs. BFS for connectivity
public void PerformanceComparison()
{
    const int n = 100000;
    const int queries = 50000;

    // DSU approach
    var stopwatch = Stopwatch.StartNew();
    var dsu = new DisjointSetUnionOptimized(n);
    for (int i = 0; i < n - 1; i++)
        dsu.Union(i, i + 1);
    for (int i = 0; i < queries; i++)
        dsu.AreConnected(Random.Next(n), Random.Next(n));
    stopwatch.Stop();
    Console.WriteLine($"DSU: {stopwatch.ElapsedMilliseconds}ms");

    // BFS approach (for comparison)
    stopwatch.Restart();
    var adj = new List<int>[n];
    for (int i = 0; i < n; i++) adj[i] = new List<int>();
    for (int i = 0; i < n - 1; i++)
    {
        adj[i].Add(i + 1);
        adj[i + 1].Add(i);
    }
    for (int i = 0; i < queries; i++)
        BFSConnected(adj, Random.Next(n), Random.Next(n));
    stopwatch.Stop();
    Console.WriteLine($"BFS: {stopwatch.ElapsedMilliseconds}ms");
}
```

**Expected Results:** DSU ≈ 10-100x faster depending on graph density.

---

### **10. Interactive Problem-Solving Simulation**

#### **Mock Interview Problem**

**Problem:** LeetCode 547–Number of Provinces

```
Input: isConnected = [[1,1,0],[1,1,1],[0,1,1]]
Output: 2

Explanation:
- City 0 and 1 are connected
- City 1 and 2 are connected
- So city 0 and 2 are indirectly connected
- Total provinces (components): 2

Given: n×n matrix where isConnected[i][j] = 1 means city i and j are connected
Find: Number of Province (connected components)
```

#### **Scaffolded Solution**

```
Time: 25 minutes

[00:00-03:00] Understanding
Q: "What does connected mean?"
A: Direct or indirect connection through intermediate cities

Q: "What's the output?"
A: Count of connected components

Q: "Can a city be connected to itself?"
A: Yes, isConnected[i][i] = 1 always

[03:00-05:00] Approach
"I'll use DSU because:
1. We need to group cities (union)
2. Count distinct groups (connected components)
3. DSU is efficient for this"

[05:00-20:00] Coding

public int FindCircleNum(int[][] isConnected)
{
    int n = isConnected.Length;
    var d su = new DisjointSetUnionOptimized(n);

    // Union directly connected cities
    for (int i = 0; i < n; i++)
    {
        for (int j = i + 1; j < n; j++)
        {
            if (isConnected[i][j] == 1)
            {
                dsu.Union(i, j);
            }
        }
    }

    // Count distinct roots (provinces)
    var roots = new HashSet<int>();
    for (int i = 0; i < n; i++)
    {
        roots.Add(dsu.Find(i));
    }

    return roots.Count;
}

Time: O(n² + α(n)) for iteration + union operations
Space: O(n) for DSU array

[20:00-23:00] Testing

isConnected = [[1,1,0],[1,1,1],[0,1,1]]
- Union(0,1): root 0
- Union(1,2): merge 2 with 0's tree
- Count roots: {0} → size 1? No!
- Debug: After Union(1,2), both 0,1,2 in same tree
- Find(0)=0, Find(1)=0, Find(2)=0 → 1 province

isConnected = [[1,0,0],[0,1,0],[0,0,1]]
- No unions
- Find(0)=0, Find(1)=1, Find(2)=2 → 3 provinces ✓

[23:00-25:00] Optimization discussion
Q: "Can you improve this?"
A: "Current is optimal O(n²) since we must check all pairs.
   If we used BFS instead: O(n²) too but with worse constant factors.
   DSU is best here."
```

---

## **Quick Reference: DSU Template for Interviews**

Copy this into any interview problem:

```csharp
class DSU {
    private int[] parent;
    private int[] rank;

    public DSU(int n) {
        parent = new int[n];
        rank = new int[n];
        for (int i = 0; i < n; i++) {
            parent[i] = i;
            rank[i] = 0;
        }
    }

    public int Find(int x) {
        if (parent[x] != x)
            parent[x] = Find(parent[x]);
        return parent[x];
    }

    public void Union(int x, int y) {
        int px = Find(x), py = Find(y);
        if (px == py) return;
        if (rank[px] < rank[py]) {
            parent[px] = py;
        } else if (rank[px] > rank[py]) {
            parent[py] = px;
        } else {
            parent[py] = px;
            rank[px]++;
        }
    }

    public bool Connected(int x, int y) => Find(x) == Find(y);
}
```

---

## **Success Metrics for DSU Mastery**

- ✅ **Conceptual:** Explain path compression + union by rank to a non-engineer
- ✅ **Implementation:** Code optimized DSU from scratch in <5 minutes
- ✅ **Pattern Recognition:** Identify "this is a DSU problem" in <2 minutes
- ✅ **Problem Solving:** Solve medium DSU problems in 15-20 minutes
- ✅ **Communication:** Explain approach while coding fluently
- ✅ **Edge Cases:** Identify corner cases proactively

---
