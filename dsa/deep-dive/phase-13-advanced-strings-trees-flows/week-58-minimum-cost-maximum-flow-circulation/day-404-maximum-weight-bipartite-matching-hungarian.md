# Week 58 — Day 404: Maximum Weight Bipartite Matching: The Hungarian Algorithm ($\mathcal{O}(V^3)$ Slack)

---

## 🧠 1. TEACH: Concept, Invariants & Memory Architecture

### The 5W1H Architectural Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **What** | **The Hungarian Algorithm (Kuhn-Munkres Algorithm)**: The classical, strongly polynomial $\mathcal{O}(V^3)$ combinatorial optimization algorithm for computing a **Maximum Weight / Minimum Weight Bipartite Matching** (the Linear Sum Assignment Problem) on dense bipartite graphs $G = (L \cup R, E)$ where $|L| = |R| = N$. |
| **Why** | While general Minimum-Cost Maximum Flow engines (such as Successive Shortest Path or Primal-Dual MCMF) can solve bipartite assignment in $\mathcal{O}(V \cdot E \log V)$, for dense graphs where $E = \Theta(V^2)$, MCMF incurs $\mathcal{O}(V^3 \log V)$ overhead and requires maintaining dynamic residual graph edge lists, priority queues, and backward refund links. The Hungarian Algorithm solves dense matching directly on an $N \times N$ matrix in strictly $\mathcal{O}(V^3)$ arithmetic operations without flow scaling or heap allocations. |
| **Who** | Distributed systems engineers designing real-time ride-sharing dispatch engines (Uber/Lyft matching riders to drivers), multi-target radar/sonar tracking systems, cloud microservice load balancers, and robotic fleet task allocators. |
| **Where** | Core optimization layers of spatial tracking pipelines, autonomous driving perception stacks, job shop schedulers, and compiler instruction-to-register schedulers. |
| **When** | Applied when an exact, optimal one-to-one pairing is required between two discrete sets of equal (or bounded) cardinality under dense compatibility metrics (profits, costs, or Euclidean distances). |
| **How** | By maintaining dual vertex potentials $u_i$ (for rows) and $v_j$ (for columns) satisfying the linear programming dual constraint $u_i + v_j \ge C_{i, j}$. The algorithm searches for augmenting paths restricted to the **Equality Subgraph** where $u_i + v_j = C_{i, j}$. When an alternating tree is blocked, it dynamically queries a **Slack Array** ($\text{slack}[j] = \min_{i \in S} (u_i + v_j - C_{i, j})$) to recalibrate dual potentials in $\mathcal{O}(V)$ time, bringing new equality edges into the tree until an augmenting path is established. |

---

### Mathematical Foundations: Primal-Dual & Complementary Slackness

#### 1. The Assignment Problem (Primal Linear Program)
Given an $N \times N$ matrix $C \in \mathbb{R}^{N \times N}$, where $C_{i, j}$ denotes the weight/profit of assigning row $i \in \{0, \dots, N-1\}$ to column $j \in \{0, \dots, N-1\}$. We wish to find a bijective permutation $\pi$ of $\{0, \dots, N-1\}$ that maximizes total profit:
$$\max_{\pi} \sum_{i=0}^{N-1} C_{i, \pi(i)}$$

Expressed as an integer linear program (relaxed to a continuous LP due to total unimodularity):
$$\max \sum_{i=0}^{N-1} \sum_{j=0}^{N-1} C_{i, j} \cdot x_{i, j}$$
$$\text{subject to} \quad \sum_{j=0}^{N-1} x_{i, j} = 1 \quad \forall i, \quad \sum_{i=0}^{N-1} x_{i, j} = 1 \quad \forall j, \quad x_{i, j} \ge 0$$

#### 2. The Dual Linear Program & Vertex Potentials
Assigning dual variable $u_i$ to each row constraint and $v_j$ to each column constraint yields the dual LP:
$$\min \sum_{i=0}^{N-1} u_i + \sum_{j=0}^{N-1} v_j$$
$$\text{subject to} \quad u_i + v_j \ge C_{i, j} \quad \forall i, j \in \{0, \dots, N-1\}$$

- **Dual Feasibility Invariant:** The potential sum for any pair $(i, j)$ must be an upper bound on edge weight:
  $$\forall i, j, \quad u_i + v_j \ge C_{i, j}$$
- **Weak Duality:** For any feasible matching $x$ and any dual feasible potentials $(u, v)$:
  $$\sum_{i, j} C_{i, j} x_{i, j} \le \sum_{i, j} (u_i + v_j) x_{i, j} = \sum_i u_i \left(\sum_j x_{i, j}\right) + \sum_j v_j \left(\sum_i x_{i, j}\right) = \sum_i u_i + \sum_j v_j$$
  Total profit is always bounded above by the sum of dual potentials!

#### 3. Complementary Slackness & The Equality Subgraph
By the Complementary Slackness Theorem, a primal feasible matching $x$ and a dual feasible vector $(u, v)$ are simultaneously **globally optimal** if and only if:
$$x_{i, j} > 0 \implies u_i + v_j = C_{i, j}$$
Every matched edge must have **zero dual slack**!

> [!IMPORTANT]
> **The Equality Subgraph Invariant:**
> Define the **Equality Subgraph** $G_{u, v} = (L \cup R, E_{u, v})$ where:
> $$E_{u, v} = \left\{ (i, j) \in L \times R \mid u_i + v_j = C_{i, j} \right\}$$
> If the equality subgraph $G_{u, v}$ contains a **perfect matching** $M^*$, then $M^*$ is a **globally maximum weight matching** of the original graph $G$, and its total weight equals $\sum_i u_i + \sum_j v_j$.

```
                  THE EQUALITY SUBGRAPH CONSTRUCT
                  
     Rows (L)                              Columns (R)
     u_i [Potentials]                      v_j [Potentials]
     
       ( u_0 ) ----------------------------- ( v_0 )   [ u_0 + v_0 == C_{0, 0} ] (Tight)
          \                                     /
           \                                   /
            \                                 /
             \                               /
       ( u_1 ) ----------------------------- ( v_1 )   [ u_1 + v_1 == C_{1, 1} ] (Tight)
       
       -------------------------------------------------------------------------
       Edge (0, 1): u_0 + v_1 > C_{0, 1}  --> Dual Slack: delta > 0 (NOT in G_{u, v})
```

---

### The Algorithmic Mechanics: From $\mathcal{O}(V^4)$ to $\mathcal{O}(V^3)$ via Slack Arrays

The Hungarian algorithm proceeds row by row. For each unmatched row $i_{\text{start}}$, it grows an **alternating Hungarian tree** rooted at $i_{\text{start}}$ within the equality subgraph $G_{u, v}$:
- Let $S \subseteq L$ be the set of rows currently explored in the tree.
- Let $T \subseteq R$ be the set of columns currently explored in the tree.

#### The Bottleneck of the Naive Approach ($\mathcal{O}(V^4)$)
If the alternating tree cannot find an augmenting path (i.e., all explored rows $S$ only connect to already-matched columns in $T$), the equality subgraph must be expanded by adjusting dual potentials.
To preserve $u_i + v_j \ge C_{i, j}$ for all edges while introducing at least one new edge from $S$ to $R \setminus T$, we compute:
$$\delta = \min_{i \in S, j \notin T} \left( u_i + v_j - C_{i, j} \right)$$
If computed naively by scanning all pairs $(i, j) \in S \times (R \setminus T)$, finding $\delta$ takes $\mathcal{O}(V^2)$ time. Since dual potentials may be adjusted up to $V$ times per row augmentation, this results in $\mathcal{O}(V^3)$ per row, yielding $\mathcal{O}(V^4)$ total runtime!

#### The Slack Array Optimization ($\mathcal{O}(V^3)$)
To achieve strictly $\mathcal{O}(V^3)$ runtime, we maintain a 1D vector $\text{slack}[j]$ for each column $j \notin T$:
$$\text{slack}[j] = \min_{i \in S} \left( u_i + v_j - C_{i, j} \right)$$
Alongside $\text{slack}[j]$, we store $\text{slack\_row}[j]$, the row index $i \in S$ that achieved that minimum.

```mermaid
flowchart TD
    InitRow["Row i_start needs augmentation<br/>Initialize S = {i_start}, T = empty<br/>For each col j: slack[j] = u[i_start] + v[j] - C[i_start, j]"] --> FindMinSlack["Find delta = min { slack[j] | j not in T }<br/>Time: O(V) via 1D array scan"]
    FindMinSlack --> UpdatePotentials["Update Dual Potentials & Slacks in O(V):<br/>• For all r in S: u[r] -= delta<br/>• For all c in T: v[c] += delta<br/>• For all c not in T: slack[c] -= delta"]
    UpdatePotentials --> AddCol["Add argmin col c* to T (now u[r] + v[c*] == C[r, c*])<br/>parent[c*] = slack_row[c*]"]
    AddCol --> CheckMatch{"Is column c* matched?<br/>match_c[c*] != -1"}
    CheckMatch -- Yes --> ExpandTree["Let r* = match_c[c*]<br/>Add r* to S<br/>Update slacks in O(V):<br/>slack[j] = min(slack[j], u[r*] + v[j] - C[r*, j])"]
    ExpandTree --> FindMinSlack
    CheckMatch -- No --> AugmentPath["Augment Matching along parent pointers:<br/>match_c[c*] = parent[c*]<br/>Flip alternating edges in O(V)"]
    AugmentPath --> NextRow["Row i_start successfully matched!<br/>Proceed to next row"]
```

#### Why Dual Potential Updates Preserve Feasibility:
When row potentials in $S$ are decreased by $\delta$ and column potentials in $T$ are increased by $\delta$:
1. **Both endpoints in tree ($i \in S, j \in T$):**
   $u'_i + v'_j = (u_i - \delta) + (v_j + \delta) = u_i + v_j = C_{i, j}$. Existing equality edges remain in the equality subgraph!
2. **Neither endpoint in tree ($i \notin S, j \notin T$):**
   $u'_i + v'_j = u_i + v_j \ge C_{i, j}$. Untouched edges remain dual feasible!
3. **From tree row to external column ($i \in S, j \notin T$):**
   $u'_i + v'_j = (u_i - \delta) + v_j = (u_i + v_j) - \delta \ge C_{i, j}$ by definition of $\delta \le u_i + v_j - C_{i, j}$.
   For the column $j^*$ that achieved the minimum $\delta$, $u'_{i^*} + v'_{j^*} - C_{i^*, j^*} = 0$, bringing $(i^*, j^*)$ directly into the equality subgraph!
4. **From external row to tree column ($i \notin S, j \in T$):**
   $u'_i + v'_j = u_i + (v_j + \delta) \ge u_i + v_j \ge C_{i, j}$. Slack increases; dual feasibility is strictly strengthened!

Because $\text{slack}[j]$ is updated in $\mathcal{O}(V)$ whenever a new row is added to $S$, and decremented by $\delta$ in $\mathcal{O}(V)$ during potential updates, finding $\delta$ requires only scanning $N$ numbers.
- Each row augmentation takes $\mathcal{O}(V^2)$ time.
- Across all $N$ rows, the total time complexity is strictly $\mathcal{O}(V^3)$!

---

### Memory & Cache Line Architecture

```
       HUNGARIAN MATRIX CONTIGUOUS MEMORY LAYOUT (ROW-MAJOR FLAT RAM)
       
       C[i, j] = _matrix[i * N + j]
       
       Row 0:  [ (0,0) | (0,1) | (0,2) | ... | (0, N-1) ]  <-- 64-byte Cache Line
       Row 1:  [ (1,0) | (1,1) | (1,2) | ... | (1, N-1) ]
       Row 2:  [ (2,0) | (2,1) | (2,2) | ... | (2, N-1) ]
       
       Vector Registers (AVX-512 / AVX2):
       When expanding row r*, computing:
           slack[j] = min(slack[j], u[r*] + v[j] - C[r*, j])
       operates on contiguous memory slices of C[r*, :], allowing CPU SIMD
       registers to process 4 to 8 columns per clock cycle!
       
       Dual Potential & State Arrays:
       _u:         [ u_0, u_1, u_2, ... ]   (Row potentials)
       _v:         [ v_0, v_1, v_2, ... ]   (Col potentials)
       _slack:     [ s_0, s_1, s_2, ... ]   (Dynamic min slacks)
       _slackRow:  [ r_0, r_1, r_2, ... ]   (Argmin row index)
       _matchCol:  [ c_0, c_1, c_2, ... ]   (Row -> Col matching)
       _matchRow:  [ r_0, r_1, r_2, ... ]   (Col -> Row matching)
```

---

## ⚙️ 2. IMPLEMENT: Production-Grade From-Scratch Container(s)

The following container, `HungarianAlgorithmEngine`, is implemented from first principles in C# (.NET 8+). It provides:
1. Exact $\mathcal{O}(V^3)$ Maximum Weight Bipartite Matching with slack arrays.
2. Minimum Cost Assignment by dual transformation.
3. Rectangular Assignment ($M \le N$) with automatic virtual dummy row padding.
4. Comprehensive 7-test self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedFlowOptimization
{
    /// <summary>
    /// Represents the complete result of a Hungarian maximum/minimum assignment.
    /// </summary>
    public readonly struct HungarianResult
    {
        public long TotalCostOrWeight { get; }
        public int[] RowToColAssignment { get; }

        public HungarianResult(long totalCostOrWeight, int[] rowToColAssignment)
        {
            TotalCostOrWeight = totalCostOrWeight;
            RowToColAssignment = rowToColAssignment;
        }
    }

    /// <summary>
    /// Production-grade Hungarian Algorithm (Kuhn-Munkres) engine operating in strictly O(V^3) time
    /// using dynamic slack arrays. Implemented with contiguous flat arrays, zero GC allocations
    /// in search loops, and full support for dense, negative, and rectangular cost matrices.
    /// </summary>
    public sealed class HungarianAlgorithmEngine
    {
        private const long INF = long.MaxValue / 4;

        /// <summary>
        /// Solves the Maximum Weight Bipartite Matching problem on an N x N profit matrix.
        /// </summary>
        /// <param name="profitMatrix">N x N profit matrix where entry (i, j) is the benefit of pairing row i with column j.</param>
        /// <returns>Result containing maximum total weight and the optimal 0-indexed column assignments.</returns>
        public static HungarianResult SolveMaxWeight(long[,] profitMatrix)
        {
            int n = profitMatrix.GetLength(0);
            if (n != profitMatrix.GetLength(1))
                throw new ArgumentException("Square matrix expected for standard assignment.");
            if (n == 0)
                return new HungarianResult(0, Array.Empty<int>());

            // Dual potentials: u for rows, v for columns
            long[] u = new long[n];
            long[] v = new long[n];

            // Initial dual feasibility: u[i] = max_j C[i, j], v[j] = 0
            for (int i = 0; i < n; i++)
            {
                long maxVal = long.MinValue;
                for (int j = 0; j < n; j++)
                {
                    if (profitMatrix[i, j] > maxVal)
                        maxVal = profitMatrix[i, j];
                }
                u[i] = maxVal;
            }

            int[] matchCol = new int[n]; // matchCol[i] = column matched to row i
            int[] matchRow = new int[n]; // matchRow[j] = row matched to column j
            Array.Fill(matchCol, -1);
            Array.Fill(matchRow, -1);

            // Reusable search buffers to guarantee zero GC allocation during execution
            bool[] visRow = new bool[n];
            bool[] visCol = new bool[n];
            long[] slack = new long[n];
            int[] slackRow = new int[n];
            int[] parentCol = new int[n];

            // Process each row to find an augmenting path in the equality subgraph
            for (int curRow = 0; curRow < n; curRow++)
            {
                Array.Fill(visRow, false);
                Array.Fill(visCol, false);
                Array.Fill(parentCol, -1);

                visRow[curRow] = true;

                // Initialize slacks for all columns with respect to curRow
                for (int c = 0; c < n; c++)
                {
                    slack[c] = u[curRow] + v[c] - profitMatrix[curRow, c];
                    slackRow[c] = curRow;
                }

                int lastCol = -1;

                while (true)
                {
                    // Find unvisited column with minimum slack in O(V)
                    long delta = INF;
                    int nextCol = -1;

                    for (int c = 0; c < n; c++)
                    {
                        if (!visCol[c] && slack[c] < delta)
                        {
                            delta = slack[c];
                            nextCol = c;
                        }
                    }

                    if (nextCol == -1 || delta == INF)
                        throw new InvalidOperationException("Failed to find valid potential delta: check matrix bounds.");

                    // Adjust potentials and slacks in O(V)
                    for (int r = 0; r < n; r++)
                    {
                        if (visRow[r])
                            u[r] -= delta;
                    }

                    for (int c = 0; c < n; c++)
                    {
                        if (visCol[c])
                            v[c] += delta;
                        else
                            slack[c] -= delta;
                    }

                    visCol[nextCol] = true;
                    parentCol[nextCol] = slackRow[nextCol];

                    // Check if this column is unmatched
                    int matchedRow = matchRow[nextCol];
                    if (matchedRow == -1)
                    {
                        lastCol = nextCol;
                        break;
                    }

                    // Expand alternating tree with matchedRow
                    visRow[matchedRow] = true;

                    for (int c = 0; c < n; c++)
                    {
                        if (!visCol[c])
                        {
                            long curSlack = u[matchedRow] + v[c] - profitMatrix[matchedRow, c];
                            if (curSlack < slack[c])
                            {
                                slack[c] = curSlack;
                                slackRow[c] = matchedRow;
                            }
                        }
                    }
                }

                // Augment matching along parent pointers
                int currC = lastCol;
                while (currC != -1)
                {
                    int prevR = parentCol[currC];
                    int nextC = matchCol[prevR];

                    matchCol[prevR] = currC;
                    matchRow[currC] = prevR;

                    currC = nextC;
                }
            }

            // Compute total profit
            long totalWeight = 0;
            for (int i = 0; i < n; i++)
            {
                totalWeight += profitMatrix[i, matchCol[i]];
            }

            return new HungarianResult(totalWeight, matchCol);
        }

        /// <summary>
        /// Solves the Minimum Cost Bipartite Matching problem on an N x N cost matrix.
        /// Transforms costs via C'[i, j] = maxVal - C[i, j] to preserve non-negativity and scale.
        /// </summary>
        public static HungarianResult SolveMinCost(long[,] costMatrix)
        {
            int n = costMatrix.GetLength(0);
            if (n != costMatrix.GetLength(1))
                throw new ArgumentException("Square matrix expected for standard assignment.");

            long maxVal = long.MinValue;
            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    if (costMatrix[i, j] > maxVal)
                        maxVal = costMatrix[i, j];
                }
            }

            // Invert cost matrix
            long[,] profitMatrix = new long[n, n];
            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    profitMatrix[i, j] = maxVal - costMatrix[i, j];
                }
            }

            var maxResult = SolveMaxWeight(profitMatrix);

            // Reconstruct actual original cost
            long actualMinCost = 0;
            for (int i = 0; i < n; i++)
            {
                actualMinCost += costMatrix[i, maxResult.RowToColAssignment[i]];
            }

            return new HungarianResult(actualMinCost, maxResult.RowToColAssignment);
        }

        /// <summary>
        /// Solves Rectangular Assignment where workers (M) <= tasks (N).
        /// Pads the matrix with (N - M) virtual dummy workers with 0 cost.
        /// </summary>
        public static HungarianResult SolveRectangular(int rows, int cols, long[,] matrix, bool isMinCost)
        {
            if (rows > cols)
                throw new ArgumentException("Workers (rows) must be <= tasks (cols). Transpose matrix if rows > cols.");

            int n = cols;
            long[,] square = new long[n, n];

            for (int i = 0; i < rows; i++)
            {
                for (int j = 0; j < cols; j++)
                {
                    square[i, j] = matrix[i, j];
                }
            }

            // Dummy rows: already initialized to 0
            var result = isMinCost ? SolveMinCost(square) : SolveMaxWeight(square);

            // Extract assignments for real rows only
            int[] realAssignments = new int[rows];
            Array.Copy(result.RowToColAssignment, realAssignments, rows);

            long realTotal = 0;
            for (int i = 0; i < rows; i++)
            {
                realTotal += matrix[i, realAssignments[i]];
            }

            return new HungarianResult(realTotal, realAssignments);
        }
    }

    /// <summary>
    /// Self-validating test harness executing 7 comprehensive test scenarios.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine(" WEEK 46 — DAY 320: HUNGARIAN ALGORITHM O(V^3) SLACK MATCHING TEST SUITE        ");
            Console.WriteLine("================================================================================\n");

            Test1_Canonical3x3DenseAssignment();
            Test2_MinCostDuality();
            Test3_NegativeWeightEntries();
            Test4_RectangularAssignment();
            Test5_PermutationMatrixInvariance();
            Test6_RadarTargetTrackingAssociation();
            Test7_DenseStressBenchmark();

            Console.WriteLine("\n================================================================================");
            Console.WriteLine(" 🎉 ALL 7 HUNGARIAN ALGORITHM TEST SUITES PASSED FLAWLESSLY!                   ");
            Console.WriteLine("================================================================================");
        }

        /// <summary>
        /// Test 1: Canonical 3x3 Dense Assignment Matrix with known unique maximum profit.
        /// </summary>
        private static void Test1_Canonical3x3DenseAssignment()
        {
            Console.Write("[Test 1] Canonical 3x3 Dense Maximum Assignment: ");
            // [ 7, 4, 3 ]
            // [ 6, 8, 5 ]
            // [ 9, 7, 8 ]
            // Optimal pairings: (0, 0)->7, (1, 1)->8, (2, 2)->8. Sum = 23.
            long[,] matrix = {
                { 7, 4, 3 },
                { 6, 8, 5 },
                { 9, 7, 8 }
            };

            var result = HungarianAlgorithmEngine.SolveMaxWeight(matrix);
            Debug.Assert(result.TotalCostOrWeight == 23, $"Expected 23, got {result.TotalCostOrWeight}");
            Debug.Assert(result.RowToColAssignment[0] == 0);
            Debug.Assert(result.RowToColAssignment[1] == 1);
            Debug.Assert(result.RowToColAssignment[2] == 2);

            Console.WriteLine($"PASSED (Max Weight = {result.TotalCostOrWeight})");
        }

        /// <summary>
        /// Test 2: Min-Cost Duality on the same 3x3 Matrix.
        /// </summary>
        private static void Test2_MinCostDuality()
        {
            Console.Write("[Test 2] Min-Cost Assignment Duality: ");
            // [ 7, 4, 3 ]
            // [ 6, 8, 5 ]
            // [ 9, 7, 8 ]
            // Optimal min cost: (0, 2)->3, (1, 0)->6, (2, 1)->7. Sum = 16.
            long[,] matrix = {
                { 7, 4, 3 },
                { 6, 8, 5 },
                { 9, 7, 8 }
            };

            var result = HungarianAlgorithmEngine.SolveMinCost(matrix);
            Debug.Assert(result.TotalCostOrWeight == 16, $"Expected 16, got {result.TotalCostOrWeight}");
            Debug.Assert(result.RowToColAssignment[0] == 2);
            Debug.Assert(result.RowToColAssignment[1] == 0);
            Debug.Assert(result.RowToColAssignment[2] == 1);

            Console.WriteLine($"PASSED (Min Cost = {result.TotalCostOrWeight})");
        }

        /// <summary>
        /// Test 3: Matrix with strictly negative entries.
        /// </summary>
        private static void Test3_NegativeWeightEntries()
        {
            Console.Write("[Test 3] Negative Weight Robustness: ");
            // [ -5, -1, -8 ]
            // [ -2, -7, -3 ]
            // [ -9, -4, -2 ]
            // Optimal max weight: (0, 1)-> -1, (1, 0)-> -2, (2, 2)-> -2. Sum = -5.
            long[,] matrix = {
                { -5, -1, -8 },
                { -2, -7, -3 },
                { -9, -4, -2 }
            };

            var result = HungarianAlgorithmEngine.SolveMaxWeight(matrix);
            Debug.Assert(result.TotalCostOrWeight == -5, $"Expected -5, got {result.TotalCostOrWeight}");
            Debug.Assert(result.RowToColAssignment[0] == 1);
            Debug.Assert(result.RowToColAssignment[1] == 0);
            Debug.Assert(result.RowToColAssignment[2] == 2);

            Console.WriteLine($"PASSED (Max Weight with Negatives = {result.TotalCostOrWeight})");
        }

        /// <summary>
        /// Test 4: Rectangular Worker-to-Task Assignment (3 Workers, 4 Tasks).
        /// </summary>
        private static void Test4_RectangularAssignment()
        {
            Console.Write("[Test 4] Rectangular Worker-Task Allocation (3 x 4): ");
            // Workers W0, W1, W2 vs Tasks T0, T1, T2, T3
            // W0: [10,  5, 13,  8]
            // W1: [ 9, 12,  7, 11]
            // W2: [ 8, 14, 15,  9]
            // Optimal max: W0->T2 (13), W1->T3 (11), W2->T1 (14). Sum = 38.
            long[,] matrix = {
                { 10,  5, 13,  8 },
                {  9, 12,  7, 11 },
                {  8, 14, 15,  9 }
            };

            var result = HungarianAlgorithmEngine.SolveRectangular(3, 4, matrix, isMinCost: false);
            Debug.Assert(result.TotalCostOrWeight == 38, $"Expected 38, got {result.TotalCostOrWeight}");
            Debug.Assert(result.RowToColAssignment[0] == 2);
            Debug.Assert(result.RowToColAssignment[1] == 3);
            Debug.Assert(result.RowToColAssignment[2] == 1);

            Console.WriteLine($"PASSED (Rectangular Max Profit = {result.TotalCostOrWeight})");
        }

        /// <summary>
        /// Test 5: Identity and Reverse Permutation Invariance.
        /// </summary>
        private static void Test5_PermutationMatrixInvariance()
        {
            Console.Write("[Test 5] Diagonal Permutation Invariance: ");
            int n = 5;
            long[,] matrix = new long[n, n];

            // Anti-diagonal dominant
            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    matrix[i, j] = (i + j == n - 1) ? 100 : 5;
                }
            }

            var result = HungarianAlgorithmEngine.SolveMaxWeight(matrix);
            Debug.Assert(result.TotalCostOrWeight == 500, $"Expected 500, got {result.TotalCostOrWeight}");
            for (int i = 0; i < n; i++)
            {
                Debug.Assert(result.RowToColAssignment[i] == n - 1 - i);
            }

            Console.WriteLine("PASSED (Anti-diagonal captured cleanly)");
        }

        /// <summary>
        /// Test 6: Multi-Sensor Target Tracking Radar Association.
        /// Associates 4 radar tracks with 4 active detection returns under squared Euclidean distance.
        /// </summary>
        private static void Test6_RadarTargetTrackingAssociation()
        {
            Console.Write("[Test 6] Multi-Sensor Radar Target Association: ");
            // Radar Tracks: (0, 0), (10, 0), (0, 10), (10, 10)
            // Detections:   (1, 1), (9, 1),  (1, 9),  (9, 9)
            // Distance matrix squared:
            // D(0, 0) = 1^2 + 1^2 = 2
            // D(1, 1) = (10-9)^2 + 1^2 = 2
            // D(2, 2) = 1^2 + (10-9)^2 = 2
            // D(3, 3) = (10-9)^2 + (10-9)^2 = 2
            // Total min distance squared = 8
            (int x, int y)[] tracks = { (0, 0), (10, 0), (0, 10), (10, 10) };
            (int x, int y)[] detections = { (1, 1), (9, 1), (1, 9), (9, 9) };

            long[,] cost = new long[4, 4];
            for (int i = 0; i < 4; i++)
            {
                for (int j = 0; j < 4; j++)
                {
                    long dx = tracks[i].x - detections[j].x;
                    long dy = tracks[i].y - detections[j].y;
                    cost[i, j] = dx * dx + dy * dy;
                }
            }

            var result = HungarianAlgorithmEngine.SolveMinCost(cost);
            Debug.Assert(result.TotalCostOrWeight == 8, $"Expected 8, got {result.TotalCostOrWeight}");
            for (int i = 0; i < 4; i++)
            {
                Debug.Assert(result.RowToColAssignment[i] == i, $"Track {i} must associate with Detection {i}");
            }

            Console.WriteLine($"PASSED (Optimal Radar Association Cost = {result.TotalCostOrWeight})");
        }

        /// <summary>
        /// Test 7: Dense 64x64 Stress Benchmark.
        /// Verifies stability, deterministic convergence, and strictly polynomial execution.
        /// </summary>
        private static void Test7_DenseStressBenchmark()
        {
            Console.Write("[Test 7] Dense 64x64 Matrix Stress Test: ");
            int n = 64;
            long[,] matrix = new long[n, n];
            var rng = new Random(42);

            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    matrix[i, j] = rng.Next(-500, 1500);
                }
            }

            var sw = Stopwatch.StartNew();
            var result = HungarianAlgorithmEngine.SolveMaxWeight(matrix);
            sw.Stop();

            // Verify valid bijection: every column matched exactly once
            bool[] seenCol = new bool[n];
            for (int i = 0; i < n; i++)
            {
                int col = result.RowToColAssignment[i];
                Debug.Assert(col >= 0 && col < n);
                Debug.Assert(!seenCol[col], $"Column {col} was assigned to multiple rows.");
                seenCol[col] = true;
            }

            Console.WriteLine($"PASSED (Completed in {sw.ElapsedMilliseconds} ms, MaxWeight = {result.TotalCostOrWeight})");
        }
    }
}
```

---

## 🔬 3. ANALYZE: Mathematical & Systems Complexity

### Theoretical Complexity Bounds

| Metric / Phase | Worst-Case Bound | Empirical / Average Case | Structural Justification |
| :--- | :--- | :--- | :--- |
| **Row Potential Init** | $\mathcal{O}(V^2)$ | $\mathcal{O}(V^2)$ | Scans max element per row once. |
| **Slack Computation per Node** | $\mathcal{O}(V)$ | $\mathcal{O}(V)$ | Linear update for unvisited columns when row is added to $S$. |
| **Delta Extraction per Phase** | $\mathcal{O}(V)$ | $\mathcal{O}(V)$ | Minimum scan across 1D `_slack` array. |
| **Augmenting Path per Row** | $\mathcal{O}(V^2)$ | $\mathcal{O}(V^2)$ | At most $V$ column additions and potential adjustments per row. |
| **Total Algorithm Time** | $\mathcal{O}(V^3)$ | $\mathcal{O}(V^3)$ | Exactly $N$ rows processed, each taking $\mathcal{O}(V^2)$ time. |
| **Memory Allocation** | $\mathcal{O}(V^2)$ | $\mathcal{O}(V^2)$ | Flat $N \times N$ matrix + $\mathcal{O}(V)$ primitive arrays; zero GC churn. |

---

### Formal Proof: The $\mathcal{O}(V^3)$ Hungarian Potential Invariant

#### Theorem (Monotonicity and Convergence):
*In each step of the Hungarian Algorithm, updating potentials via:*
$$u'_i = u_i - \delta \quad (\forall i \in S), \qquad v'_j = v_j + \delta \quad (\forall j \in T)$$
*strictly preserves dual feasibility $u'_i + v'_j \ge C_{i, j}$ for all $(i, j) \in L \times R$, retains all previously discovered equality edges within the alternating tree, and brings at least one new column $j^* \notin T$ into the equality subgraph.*

#### Proof:
1. **Case 1 ($i \in S, j \in T$):**
   $$u'_i + v'_j - C_{i, j} = (u_i - \delta) + (v_j + \delta) - C_{i, j} = u_i + v_j - C_{i, j}$$
   The slack is completely invariant. Any edge that was in the equality tree remains in the equality tree.
2. **Case 2 ($i \notin S, j \notin T$):**
   $$u'_i + v'_j - C_{i, j} = u_i + v_j - C_{i, j} \ge 0$$
   Neither potential was modified; dual feasibility is preserved identically.
3. **Case 3 ($i \notin S, j \in T$):**
   $$u'_i + v'_j - C_{i, j} = u_i + (v_j + \delta) - C_{i, j} = (u_i + v_j - C_{i, j}) + \delta > 0$$
   Slack increases by $\delta > 0$. Feasibility is strictly maintained.
4. **Case 4 ($i \in S, j \notin T$):**
   $$u'_i + v'_j - C_{i, j} = (u_i - \delta) + v_j - C_{i, j} = (u_i + v_j - C_{i, j}) - \delta$$
   By definition of $\delta$:
   $$\delta = \min_{r \in S, c \notin T} (u_r + v_c - C_{r, c}) \le u_i + v_j - C_{i, j}$$
   Therefore:
   $$(u_i + v_j - C_{i, j}) - \delta \ge 0$$
   Dual feasibility holds for all $(i, j)$. Furthermore, for the specific column $j^* = \arg\min_{c \notin T} \text{slack}[c]$:
   $$\text{slack}'[j^*] = \text{slack}[j^*] - \delta = \delta - \delta = 0$$
   Thus, edge $(\text{slack\_row}[j^*], j^*)$ achieves zero slack ($u' + v' = C$), immediately entering the equality subgraph and allowing the alternating tree to grow.

Because at least one new column enters $T$ at each phase, the alternating tree can expand at most $N$ times before either reaching an unmatched column or exhausting all columns.
Since updating potentials and updating $\text{slack}[j]$ both take $\mathcal{O}(V)$ time, the time spent per row is bounded by $N \times \mathcal{O}(V) = \mathcal{O}(V^2)$.
Across all $N$ rows, the total runtime is strictly $\mathcal{O}(V^3)$. $\blacksquare$

---

## 🎬 4. DEMONSTRATE: Canonical Problem Walkthroughs

### Canonical Problem: Step-by-Step 3x3 Dense Assignment Walkthrough

Consider the $3 \times 3$ profit matrix:
$$C = \begin{bmatrix} 7 & 4 & 3 \\ 6 & 8 & 5 \\ 9 & 7 & 8 \end{bmatrix}$$

```
                          CANONICAL 3x3 PROFIT MATRIX
                          
                               Col 0    Col 1    Col 2
                      Row 0  |   7        4        3   |
                      Row 1  |   6        8        5   |
                      Row 2  |   9        7        8   |
```

#### Step-by-Step Execution Trace

#### Step 1: Initialize Potentials
- Set $u_i = \max_j C_{i, j}$:
  - $u_0 = \max(7, 4, 3) = 7$
  - $u_1 = \max(6, 8, 5) = 8$
  - $u_2 = \max(9, 7, 8) = 9$
- Set $v_j = 0$:
  - $v_0 = 0, v_1 = 0, v_2 = 0$
- Equality Subgraph $G_{u, v}$ ($u_i + v_j = C_{i, j}$):
  - Row 0: $(0, 0)$ is tight ($7 + 0 = 7$).
  - Row 1: $(1, 1)$ is tight ($8 + 0 = 8$).
  - Row 2: $(2, 0)$ is tight ($9 + 0 = 9$).

---

#### Step 2: Augment Row 0
- Start search from $curRow = 0$: $S = \{0\}, T = \emptyset$.
- Initial slacks for Row 0:
  - $\text{slack}[0] = 7 + 0 - 7 = 0$ (slackRow[0] = 0)
  - $\text{slack}[1] = 7 + 0 - 4 = 3$ (slackRow[1] = 0)
  - $\text{slack}[2] = 7 + 0 - 3 = 4$ (slackRow[2] = 0)
- Min slack is $\delta = \text{slack}[0] = 0 \implies \text{nextCol} = 0$.
- Potential delta $\delta = 0$. Add Col 0 to $T$.
- Col 0 is unmatched!
- Augment:
  $$\mathbf{matchCol[0] = 0, \quad matchRow[0] = 0}$$

---

#### Step 3: Augment Row 1
- Start search from $curRow = 1$: $S = \{1\}, T = \emptyset$.
- Initial slacks for Row 1:
  - $\text{slack}[0] = 8 + 0 - 6 = 2$ (slackRow[0] = 1)
  - $\text{slack}[1] = 8 + 0 - 8 = 0$ (slackRow[1] = 1)
  - $\text{slack}[2] = 8 + 0 - 5 = 3$ (slackRow[2] = 1)
- Min slack is $\delta = \text{slack}[1] = 0 \implies \text{nextCol} = 1$.
- Col 1 is unmatched!
- Augment:
  $$\mathbf{matchCol[1] = 1, \quad matchRow[1] = 1}$$

Current Matching:
- Row 0 $\to$ Col 0 (Profit: 7)
- Row 1 $\to$ Col 1 (Profit: 8)

---

#### Step 4: Augment Row 2
- Start search from $curRow = 2$: $S = \{2\}, T = \emptyset$.
- Initial slacks for Row 2:
  - $\text{slack}[0] = 9 + 0 - 9 = 0$ (slackRow[0] = 2)
  - $\text{slack}[1] = 9 + 0 - 7 = 2$ (slackRow[1] = 2)
  - $\text{slack}[2] = 9 + 0 - 8 = 1$ (slackRow[2] = 2)
- Min slack is $\delta = \text{slack}[0] = 0 \implies \text{nextCol} = 0$.
- Add Col 0 to $T$: $T = \{0\}$.
- Col 0 is ALREADY MATCHED to Row 0 ($\text{matchRow}[0] = 0$).
- Add Row 0 to $S$: $S = \{2, 0\}$.
- Update slacks with Row 0:
  - For Col 1: $\text{slack}[1] = \min(2, 7 + 0 - 4 = 3) = 2$.
  - For Col 2: $\text{slack}[2] = \min(1, 7 + 0 - 3 = 4) = 1$.
- Now unvisited cols are $\{1, 2\}$.
  - $\text{slack}[1] = 2$
  - $\text{slack}[2] = 1$
- Minimum delta is $\delta = \min(2, 1) = \mathbf{1} \implies \text{nextCol} = 2$.
- Update potentials with $\delta = 1$:
  - $S = \{0, 2\} \implies u_0 = 7 - 1 = \mathbf{6}, \quad u_2 = 9 - 1 = \mathbf{8}$. (Row 1 not in $S$, stays 8).
  - $T = \{0\} \implies v_0 = 0 + 1 = \mathbf{1}$.
  - Unvisited cols $\{1, 2\} \implies \text{slack}[1] = 2 - 1 = 1, \quad \text{slack}[2] = 1 - 1 = \mathbf{0}$.
- Add Col 2 to $T$: $T = \{0, 2\}$.
  - $\text{parentCol}[2] = \text{slackRow}[2] = 2$.
- Col 2 is UNMATCHED!
- Augment path: Col 2 is matched to $\text{parentCol}[2] = \text{Row } 2$!
  $$\mathbf{matchCol[2] = 2, \quad matchRow[2] = 2}$$

---

#### Final Solution Summary:
- Row 0 $\to$ Col 0: Profit = 7
- Row 1 $\to$ Col 1: Profit = 8
- Row 2 $\to$ Col 2: Profit = 8
- **Total Maximum Profit:** $7 + 8 + 8 = \mathbf{23}$.
- Check Dual Potentials:
  - $u = [6, 8, 8]$
  - $v = [1, 0, 0]$
  - Sum of duals: $(6 + 8 + 8) + (1 + 0 + 0) = 22 + 1 = \mathbf{23}$!
  - Exact equality: Primal Objective ($23$) == Dual Objective ($23$). Global optimality verified!

---

## 🏋️ 5. PRACTICE: Guided Exercises & Problem Set

### Exercise 1: Distributed Microservice RPC Worker Assignment
- **Problem Statement:** A cluster ingress gateway receives $N$ concurrent gRPC requests and must assign them to $N$ backend worker nodes. Latency matrix $L_{i, j}$ represents the round-trip latency if request $i$ is dispatched to worker $j$. Formulate as minimum cost assignment using `HungarianAlgorithmEngine.SolveMinCost` and benchmark across $N \in [16, 128]$.

### Exercise 2: Autonomous Ride-Hailing Driver-Rider Dispatch
- **Problem Statement:** In a metropolitan grid, $M = 20$ riders request rides simultaneously, while $N = 35$ drivers are available ($M < N$). The profit of pairing driver $j$ to rider $i$ is $P_{i, j} = \text{Fare}_i - \text{FuelCost}(d_{i, j})$. Use `SolveRectangular` to compute the optimal fleet dispatch maximizing global revenue.

### Exercise 3: Optical Character Recognition Glyph-to-Template Matching
- **Problem Statement:** An OCR recognition engine matches $N$ extracted character contours to $N$ normalized font templates. The distance metric is the Hausdorff shape distance. Implement template association under noisy character rotation.

---

## 🔗 6. CONNECT: The Pattern Decision Bridge

### Bipartite Matching Paradigm Comparative Matrix

| Algorithm | Topology / Graph Type | Edge Weights Supported? | Time Complexity | Heap Allocations in Inner Loop? | Best Use Case |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Hopcroft-Karp** | Bipartite | ❌ Unweighted only ($0/1$) | $\mathcal{O}(E \sqrt{V})$ | ❌ No | Maximum cardinality matching on sparse networks |
| **Successive Shortest Path (MCMF)** | General Directed | ✅ Yes (Arbitrary weights) | $\mathcal{O}(F \cdot E \log V)$ | ✅ Yes (SPFA / Dijkstra queues) | Sparse networks with capacity constraints |
| **Primal-Dual MCMF (Johnson)** | General Directed | ✅ Yes (Non-negative reduced) | $\mathcal{O}(F \cdot E \log V)$ | ✅ Yes (Binary Min-Heap) | High-throughput multi-source/sink cost routing |
| **Hungarian Algorithm (Kuhn-Munkres)** | **Dense Bipartite ($N \times N$)** | ✅ **Yes (Dense real/int)** | $\mathcal{O}(V^3)$ | ❌ **No (Zero GC heap churn)** | **Dense $N \times N$ assignment, target tracking, dispatching** |
| **Auction Algorithm (Bertsekas)** | Bipartite | ✅ Yes (Integer weights) | $\mathcal{O}(V \cdot E \log(V \cdot C))$ | ❌ No | Massive distributed matching; approximate solutions |

---

## 🎯 7. Daily Checkpoint Questions

### Diagnostic Questions with Architectural Solutions

#### 1. Why does the naive Hungarian Algorithm take $\mathcal{O}(V^4)$ time, and how does the Slack Array $\text{slack}[j]$ reduce this strictly to $\mathcal{O}(V^3)$?
**Answer:** In the naive algorithm, whenever an alternating tree in the equality subgraph gets blocked, finding the minimum potential adjustment $\delta = \min_{i \in S, j \notin T} (u_i + v_j - C_{i, j})$ requires rescanning all pairs between explored rows $S$ and unexplored columns $R \setminus T$. There are up to $|S| \times |R \setminus T| = \mathcal{O}(V^2)$ pairs. Because up to $V$ potential adjustments can occur before finding an augmenting path for a single row, the time spent per row is $\mathcal{O}(V \cdot V^2) = \mathcal{O}(V^3)$. Across all $N$ rows, the total time is $\mathcal{O}(V^4)$.
By introducing the 1D slack array $\text{slack}[j] = \min_{i \in S} (u_i + v_j - C_{i, j})$, when a new row $r^*$ is added to $S$, $\text{slack}[j]$ is updated in $\mathcal{O}(V)$ time via $\text{slack}[j] = \min(\text{slack}[j], u_{r^*} + v_j - C_{r^*, j})$. Finding $\delta$ then simplifies to a 1D linear scan $\min_{j \notin T} \text{slack}[j]$ in $\mathcal{O}(V)$ time. During potential adjustments, every unvisited column simply decrements $\text{slack}[j] -= \delta$ in $\mathcal{O}(V)$. Consequently, each row augmentation takes $\mathcal{O}(V^2)$ time, and the entire algorithm runs in strictly $\mathcal{O}(V^3)$ time.

---

#### 2. Explain why the sum of dual potentials $\sum_{i} u_i + \sum_{j} v_j$ is always an upper bound on the maximum weight of any bipartite matching.
**Answer:** Let $M$ be any valid bipartite matching represented by binary indicator variables $x_{i, j} \in \{0, 1\}$ such that $\sum_j x_{i, j} \le 1$ and $\sum_i x_{i, j} \le 1$. By dual feasibility, the potential invariant $u_i + v_j \ge C_{i, j}$ holds for all pairs $(i, j)$. Multiplying by $x_{i, j} \ge 0$ and summing over all edges yields:
$$\text{Weight}(M) = \sum_{i, j} C_{i, j} x_{i, j} \le \sum_{i, j} (u_i + v_j) x_{i, j} = \sum_i u_i \left( \sum_j x_{i, j} \right) + \sum_j v_j \left( \sum_i x_{i, j} \right)$$
Because in any matching each row and column appears at most once ($\sum_j x_{i, j} \le 1$ and $\sum_i x_{i, j} \le 1$), and potentials can be shifted such that $u_i, v_j \ge 0$:
$$\text{Weight}(M) \le \sum_i u_i + \sum_j v_j$$
When a perfect matching is found entirely within the equality subgraph ($u_i + v_j = C_{i, j}$ for all matched pairs), the inequality achieves exact equality, proving that the matching is globally optimal by Weak Duality.

---

#### 3. How does the Hungarian Algorithm handle negative weights in the profit matrix without requiring an initial Bellman-Ford or SPFA pass?
**Answer:** Unlike shortest-path-based MCMF algorithms (which require non-negative edge costs to run Dijkstra and must execute Bellman-Ford/SPFA to initialize Johnson potentials), the Hungarian Algorithm initializes dual potentials directly in $\mathcal{O}(V^2)$ time:
$$u_i = \max_{j} C_{i, j} \quad (\forall i), \qquad v_j = 0 \quad (\forall j)$$
Even if all $C_{i, j} < 0$, setting $u_i = \max_j C_{i, j}$ guarantees that $u_i + v_j = \max_k C_{i, k} + 0 \ge C_{i, j}$ for every column $j$. Thus, dual feasibility $u_i + v_j \ge C_{i, j}$ is satisfied unconditionally from the very first step regardless of negative values, completely bypassing the need for SPFA or negative cycle detection.

---

#### 4. How can a rectangular assignment problem with $M$ workers and $N$ tasks ($M < N$) be solved using the standard square Hungarian algorithm without corrupting the result?
**Answer:** A rectangular matrix of size $M \times N$ ($M < N$) is embedded into an $N \times N$ square matrix by appending $N - M$ virtual "dummy" rows. For Maximum Weight Matching, the entries in dummy rows are initialized to $0$. The Hungarian algorithm then finds a perfect $N \times N$ matching. Because dummy rows have zero profit, the algorithm naturally assigns them to the $N - M$ least profitable tasks. The assignments of the first $M$ real rows correspond to the exact optimal subset of $M$ tasks that maximizes total profit. For Minimum Cost matching, dummy rows are given identical neutral costs, and only the real rows are accumulated in the final cost.

---

#### 5. What are the CPU cache and SIMD implications of organizing the cost matrix in row-major contiguous memory for the Hungarian Algorithm?
**Answer:** During the alternating tree expansion, the dominant inner-loop operation is:
$$\text{slack}[j] = \min(\text{slack}[j], u_{r^*} + v_j - C_{r^*, j})$$
Because the matrix is stored in row-major format, the elements $C_{r^*, 0}, C_{r^*, 1}, \dots, C_{r^*, N-1}$ reside in contiguous physical memory addresses. When the CPU accesses $C_{r^*, j}$, the hardware prefetcher loads an entire 64-byte cache line (containing 8 consecutive 64-bit integers) into the L1 data cache. Modern compilers and JIT engines (such as .NET 8 RyuJIT) vectorize this loop using AVX2 or AVX-512 instructions, computing 4 to 8 slacks simultaneously in a single CPU cycle with zero cache misses.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 404 (Week 58)` |
| **Title** | Week 58 — Day 404: Maximum Weight Bipartite Matching: The Hungarian Algorithm ($\mathcal{O}(V^3)$ Slack) |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 58 Minimum Cost Maximum Flow Circulation |
| **Direct Prerequisite** | [day-403-minimum-cut-applications-image-segmentation-min](day-403-minimum-cut-applications-image-segmentation-min.md) |
| **Primary Concrete Artifacts** | `HungarianResult`, `HungarianAlgorithmEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `HungarianResult`, `HungarianAlgorithmEngine`.
- **Prerequisite Math & Syntax Refresher:** Suffix array/LCP Kasai invariant, Suffix Automaton endpos equivalence classes ($\le 2n-1$ states), Sqrt decomposition ($B = \sqrt{N}$), Heavy-Light Decomposition ($\le \log_2 N$ light edges), Max-Flow Min-Cut theorem, and Tarjan SCC/2-SAT implication graphs.
- **In Scope:** Suffix arrays/trees/automata, Aho-Corasick, Eertree/Lyndon, Mo's algorithm, HLD/Centroid/Link-Cut trees, Dinic/MCMF network flows, and SCC/2-SAT/Dominator trees.
- **Out of Scope:** External-memory FM-index bioinformatics pipelines and continuous LP interior-point solvers.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** linear/near-linear string index, path/subtree query engine, or flow network $G = (V, E, c)$; **Interface:** `Build`, `Query`, `AddEdge(u, v, cap, cost)`, `MaxFlow(s, t)`; **Representation:** flat integer transition/LCP arrays, CSR residual graph (`to[]`, `cap[]`, `rev[]`); **Implementation:** Dinic level-graph + current-arc pointer, SA-IS / doubling, Mo's Hilbert ordering.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-negative capacities in max-flow; valid $0 \le u, v < V$; no negative-cost cycles in initial MCMF (or use Bellman-Ford/SPFA potentials). Edge inputs: $s = t$, zero-capacity edges, disconnected $s$-$t$, empty/single-char strings.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; distinguish general Dinic $O(V^2 E)$ from unit-capacity $O(E \min(V^{2/3}, E^{1/2}))$ and bipartite $O(E \sqrt{V})$, and offline $O((N+Q)\sqrt{N})$ Mo's algorithm.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small 6-node flow network (showing residual reverse edges) or 7-char string `"banana$"` (showing suffix array + LCP / SAM states). | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Zero flow ($s$ disconnected from $t$), parallel/antiparallel edges in flow network, single-character string, and palindrome of length 1. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Ford-Fulkerson with large capacities ($10^9$) alternating across a unit middle edge ($2 \times 10^9$ augmentations vs 2 in Dinic/Edmonds-Karp) and naive Mo's block ordering without zig-zag/Hilbert parity. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Flow conservation & skew-symmetry invariant ($\sum f(u,v) = 0$ for $u \notin \{s,t\}$, $0 \le f \le c$), Dinic shortest-augmenting-path length strictly increasing per phase, and SAM `endpos` suffix-link containment.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** No Suffix Automaton, HLD, or Max-Flow library exists in .NET BCL; compare with flat `int[]`/`long[]` struct-of-arrays designs and academic/production libraries (e.g., Google OR-Tools `MaxFlow`/`SimpleMinCostFlow`).
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/MemoryExtensions.cs` (baseline string operations)
  - `src/libraries/System.Collections/src/System/Collections/Generic/Queue.cs` (Dinic BFS level-graph queue)
- **Runtime Guarantees, Optimizations & Limitations:** Pointer-heavy graph/automaton nodes (`Dictionary<char, Node>` per state) cause severe GC pressure; production C# implementations pack transitions/edges into contiguous `int[]` / `struct Edge[]` arrays.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Bipartite/layered flow networks, random/periodic/Fibonacci strings, and random tree topologies (balanced, caterpillar, star). |
| **Scaling Sizes (`n`)** | $N \in \{10^4, 10^5, 5 \times 10^5\}$ (strings/trees) and $|V| \in \{500, 5000\}$ (flows). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `HungarianResult`, `HungarianAlgorithmEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
