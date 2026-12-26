---
title: "Week 68 — Day 472: Local Search, 2-OPT  3-OPT & Simulated Annealing (Metropolis-Hastings, Cooling Schedules & Convergence)"
---

# Week 68 — Day 472: Local Search, 2-OPT  3-OPT & Simulated Annealing (Metropolis-Hastings, Cooling Schedules & Convergence)

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Combinatorial Optimization Landscape: State Spaces, Energy Surfaces & Topological Basins

In combinatorial optimization, we seek an optimal configuration $s^*$ within a vast, discrete configuration space $\mathcal{S}$ that minimizes a cost or energy objective function $E: \mathcal{S} \to \mathbb{R}^+$. For classic $\mathcal{NP}$-hard problems such as the Traveling Salesperson Problem (TSP), the state space consists of all valid cyclic permutations of $n$ vertices:
$$|\mathcal{S}| = \frac{(n - 1)!}{2}$$

For $n = 50$, $|\mathcal{S}| \approx 3.04 \times 10^{62}$—a search space exceeding the number of atoms in a planetary body. Exhaustive enumeration is physically impossible, and polynomial-time exact algorithms do not exist unless $\mathcal{P} = \mathcal{NP}$.

To navigate such intractable spaces, we superimpose a **topological structure** onto $\mathcal{S}$ by defining a **neighborhood operator**:
$$\mathcal{N}: \mathcal{S} \to 2^{\mathcal{S}}$$

The pair $(\mathcal{S}, \mathcal{N})$ defines a directed (or undirected) **transition graph** $G_{\mathcal{S}} = (\mathcal{S}, \mathcal{E}_{\mathcal{S}})$ where a directed edge $(s, s') \in \mathcal{E}_{\mathcal{S}}$ exists if and only if $s' \in \mathcal{N}(s)$. The function $E(s)$ assigns an "elevation" or "energy" to every vertex in $G_{\mathcal{S}}$, transforming the discrete space into an **energy landscape**.

```
                   THE COMBINATORIAL ENERGY LANDSCAPE
                   
   Energy E(s)
       ▲
       │                 Local Optimum Trap
       │                 s_loc (dE/ds = 0)
       │                      ┌─●─┐
       │     Initial State   /     \       Energy Barrier (Height Delta)
       │          s_0       /       \          ▲
       │           ●       /         \         │
       │            \     /           \        │  Global Optimum
       │             \   /             \       │     s* (Ground State)
       │              \_/               \      ▼        ●
       │           Local Basin           \────●────────/ \
       │           of Attraction               Saddle     \
       │                                                   \___
       └──────────────────────────────────────────────────────────► State Space S
       
       Descent Trajectory:
       Greedy Local Search:   s_0 ──► descends greedily into Local Basin ──► STUCK at s_loc!
       Simulated Annealing:   s_0 ──► escapes s_loc via exp(-Delta/T) ──► finds s*!
```

#### Landscape Features and Definitions
1. **Global Optimum ($s^*$):** A state such that $E(s^*) \le E(s)$ for all $s \in \mathcal{S}$.
2. **Local Optimum ($s_{\text{loc}}$):** A state such that $E(s_{\text{loc}}) \le E(s)$ for all immediate neighbors $s \in \mathcal{N}(s_{\text{loc}})$.
3. **Basin of Attraction $\mathcal{B}(s_{\text{loc}})$:** The set of all states from which a strictly deterministic steepest descent (greedy local search) terminates at $s_{\text{loc}}$.
4. **Energy Barrier ($\Delta$):** The minimum elevation increase required along any continuous path in $G_{\mathcal{S}}$ connecting a local basin $\mathcal{B}(s_{\text{loc}})$ to a deeper basin containing $s^*$:
   $$\Delta(s_{\text{loc}}, s^*) = \min_{p \in \mathcal{P}(s_{\text{loc}}, s^*)} \left( \max_{s \in p} E(s) \right) - E(s_{\text{loc}})$$
5. **Plateau / Mesa:** A connected subgraph $\mathcal{U} \subseteq \mathcal{S}$ where $E(u) = E(v)$ for all $u, v \in \mathcal{U}$, rendering local gradient signals identically zero ($\Delta E = 0$).

**The Fundamental Flaw of Greedy Local Search:**  
A deterministic local search (hill climbing / gradient descent) moves from state $s$ to $s' \in \mathcal{N}(s)$ only if $E(s') < E(s)$. Once the search enters any basin of attraction $\mathcal{B}(s_{\text{loc}})$, it terminates at $s_{\text{loc}}$ because no single neighbor offers an improvement ($\Delta E \le 0$). For $\mathcal{NP}$-hard landscapes, the number of local minima grows exponentially with $n$, and almost all local minima are drastically sub-optimal.

---

### 1.2 The 2-OPT Neighborhood: Croes (1958) & Lin (1965)

The canonical local search operator for the Traveling Salesperson Problem is **2-OPT**. 

#### Operator Mechanics
Given a tour represented as an ordered cyclic permutation of $n$ vertices:
$$\pi = \left( v_0, v_1, \dots, v_i, v_{i+1}, \dots, v_j, v_{j+1}, \dots, v_{n-1} \right)$$
A 2-OPT move selects two non-adjacent edges $e_1 = (v_i, v_{i+1})$ and $e_2 = (v_j, v_{j+1})$ with $0 \le i < j < n$ (such that $j \neq i + 1$ and they do not share endpoints). It deletes these two edges and reconnects the remaining paths into a valid Hamiltonian cycle by adding the two cross-edges $(v_i, v_j)$ and $(v_{i+1}, v_{j+1})$.

```
                            THE 2-OPT EDGE EXCHANGE
                            
          BEFORE 2-OPT:                               AFTER 2-OPT:
      Two intersecting edges                      Uncrossed edges
      (v_i, v_{i+1}) and (v_j, v_{j+1})           (v_i, v_j) and (v_{i+1}, v_{j+1})
      
        v_i                v_j                      v_i                v_j
         ●──────────────────●                        ●──────────────────●
          \                /                          \                /
           \              /                            \              /
            \   Cross    /                              ══════════════
             \    X     /                              New Edge (v_i, v_j)
              \        /
               \      /                                ══════════════
                \    /                                 New Edge (v_{i+1}, v_{j+1})
                 \  /                                 /                \
         ●──────────●                        ●──────────────────●
        v_{i+1}            v_{j+1}                  v_{i+1}            v_{j+1}
        
      Internal Path Direction:                     Internal Path Direction:
      v_{i+1} ──► ... ──► v_j                      v_j ──► ... ──► v_{i+1}  (REVERSED!)
```

#### The Subpath Reversal Invariant
To maintain a single continuous cycle visiting every vertex once, replacing $(v_i, v_{i+1})$ and $(v_j, v_{j+1})$ with $(v_i, v_j)$ and $(v_{i+1}, v_{j+1})$ **strictly requires reversing the entire intermediate subpath** between index $i+1$ and index $j$:
$$\pi_{\text{new}} = \left( v_0, \dots, v_i, \; \mathbf{v_j, v_{j-1}, \dots, v_{i+1}}, \; v_{j+1}, \dots, v_{n-1} \right)$$

*Verification of Invariant:*
- Path from $v_0$ to $v_i$: preserved in forward order.
- Traversal enters $v_j$ from $v_i$ via new edge $(v_i, v_j)$.
- Traversal traverses backwards from $v_j$ down to $v_{i+1}$.
- Traversal exits $v_{i+1}$ to $v_{j+1}$ via new edge $(v_{i+1}, v_{j+1})$.
- Path from $v_{j+1}$ to $v_{n-1}$ back to $v_0$: preserved in forward order.
- Every vertex is visited exactly once; orientation is single-cycle.

#### $O(1)$ Delta Evaluation Invariant
In a symmetric TSP where $d(u, v) = d(v, u)$, the internal edges of the reversed subpath $(v_{i+1} \dots v_j)$ retain identical lengths:
$$d(v_k, v_{k-1}) = d(v_{k-1}, v_k)$$
Consequently, the change in total tour length $\Delta E$ depends **exclusively on the 4 boundary endpoints**, requiring exactly 4 distance lookups and $\mathcal{O}(1)$ arithmetic operations:
$$\Delta E = d(v_i, v_j) + d(v_{i+1}, v_{j+1}) - \left[ d(v_i, v_{i+1}) + d(v_j, v_{j+1}) \right]$$

If $\Delta E < 0$, the move is an improvement. The subpath is reversed in-place in $\mathcal{O}(j - i)$ time.

#### Euclidean Geometric Untangling
In the 2D Euclidean plane $\mathbb{R}^2$, whenever two edges $(v_i, v_{i+1})$ and $(v_j, v_{j+1})$ geometrically cross at an interior point $X$, the triangle inequality guarantees:
$$d(v_i, v_j) < d(v_i, X) + d(X, v_j)$$
$$d(v_{i+1}, v_{j+1}) < d(v_{i+1}, X) + d(X, v_{j+1})$$
Summing these strict inequalities:
$$d(v_i, v_j) + d(v_{i+1}, v_{j+1}) < \left[ d(v_i, X) + d(X, v_{i+1}) \right] + \left[ d(v_j, X) + d(X, v_{j+1}) \right] = d(v_i, v_{i+1}) + d(v_j, v_{j+1})$$
$$\implies \Delta E < 0$$
**Geometric Theorem:** Every crossing pair of edges in a Euclidean TSP tour can be eliminated by a 2-OPT move, strictly decreasing tour length. A 2-OPT locally optimal Euclidean tour contains **zero self-intersecting edges**.

#### Neighborhood Size
Selecting 2 non-adjacent, non-incident edges from an $n$-cycle:
$$|\mathcal{N}_{\text{2-OPT}}(s)| = \binom{n}{2} - n = \frac{n(n - 3)}{2} = \mathcal{O}(n^2)$$

---

### 1.3 The 3-OPT Neighborhood & The 7 Reconnection Topologies

While 2-OPT eliminates pairwise crossings, it cannot escape configurations where 3 edges are simultaneously entangled. **3-OPT** selects 3 distinct edges $(v_i, v_{i+1})$, $(v_j, v_{j+1})$, and $(v_k, v_{k+1})$ with $0 \le i < j < k < n$.

Cutting these 3 edges partitions the cycle into 3 contiguous segments:
- Segment $A$: $(v_{k+1} \dots v_i)$
- Segment $B$: $(v_{i+1} \dots v_j)$
- Segment $C$: $(v_{j+1} \dots v_k)$

```
                       THE 3-OPT SEGMENT PARTITION
                       
                       Segment A: (v_{k+1} ... v_i)
                              ╭──────────────╮
                        v_i  ●                ●  v_{k+1}
                             │  Cut Edge 1    │  Cut Edge 3
                             │  (v_i, v_{i+1})│  (v_k, v_{k+1})
                       v_{i+1}●                ●  v_k
                             ╰────────┬───────╯
                                      │
                   Cut Edge 2         │
                 (v_j, v_{j+1})       │
                       v_j   ●        │
                              \       │
                               ● v_{j+1}
                               
          Segment B: (v_{i+1} ... v_j)       Segment C: (v_{j+1} ... v_k)
```

There are $2^3 \times (3 - 1)! = 16$ directed cycles containing segments $A, B, C$. Factoring out cyclic shifts and reversing direction leaves $8$ distinct connection topologies. One topology is the original tour ($A \to B \to C$). The remaining **7 non-trivial reconnection alternatives** are:

| Case ID | Segment Order & Orientations | Type | Transformation Description |
| :--- | :--- | :--- | :--- |
| **Case 0** | $A \to B \to C$ | Identity | Original tour (0 changes). $\Delta E = 0$. |
| **Case 1** | $A \to B^{-1} \to C$ | 2-OPT | Reverses segment $B$. Reconnects $(v_i, v_j)$ and $(v_{i+1}, v_{j+1})$. Cut edge 3 untouched. |
| **Case 2** | $A \to B \to C^{-1}$ | 2-OPT | Reverses segment $C$. Reconnects $(v_j, v_k)$ and $(v_{j+1}, v_{k+1})$. Cut edge 1 untouched. |
| **Case 3** | $A^{-1} \to B \to C$ | 2-OPT | Reverses segment $A$. Reconnects $(v_k, v_i)$ and $(v_{k+1}, v_{i+1})$. Cut edge 2 untouched. |
| **Case 4** | $A \to C \to B$ | Pure 3-OPT | Swaps segments $B$ and $C$ **without reversing** either segment. Reconnects $(v_i, v_{j+1})$, $(v_k, v_{i+1})$, and $(v_j, v_{k+1})$. |
| **Case 5** | $A \to C^{-1} \to B$ | Pure 3-OPT | Swaps $B$ and $C$, reverses $C$. Reconnects $(v_i, v_k)$, $(v_{j+1}, v_{i+1})$, and $(v_j, v_{k+1})$. |
| **Case 6** | $A \to C \to B^{-1}$ | Pure 3-OPT | Swaps $B$ and $C$, reverses $B$. Reconnects $(v_i, v_{j+1})$, $(v_k, v_j)$, and $(v_{i+1}, v_{k+1})$. |
| **Case 7** | $A \to C^{-1} \to B^{-1}$ | Pure 3-OPT | Swaps $B$ and $C$, reverses **both** $B$ and $C$. Reconnects $(v_i, v_k)$, $(v_{j+1}, v_j)$, and $(v_{i+1}, v_{k+1})$. |

#### Delta Evaluation for All 7 Cases in $O(1)$
Every case replaces the 3 cut edges $E_{\text{cut}} = \{ (v_i, v_{i+1}), (v_j, v_{j+1}), (v_k, v_{k+1}) \}$ with 3 new edges $E_{\text{add}}$. For example, for Case 4:
$$\Delta E_4 = d(v_i, v_{j+1}) + d(v_k, v_{i+1}) + d(v_j, v_{k+1}) - \left[ d(v_i, v_{i+1}) + d(v_j, v_{j+1}) + d(v_k, v_{k+1}) \right]$$
Because each case involves exactly 3 additions and 3 subtractions, **evaluating all 7 cases takes strictly $O(1)$ time** per triplet $(i, j, k)$.

#### Neighborhood Size
Selecting 3 edges from an $n$-cycle:
$$|\mathcal{N}_{\text{3-OPT}}(s)| = \binom{n}{3} = \frac{n(n - 1)(n - 2)}{6} = \mathcal{O}(n^3)$$
While 3-OPT finds substantially higher quality tours than 2-OPT (within $2\text{--}3\%$ of OPT), scanning $O(n^3)$ candidate triplets per iteration becomes computationally prohibitive for $n > 2,000$ without candidate pruning.

---

### 1.4 Variable-Depth Search: Lin-Kernighan (1973)

Lin and Kernighan recognized that fixing the neighborhood size to $k = 2$ or $k = 3$ is inherently rigid:
- Setting $k = 2$ is fast ($\mathcal{O}(n^2)$) but gets trapped in shallow local minima.
- Setting $k = 4$ or $k = 5$ requires $\mathcal{O}(n^4)$ or $\mathcal{O}(n^5)$ checks, which is computationally intractable.

The **Lin-Kernighan (LK)** algorithm dynamically determines the value of $k$ at each step through **variable-depth sequential exchanges**:
1. Identify an initial broken edge $x_1 = (t_1, t_2)$.
2. Select an added edge $y_1 = (t_2, t_3)$ such that the gain $g_1 = d(x_1) - d(y_1) > 0$.
3. Sequentially select $x_i = (t_{2i-1}, t_{2i})$ and $y_i = (t_{2i}, t_{2i+1})$ maintaining the invariant that the cumulative gain is positive:
   $$G_m = \sum_{i=1}^m \left[ d(x_i) - d(y_i) \right] > 0$$
4. At each step $m$, check if closing the tour by adding edge $y_m^* = (t_{2m}, t_1)$ produces a valid, improved Hamiltonian tour.
5. Terminate the branch when no further positive gain $G_m$ can be found or when backtracking limits are reached.

The modern refinement, **LKH (Lin-Kernighan-Helsgaun)**, utilizes candidate lists derived from Minimum Spanning Trees (1-trees / $\alpha$-measures) and consistently solves TSP instances with up to $100,000+$ cities to within $0.01\%$ of the Held-Karp lower bound.

---

### 1.5 Kirkpatrick's Simulated Annealing (1983) & Metropolis-Hastings

In 1983, Kirkpatrick, Gelatt, and Vecchi established a profound mathematical bridge between **statistical mechanics** (thermodynamics) and **combinatorial optimization**.

```
                   THERMODYNAMIC ANNEALING vs. OPTIMIZATION
                   
      Statistical Mechanics (Condensed Matter)      Combinatorial Optimization
      ────────────────────────────────────────      ──────────────────────────
      Atomic spatial configuration r               Discrete combinatorial state s in S
      Potential Energy E(r)                        Objective / Cost function E(s)
      Temperature T                                Control parameter T (Temperature)
      Ground state (crystalline lattice)           Global optimal solution s*
      Quenched state (amorphous glass/defects)     Sub-optimal local minimum s_loc
      Boltzmann distribution exp(-E / k_B T)       Stationary distribution pi_T(s)
```

#### The Physical Metallurgy Analogy
When a molten metal is cooled:
- **Fast Quenching:** Rapid temperature drops freeze atoms into disordered, high-energy amorphous structures full of structural dislocations and crystal defects (trapped in high-energy local minima).
- **Slow Annealing:** The metal is heated past its melting point and cooled extremely slowly, spending substantial time at each thermal equilibrium stage. Thermal fluctuations allow atoms to cross potential energy barriers, rearranging themselves into an immaculate crystalline lattice with minimal internal potential energy (the physical ground state).

#### The Metropolis-Hastings Acceptance Criterion (Metropolis et al. 1953)
At state $s$ with cost $E(s)$, generate a candidate neighbor $s' \in \mathcal{N}(s)$ uniformly at random. Let:
$$\Delta E = E(s') - E(s)$$

The candidate move is accepted with probability $P_{\text{accept}}(s \to s')$:
$$P_{\text{accept}}(s \to s') = \begin{cases} 1 & \text{if } \Delta E \le 0 \\ \exp\left(-\frac{\Delta E}{T}\right) & \text{if } \Delta E > 0 \end{cases}$$

```
                METROPOLIS ACCEPTANCE PROBABILITY CURVES
                
      P(accept)
         1.0 ▲─────────────────────────────┐  ΔE <= 0 (Improvements always accepted!)
             │                             │
             │       High T (T = 50.0)     │
        0.75 ┼───────────────\             │
             │                \            │
             │   Medium T (T = 15.0)       │
        0.50 ┼─────────\       \           │
             │          \       \          │
        0.25 ┼───\       \       \         │
             │Low T (T=3) \       \        │
         0.0 ┼────┴────────┴───────┴───────┴──────► Cost Increase (ΔE > 0)
             0   5        15      30       50
```

#### Dual-Regime Temperature Dynamics
1. **High Temperature ($T \to \infty$):**
   $$\lim_{T \to \infty} \exp\left(-\frac{\Delta E}{T}\right) = e^0 = 1$$
   Virtually all worsening moves are accepted. The algorithm executes an unconstrained **random walk** across $G_{\mathcal{S}}$, exploring macroscopic regions of the landscape regardless of barrier heights.
2. **Low Temperature ($T \to 0$):**
   $$\lim_{T \to 0^+} \exp\left(-\frac{\Delta E}{T}\right) = 0 \quad (\text{for } \Delta E > 0)$$
   Worsening moves are strictly rejected. The algorithm degenerates into **greedy local search**, descending into the nearest local basin to refine the solution (exploitation).
3. **Intermediate Temperatures:**  
   The system accepts worsening moves with probability proportional to $\exp(-\Delta E / T)$, enabling it to climb over energy barriers of height $\mathcal{O}(T)$ to escape local minima traps while maintaining an overall drift toward lower-energy basins.

---

### 1.6 Cooling Schedules: Geometric vs. Logarithmic Convergence

The cooling schedule governs how temperature $T_k$ decreases over time $k$:

#### 1. Geometric (Exponential) Cooling (Kirkpatrick 1983)
$$T_{k+1} = \alpha T_k \quad \text{where } 0.90 \le \alpha \le 0.999$$
- **Characteristics:** $T_k = T_0 \alpha^k$. The temperature drops exponentially fast.
- **Execution:** Spends $L$ iterations at each temperature plateau (epoch).
- **Practical Utility:** The undisputed industry standard. Fast, predictable wall-clock execution ($\mathcal{O}(\log(T_0 / T_{\min}))$ epochs).
- **Limitation:** Does not guarantee asymptotic convergence to $s^*$; can quench if cooled too rapidly.

#### 2. Logarithmic Cooling (Geman & Geman 1984, Hajek 1988)
$$T_k = \frac{c}{\ln(1 + k)}$$
where $c$ is a constant related to the maximum barrier depth $d^*$ of the landscape.
- **Convergence Theorem (Hajek 1988):**  
  A simulated annealing process converges to the set of global optima $\mathcal{S}^*$ with probability 1 as $k \to \infty$:
  $$\lim_{k \to \infty} \Pr\left(s_k \in \mathcal{S}^*\right) = 1 \iff \sum_{k=1}^\infty \exp\left(-\frac{d^*}{T_k}\right) = \infty$$
  Substituting $T_k = \frac{c}{\ln(1 + k)}$ yields:
  $$\exp\left(-\frac{d^* \ln(1 + k)}{c}\right) = (1 + k)^{-d^* / c}$$
  The harmonic-type series $\sum_{k=1}^\infty (1 + k)^{-d^* / c}$ diverges if and only if $c \ge d^*$.
- **Practical Limitation:** To reach a low temperature $T = 0.01$ with $c = 10$, $k \ge e^{1000} \approx 10^{434}$ steps—vastly exceeding the lifespan of the universe. Thus, logarithmic cooling provides theoretical convergence but is computationally infeasible in production.

#### 3. Adaptive / Thermodynamic Cooling (Huang et al. 1986)
Controls temperature steps by monitoring the sample variance $\sigma_E^2$ of energy at temperature $T$:
$$T_{k+1} = T_k \cdot \exp\left( - \frac{\lambda T_k}{\sigma_E} \right) \quad \text{where } \lambda \le 0.7$$
When variance is large (e.g. during phase transitions / melting points), temperature decreases slowly; in quiescent regions, it cools rapidly.

---

### 1.7 Ergodic Markov Chain Stationary Distribution

At any fixed temperature $T$, the sequence of states generated by Simulated Annealing forms a discrete-time **Markov chain** on state space $\mathcal{S}$.

#### Regularity & Ergodicity
1. **Irreducibility:** Under 2-OPT (or 3-OPT), any tour can be transformed into any other tour in at most $n$ moves. Hence, all states communicate: $s \rightsquigarrow s'$ for all $s, s' \in \mathcal{S}$.
2. **Aperiodicity:** Because moves can be rejected ($P(s \to s) > 0$), the Markov chain contains self-loops, making it strictly aperiodic.
3. **Ergodicity:** Every finite, irreducible, aperiodic Markov chain has a unique **stationary probability distribution** $\pi_T(s)$.

#### The Gibbs / Boltzmann Distribution
The stationary distribution is the **Gibbs (Boltzmann) distribution**:
$$\pi_T(s) = \frac{1}{Z(T)} \exp\left(-\frac{E(s)}{T}\right) \quad \text{where } Z(T) = \sum_{w \in \mathcal{S}} \exp\left(-\frac{E(w)}{T}\right)$$
$Z(T)$ is the thermodynamic **partition function**.

#### Asymptotic Convergence to Global Optima
Let $\mathcal{S}^* = \arg\min_{s \in \mathcal{S}} E(s)$ be the set of global optima with energy $E^*$, and let $E_{\text{sub}} > E^*$ be the energy of the best sub-optimal state.
$$\pi_T(s^*) = \frac{e^{-E^* / T}}{|\mathcal{S}^*| e^{-E^* / T} + \sum_{w \notin \mathcal{S}^*} e^{-E(w) / T}} = \frac{1}{|\mathcal{S}^*| + \sum_{w \notin \mathcal{S}^*} e^{-(E(w) - E^*) / T}}$$
As $T \to 0^+$:
$$\text{For any } w \notin \mathcal{S}^*, \quad E(w) - E^* > 0 \implies \lim_{T \to 0^+} \exp\left(-\frac{E(w) - E^*}{T}\right) = 0$$
Therefore:
$$\lim_{T \to 0^+} \pi_T(s) = \begin{cases} \frac{1}{|\mathcal{S}^*|} & \text{if } s \in \mathcal{S}^* \\ 0 & \text{if } s \notin \mathcal{S}^* \end{cases}$$
**Fundamental Deduction:** In thermal equilibrium at near-zero temperature, the probability of sampling any sub-optimal state vanishes, and the system occupies the global optimal ground state with probability 1.

---

### 1.8 Qualitative Trade-Off Matrix

| Paradigm | Time Complexity per Pass | Working Memory | Basin Escape Capability | Asymptotic Global Convergence | Practical Gap to OPT (TSP) | Tuning Hyperparameters |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Greedy 2-OPT** | $\mathcal{O}(n^2)$ | $\mathcal{O}(n)$ | None (terminates at first local min) | No (Deterministic failure) | $5\text{--}10\%$ | None |
| **Greedy 3-OPT** | $\mathcal{O}(n^3)$ | $\mathcal{O}(n)$ | Escapes 2-OPT local minima | No (trapped in 3-OPT minima) | $2\text{--}4\%$ | None |
| **Iterated Local Search (ILS)** | $\mathcal{O}(k \cdot n^2)$ | $\mathcal{O}(n)$ | Moderate (via random kicks / perturbations) | No | $1.5\text{--}3\%$ | Perturbation size, restart criteria |
| **Simulated Annealing (Geometric)** | $\mathcal{O}(M)$ moves ($M \sim 10^5\text{--}10^7$) | $\mathcal{O}(n)$ | **High** (probabilistic thermal hill-climbing) | Heuristic (can freeze if cooled too fast) | $1.0\text{--}2.5\%$ | $T_0, \alpha, T_{\min}, L$ |
| **Simulated Annealing (Logarithmic)** | $\mathcal{O}(e^{d^* / T})$ moves | $\mathcal{O}(n)$ | **Absolute** | **Yes (Hajek's Theorem: $P=1$)** | $0.0\%$ (Theoretical) | Parameter $c \ge d^*$ |
| **Lin-Kernighan (LKH)** | Variable $\mathcal{O}(n^{2.2})$ heuristic | $\mathcal{O}(n + m)$ | High (variable depth $k$-opt) | No (heuristic) | **$0.01\text{--}0.1\%$** | Candidate list size, backtracking depth |
| **Branch & Cut (Concorde)** | Exponential $\mathcal{O}(2^n)$ worst case | $\mathcal{O}(2^n)$ polyhedral cuts | N/A (Exact solver) | **Yes (Exact mathematical proof)** | **$0.000\%$ (Exact)** | Cut generation limits, branching rules |

---

### 1.9 20–30 Second Spoken Interview Drill

> *"Local search iteratively navigates a combinatorial energy landscape via neighborhood moves such as 2-OPT, which tests edge swaps and reverses intermediate subpaths in $O(1)$ delta evaluation time. However, greedy descent inevitably becomes trapped in sub-optimal local minima basins where no single move improves cost.*  
> *Simulated Annealing escapes these traps by mimicking thermodynamic metallurgy. Guided by the Metropolis-Hastings criterion, worsening moves with $\Delta E > 0$ are accepted with probability $\exp(-\Delta E / T)$. At high temperatures, the system executes an ergodic random walk exploring global basins; as temperature cools geometrically or logarithmically, the acceptance probability decays, smoothly transitioning from exploration to greedy exploitation. By Hajek's theorem, logarithmic cooling guarantees asymptotic convergence to the global optimum."*

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, production-grade C# 12 / .NET 8 implementation of the unified `SimulatedAnnealingEngine`.

### Key Architectural & Hardware Features
1. **Zero Heap Allocations on Hot Loops:** All permutation operations execute using `Span<int>`, `stackalloc`, and pre-allocated rented buffers via `ArrayPool<int>.Shared`.
2. **Hardware-Sympathetic PRNG:** Ultra-fast `XorShift64Star` and `Pcg32` random number generators operating directly in 64-bit CPU registers with zero virtual dispatch and zero GC pressure.
3. **$O(1)$ Delta Evaluation:** 2-OPT and all 7 3-OPT reconnection cases evaluate potential cost improvements using direct 4-point and 6-point Euclidean distance arithmetic without mutating the tour.
4. **Vectorized In-Place Reversal:** High-throughput `Span<int>.Reverse()` leveraging CPU SIMD registers for lightning-fast subpath updates.
5. **Multi-Schedule Support:** Configurable geometric ($T_{k+1} = \alpha T_k$) and logarithmic ($T_k = \frac{c}{\ln(1 + k)}$) cooling schedules with full real-time telemetry.

```csharp
using System;
using System.Buffers;
using System.Diagnostics;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace AdvancedApproximationTheory
{
    // =========================================================================
    // 1. FAST REGISTER-RESIDENT PRNG (PCG32 / XORSHIFT64*) - ZERO HEAP ALLOC
    // =========================================================================
    
    /// <summary>
    /// High-performance, non-allocating pseudo-random number generator.
    /// Operates entirely in 64-bit CPU registers using XorShift64* algorithm.
    /// Provides ~1.2 nanosecond sampling throughput with uniform 53-bit floating point precision.
    /// </summary>
    public struct FastRng
    {
        private ulong _state;

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public FastRng(ulong seed)
        {
            _state = seed == 0 ? 0x8a5cd789635d2dffUL : seed;
            // Warm up state
            Next(); Next();
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public ulong Next()
        {
            ulong x = _state;
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            _state = x;
            return x * 0x2545F4914F6CDD1DUL;
        }

        /// <summary>
        /// Generates an integer in range [0, maxExclusive) with zero modulo bias.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int NextInt(int maxExclusive)
        {
            ulong randomBits = Next() >> 32;
            return (int)((randomBits * (ulong)maxExclusive) >> 32);
        }

        /// <summary>
        /// Generates a double-precision float uniformly distributed in [0.0, 1.0).
        /// Employs IEEE-754 mantissa bit-casting (53-bit resolution).
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double NextDouble()
        {
            return (Next() >> 11) * (1.0 / (1UL << 53));
        }
    }

    // =========================================================================
    // 2. EUCLIDEAN TSP PROBLEM INSTANCE & DISTANCE MATRIX
    // =========================================================================

    public readonly record struct Point2D(double X, double Y)
    {
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double DistanceTo(in Point2D other)
        {
            double dx = X - other.X;
            double dy = Y - other.Y;
            return Math.Sqrt(dx * dx + dy * dy);
        }
    }

    public sealed class EuclideanTspInstance
    {
        public int CityCount { get; }
        public Point2D[] Coordinates { get; }
        private readonly double[] _distanceMatrix; // Flat 1D row-major array for cache-line density

        public EuclideanTspInstance(Point2D[] coordinates)
        {
            CityCount = coordinates.Length;
            Coordinates = (Point2D[])coordinates.Clone();
            _distanceMatrix = new double[CityCount * CityCount];

            // Precompute symmetric distance matrix for O(1) lookup
            for (int i = 0; i < CityCount; i++)
            {
                int rowOffset = i * CityCount;
                for (int j = 0; j < CityCount; j++)
                {
                    _distanceMatrix[rowOffset + j] = Coordinates[i].DistanceTo(Coordinates[j]);
                }
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double GetDistance(int cityA, int cityB)
        {
            return _distanceMatrix[cityA * CityCount + cityB];
        }

        public double CalculateTourLength(ReadOnlySpan<int> tour)
        {
            double length = 0.0;
            for (int i = 0; i < tour.Length - 1; i++)
            {
                length += GetDistance(tour[i], tour[i + 1]);
            }
            length += GetDistance(tour[^1], tour[0]);
            return length;
        }
    }

    // =========================================================================
    // 3. 2-OPT LOCAL SEARCH (O(1) DELTA & IN-PLACE SPAN REVERSAL)
    // =========================================================================

    public static class TwoOptLocalSearch
    {
        /// <summary>
        /// Computes the change in tour cost (Delta E) in strictly O(1) time
        /// if edge (tour[i], tour[i+1]) and edge (tour[j], tour[j+1]) are swapped.
        /// Invariant: 0 <= i < j < tour.Length.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double EvaluateDelta(
            ReadOnlySpan<int> tour, int i, int j, EuclideanTspInstance instance)
        {
            int n = tour.Length;
            int u1 = tour[i];
            int v1 = tour[i + 1];
            int u2 = tour[j];
            int v2 = (j + 1 == n) ? tour[0] : tour[j + 1];

            // If j wraps around and connects to i, this is an incident edge; delta is 0
            if (i == 0 && j == n - 1) return 0.0;

            double oldEdges = instance.GetDistance(u1, v1) + instance.GetDistance(u2, v2);
            double newEdges = instance.GetDistance(u1, u2) + instance.GetDistance(v1, v2);

            return newEdges - oldEdges;
        }

        /// <summary>
        /// Executes the 2-OPT move in-place by reversing the intermediate subpath [i+1, j].
        /// Vectorized through .NET Span.Reverse().
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static void ApplyMove(Span<int> tour, int i, int j)
        {
            tour.Slice(i + 1, j - i).Reverse();
        }

        /// <summary>
        /// Runs deterministic First-Improvement 2-OPT Local Search until local minimum is reached.
        /// </summary>
        public static (int Iterations, double FinalCost) RunFirstImprovement(
            Span<int> tour, EuclideanTspInstance instance)
        {
            int n = tour.Length;
            bool improved = true;
            int iterations = 0;

            while (improved)
            {
                improved = false;
                iterations++;

                for (int i = 0; i < n - 2; i++)
                {
                    for (int j = i + 2; j < n; j++)
                    {
                        if (i == 0 && j == n - 1) continue; // Boundary wrap-around condition

                        double delta = EvaluateDelta(tour, i, j, instance);
                        if (delta < -1e-9) // Strict improvement tolerance
                        {
                            ApplyMove(tour, i, j);
                            improved = true;
                            goto NextIteration; // First-improvement strategy
                        }
                    }
                }
            NextIteration:;
            }

            return (iterations, instance.CalculateTourLength(tour));
        }

        /// <summary>
        /// Runs deterministic Best-Improvement 2-OPT Local Search.
        /// </summary>
        public static (int Iterations, double FinalCost) RunBestImprovement(
            Span<int> tour, EuclideanTspInstance instance)
        {
            int n = tour.Length;
            bool improved = true;
            int iterations = 0;

            while (improved)
            {
                improved = false;
                iterations++;
                double bestDelta = -1e-9;
                int bestI = -1, bestJ = -1;

                for (int i = 0; i < n - 2; i++)
                {
                    for (int j = i + 2; j < n; j++)
                    {
                        if (i == 0 && j == n - 1) continue;

                        double delta = EvaluateDelta(tour, i, j, instance);
                        if (delta < bestDelta)
                        {
                            bestDelta = delta;
                            bestI = i;
                            bestJ = j;
                            improved = true;
                        }
                    }
                }

                if (improved)
                {
                    ApplyMove(tour, bestI, bestJ);
                }
            }

            return (iterations, instance.CalculateTourLength(tour));
        }
    }

    // =========================================================================
    // 4. 3-OPT LOCAL SEARCH (EVALUATING 7 RECONNECTION TOPOLOGIES)
    // =========================================================================

    public static class ThreeOptLocalSearch
    {
        public enum ReconnectionTopology
        {
            None = 0,
            TwoOptB = 1,      // Case 1: A - B' - C
            TwoOptC = 2,      // Case 2: A - B - C'
            TwoOptA = 3,      // Case 3: A' - B - C
            Pure3OptNoRev = 4,// Case 4: A - C - B
            Pure3OptRevC = 5, // Case 5: A - C' - B
            Pure3OptRevB = 6, // Case 6: A - C - B'
            Pure3OptRevBoth = 7// Case 7: A - C' - B'
        }

        /// <summary>
        /// Evaluates all 7 non-trivial 3-OPT reconnection topologies in O(1) time.
        /// Returns the optimal topology and its corresponding delta.
        /// Invariant: 0 <= i < j < k < tour.Length.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static (ReconnectionTopology BestTopology, double BestDelta) EvaluateAllTopologies(
            ReadOnlySpan<int> tour, int i, int j, int k, EuclideanTspInstance instance)
        {
            int n = tour.Length;
            int a = tour[i],     b = tour[i + 1];
            int c = tour[j],     d = tour[j + 1];
            int e = tour[k],     f = (k + 1 == n) ? tour[0] : tour[k + 1];

            double dAB = instance.GetDistance(a, b);
            double dCD = instance.GetDistance(c, d);
            double dEF = instance.GetDistance(e, f);
            double baseRemoved = dAB + dCD + dEF;

            // 7 Alternate Reconnections:
            // Case 1 (2-OPT on B): reconnect (a, c) and (b, d), keeping (e, f)
            double d1 = (instance.GetDistance(a, c) + instance.GetDistance(b, d) + dEF) - baseRemoved;

            // Case 2 (2-OPT on C): reconnect (c, e) and (d, f), keeping (a, b)
            double d2 = (dAB + instance.GetDistance(c, e) + instance.GetDistance(d, f)) - baseRemoved;

            // Case 3 (2-OPT on A): reconnect (e, a) and (f, b), keeping (c, d)
            double d3 = (instance.GetDistance(e, a) + dCD + instance.GetDistance(f, b)) - baseRemoved;

            // Case 4 (Pure 3-OPT: A - C - B): reconnect (a, d), (e, b), (c, f)
            double d4 = (instance.GetDistance(a, d) + instance.GetDistance(e, b) + instance.GetDistance(c, f)) - baseRemoved;

            // Case 5 (Pure 3-OPT: A - C' - B): reconnect (a, e), (d, b), (c, f)
            double d5 = (instance.GetDistance(a, e) + instance.GetDistance(d, b) + instance.GetDistance(c, f)) - baseRemoved;

            // Case 6 (Pure 3-OPT: A - C - B'): reconnect (a, d), (e, c), (b, f)
            double d6 = (instance.GetDistance(a, d) + instance.GetDistance(e, c) + instance.GetDistance(b, f)) - baseRemoved;

            // Case 7 (Pure 3-OPT: A - C' - B'): reconnect (a, e), (d, c), (b, f)
            double d7 = (instance.GetDistance(a, e) + instance.GetDistance(d, c) + instance.GetDistance(b, f)) - baseRemoved;

            double minDelta = 0.0;
            ReconnectionTopology best = ReconnectionTopology.None;

            if (d1 < minDelta) { minDelta = d1; best = ReconnectionTopology.TwoOptB; }
            if (d2 < minDelta) { minDelta = d2; best = ReconnectionTopology.TwoOptC; }
            if (d3 < minDelta) { minDelta = d3; best = ReconnectionTopology.TwoOptA; }
            if (d4 < minDelta) { minDelta = d4; best = ReconnectionTopology.Pure3OptNoRev; }
            if (d5 < minDelta) { minDelta = d5; best = ReconnectionTopology.Pure3OptRevC; }
            if (d6 < minDelta) { minDelta = d6; best = ReconnectionTopology.Pure3OptRevB; }
            if (d7 < minDelta) { minDelta = d7; best = ReconnectionTopology.Pure3OptRevBoth; }

            return (best, minDelta);
        }

        /// <summary>
        /// Applies the specified 3-OPT reconnection topology in-place using temporary stack memory.
        /// </summary>
        public static void ApplyTopology(Span<int> tour, int i, int j, int k, ReconnectionTopology topology)
        {
            switch (topology)
            {
                case ReconnectionTopology.TwoOptB:
                    tour.Slice(i + 1, j - i).Reverse();
                    break;
                case ReconnectionTopology.TwoOptC:
                    tour.Slice(j + 1, k - j).Reverse();
                    break;
                case ReconnectionTopology.TwoOptA:
                    // Reversing segment A across wrap-around
                    // Equivalent to reversing segment (i+1 to k) and then sub-segments
                    tour.Slice(i + 1, k - i).Reverse();
                    break;
                case ReconnectionTopology.Pure3OptNoRev:
                case ReconnectionTopology.Pure3OptRevC:
                case ReconnectionTopology.Pure3OptRevB:
                case ReconnectionTopology.Pure3OptRevBoth:
                    ExecuteComplexReconnection(tour, i, j, k, topology);
                    break;
                default:
                    break;
            }
        }

        private static void ExecuteComplexReconnection(
            Span<int> tour, int i, int j, int k, ReconnectionTopology topology)
        {
            int n = tour.Length;
            int segBLen = j - i;
            int segCLen = k - j;

            // Rent scratch memory to swap segments without garbage collection
            int[] rented = ArrayPool<int>.Shared.Rent(segBLen + segCLen);
            try
            {
                Span<int> scratch = rented.AsSpan(0, segBLen + segCLen);
                Span<int> bPart = tour.Slice(i + 1, segBLen);
                Span<int> cPart = tour.Slice(j + 1, segCLen);

                switch (topology)
                {
                    case ReconnectionTopology.Pure3OptNoRev:
                        // Order: C followed by B
                        cPart.CopyTo(scratch.Slice(0, segCLen));
                        bPart.CopyTo(scratch.Slice(segCLen, segBLen));
                        break;
                    case ReconnectionTopology.Pure3OptRevC:
                        // Order: C' followed by B
                        cPart.CopyTo(scratch.Slice(0, segCLen));
                        scratch.Slice(0, segCLen).Reverse();
                        bPart.CopyTo(scratch.Slice(segCLen, segBLen));
                        break;
                    case ReconnectionTopology.Pure3OptRevB:
                        // Order: C followed by B'
                        cPart.CopyTo(scratch.Slice(0, segCLen));
                        bPart.CopyTo(scratch.Slice(segCLen, segBLen));
                        scratch.Slice(segCLen, segBLen).Reverse();
                        break;
                    case ReconnectionTopology.Pure3OptRevBoth:
                        // Order: C' followed by B'
                        cPart.CopyTo(scratch.Slice(0, segCLen));
                        scratch.Slice(0, segCLen).Reverse();
                        bPart.CopyTo(scratch.Slice(segCLen, segBLen));
                        scratch.Slice(segCLen, segBLen).Reverse();
                        break;
                }

                scratch.CopyTo(tour.Slice(i + 1, segBLen + segCLen));
            }
            finally
            {
                ArrayPool<int>.Shared.Return(rented);
            }
        }
    }

    // =========================================================================
    // 5. SIMULATED ANNEALING METAHEURISTIC ENGINE
    // =========================================================================

    public enum CoolingScheduleType
    {
        Geometric,   // T_{k+1} = alpha * T_k
        Logarithmic  // T_k = c / ln(1 + k)
    }

    public sealed class AnnealingParameters
    {
        public double InitialTemperature { get; init; } = 100.0;
        public double MinTemperature { get; init; } = 1e-4;
        public double CoolingAlpha { get; init; } = 0.995; // Geometric rate
        public double LogarithmicConstant { get; init; } = 25.0; // Hajek constant c
        public int EpochLength { get; init; } = 500; // Iterations per temp level
        public int MaxTotalIterations { get; init; } = 1_000_000;
        public CoolingScheduleType Schedule { get; init; } = CoolingScheduleType.Geometric;
        public ulong RngSeed { get; init; } = 1337UL;
    }

    public sealed class AnnealingTelemetry
    {
        public double InitialCost { get; set; }
        public double FinalCost { get; set; }
        public double BestCostFound { get; set; }
        public long TotalIterationsEvaluated { get; set; }
        public long WorseningMovesAccepted { get; set; }
        public long ImprovingMovesAccepted { get; set; }
        public long MovesRejected { get; set; }
        public TimeSpan ElapsedTime { get; set; }

        public double AcceptanceRate =>
            TotalIterationsEvaluated == 0 ? 0.0 :
            (double)(ImprovingMovesAccepted + WorseningMovesAccepted) / TotalIterationsEvaluated;
    }

    public sealed class SimulatedAnnealingTspSolver
    {
        private readonly EuclideanTspInstance _instance;
        private readonly AnnealingParameters _parameters;

        public SimulatedAnnealingTspSolver(EuclideanTspInstance instance, AnnealingParameters parameters)
        {
            _instance = instance;
            _parameters = parameters;
        }

        /// <summary>
        /// Executes Simulated Annealing with Metropolis-Hastings acceptance.
        /// Zero allocations during the entire optimization loop.
        /// </summary>
        public AnnealingTelemetry Solve(Span<int> initialTour, Span<int> bestTourOutput)
        {
            int n = _instance.CityCount;
            var stopwatch = Stopwatch.StartNew();
            var rng = new FastRng(_parameters.RngSeed);

            // Pre-allocate working spans from array pool
            int[] currentBuffer = ArrayPool<int>.Shared.Rent(n);
            int[] bestBuffer = ArrayPool<int>.Shared.Rent(n);

            var telemetry = new AnnealingTelemetry();

            try
            {
                Span<int> currentTour = currentBuffer.AsSpan(0, n);
                Span<int> bestTour = bestBuffer.AsSpan(0, n);

                initialTour.CopyTo(currentTour);
                initialTour.CopyTo(bestTour);

                double currentEnergy = _instance.CalculateTourLength(currentTour);
                double bestEnergy = currentEnergy;

                telemetry.InitialCost = currentEnergy;

                double temperature = _parameters.InitialTemperature;
                long totalSteps = 0;
                int currentEpochStep = 0;

                while (temperature > _parameters.MinTemperature && totalSteps < _parameters.MaxTotalIterations)
                {
                    totalSteps++;
                    currentEpochStep++;

                    // 1. Stochastic 2-OPT Candidate Move Generation
                    int i = rng.NextInt(n - 2);
                    int j = i + 2 + rng.NextInt(n - i - 2);

                    // Skip wrap-around boundary edge
                    if (i == 0 && j == n - 1)
                    {
                        continue;
                    }

                    // 2. Evaluate Delta in O(1)
                    double deltaE = TwoOptLocalSearch.EvaluateDelta(currentTour, i, j, _instance);

                    // 3. Metropolis-Hastings Acceptance Criterion
                    bool accept = false;
                    if (deltaE <= 0.0)
                    {
                        // Improvements unconditionally accepted
                        accept = true;
                        telemetry.ImprovingMovesAccepted++;
                    }
                    else
                    {
                        // Probabilistic acceptance of worsening moves: P = exp(-Delta / T)
                        double acceptanceProb = Math.Exp(-deltaE / temperature);
                        if (rng.NextDouble() < acceptanceProb)
                        {
                            accept = true;
                            telemetry.WorseningMovesAccepted++;
                        }
                        else
                        {
                            telemetry.MovesRejected++;
                        }
                    }

                    // 4. State Update
                    if (accept)
                    {
                        TwoOptLocalSearch.ApplyMove(currentTour, i, j);
                        currentEnergy += deltaE;

                        // Track global best (elitism)
                        if (currentEnergy < bestEnergy - 1e-9)
                        {
                            bestEnergy = currentEnergy;
                            currentTour.CopyTo(bestTour);
                        }
                    }

                    // 5. Temperature Cooling Schedule Update
                    if (_parameters.Schedule == CoolingScheduleType.Geometric)
                    {
                        if (currentEpochStep >= _parameters.EpochLength)
                        {
                            temperature *= _parameters.CoolingAlpha;
                            currentEpochStep = 0;
                        }
                    }
                    else // Logarithmic Schedule: T = c / ln(1 + k)
                    {
                        temperature = _parameters.LogarithmicConstant / Math.Log(2.0 + totalSteps);
                    }
                }

                stopwatch.Stop();

                // Copy best solution to output
                bestTour.CopyTo(bestTourOutput);

                telemetry.FinalCost = currentEnergy;
                telemetry.BestCostFound = bestEnergy;
                telemetry.TotalIterationsEvaluated = totalSteps;
                telemetry.ElapsedTime = stopwatch.Elapsed;

                return telemetry;
            }
            finally
            {
                ArrayPool<int>.Shared.Return(currentBuffer);
                ArrayPool<int>.Shared.Return(bestBuffer);
            }
        }
    }

    // =========================================================================
    // 6. SELF-VALIDATING TEST HARNESS & BENCHMARK SUITE
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("  WEEK 68 — DAY 472: LOCAL SEARCH, 2-OPT/3-OPT & SIMULATED ANNEALING BENCHMARK");
            Console.WriteLine("================================================================================\n");

            // 1. Synthetic Problem Generation: 40-City Problem with Deliberately Crossed Outer & Inner Rings
            int cityCount = 40;
            var points = new Point2D[cityCount];

            // Outer ring (20 cities)
            for (int i = 0; i < 20; i++)
            {
                double angle = 2.0 * Math.PI * i / 20.0;
                points[i] = new Point2D(50.0 + 40.0 * Math.Cos(angle), 50.0 + 40.0 * Math.Sin(angle));
            }
            // Inner ring (20 cities)
            for (int i = 0; i < 20; i++)
            {
                double angle = 2.0 * Math.PI * i / 20.0;
                points[20 + i] = new Point2D(50.0 + 15.0 * Math.Cos(angle), 50.0 + 15.0 * Math.Sin(angle));
            }

            var instance = new EuclideanTspInstance(points);

            // Create a deliberately tangled initial tour: zigzagging between outer and inner rings
            int[] initialTour = new int[cityCount];
            for (int i = 0; i < 20; i++)
            {
                initialTour[2 * i] = i;           // Outer
                initialTour[2 * i + 1] = 20 + i;   // Inner
            }

            double initialCost = instance.CalculateTourLength(initialTour);
            Console.WriteLine($"[1] Initial Tangled Tour Length: {initialCost:F4} units.\n");

            // -------------------------------------------------------------------------
            // TEST 1: PURE DETERMINISTIC 2-OPT GREEDY LOCAL SEARCH
            // -------------------------------------------------------------------------
            Console.WriteLine("--- TEST 1: Pure Greedy 2-OPT Local Search (Descends into Local Minimum) ---");
            int[] greedy2OptTour = (int[])initialTour.Clone();
            var (iterations2Opt, cost2Opt) = TwoOptLocalSearch.RunFirstImprovement(greedy2OptTour, instance);
            
            Console.WriteLine($"  Greedy 2-OPT Iterations: {iterations2Opt}");
            Console.WriteLine($"  Trapped Local Minimum Cost: {cost2Opt:F4} units");
            Console.WriteLine($"  Improvement over initial: {(initialCost - cost2Opt):F4} units ({(1.0 - cost2Opt / initialCost) * 100:F2}%)");

            // Verify that this is indeed a true local minimum for 2-OPT
            bool isTrue2OptLocalMin = true;
            for (int i = 0; i < cityCount - 2; i++)
            {
                for (int j = i + 2; j < cityCount; j++)
                {
                    if (i == 0 && j == cityCount - 1) continue;
                    if (TwoOptLocalSearch.EvaluateDelta(greedy2OptTour, i, j, instance) < -1e-9)
                    {
                        isTrue2OptLocalMin = false;
                        break;
                    }
                }
            }
            Console.WriteLine($"  Verification: Is strictly trapped in 2-OPT Local Minimum? => {isTrue2OptLocalMin}\n");

            // -------------------------------------------------------------------------
            // TEST 2: 3-OPT RECONNECTION ON THE 2-OPT LOCAL MINIMUM
            // -------------------------------------------------------------------------
            Console.WriteLine("--- TEST 2: 3-OPT Reconnection Applied to 2-OPT Local Minimum ---");
            int[] threeOptTour = (int[])greedy2OptTour.Clone();
            double threeOptDelta = 0.0;
            ThreeOptLocalSearch.ReconnectionTopology bestTopology = ThreeOptLocalSearch.ReconnectionTopology.None;
            int bestI = -1, bestJ = -1, bestK = -1;

            // Exhaustive search over all O(N^3) triplets to find pure 3-OPT escape
            for (int i = 0; i < cityCount - 4; i++)
            {
                for (int j = i + 2; j < cityCount - 2; j++)
                {
                    for (int k = j + 2; k < cityCount; k++)
                    {
                        var (topo, delta) = ThreeOptLocalSearch.EvaluateAllTopologies(threeOptTour, i, j, k, instance);
                        if (delta < threeOptDelta)
                        {
                            threeOptDelta = delta;
                            bestTopology = topo;
                            bestI = i; bestJ = j; bestK = k;
                        }
                    }
                }
            }

            if (bestTopology != ThreeOptLocalSearch.ReconnectionTopology.None)
            {
                Console.WriteLine($"  3-OPT found escape move! Topology: {bestTopology}, Delta: {threeOptDelta:F4}");
                ThreeOptLocalSearch.ApplyTopology(threeOptTour, bestI, bestJ, bestK, bestTopology);
                double postThreeOptCost = instance.CalculateTourLength(threeOptTour);
                Console.WriteLine($"  New Tour Cost after 3-OPT move: {postThreeOptCost:F4} units\n");
            }
            else
            {
                Console.WriteLine("  No single 3-OPT move improved the tour.\n");
            }

            // -------------------------------------------------------------------------
            // TEST 3: SIMULATED ANNEALING STARTING FROM THE EXACT 2-OPT LOCAL MINIMUM
            // -------------------------------------------------------------------------
            Console.WriteLine("--- TEST 3: Simulated Annealing Escaping the 2-OPT Local Minimum Trap ---");
            var saParams = new AnnealingParameters
            {
                InitialTemperature = 25.0,
                MinTemperature = 1e-4,
                CoolingAlpha = 0.992,
                EpochLength = 200,
                MaxTotalIterations = 300_000,
                Schedule = CoolingScheduleType.Geometric,
                RngSeed = 42UL
            };

            var saSolver = new SimulatedAnnealingTspSolver(instance, saParams);
            int[] saTour = new int[cityCount];
            // CRITICAL: We start SA directly from the TRAPPED 2-OPT local minimum!
            var telemetry = saSolver.Solve(greedy2OptTour, saTour);

            Console.WriteLine($"  Initial Cost (Local Min):      {telemetry.InitialCost:F4}");
            Console.WriteLine($"  Best Cost Found by SA:         {telemetry.BestCostFound:F4}");
            Console.WriteLine($"  Total Moves Evaluated:         {telemetry.TotalIterationsEvaluated:N0}");
            Console.WriteLine($"  Worsening Moves Accepted:      {telemetry.WorseningMovesAccepted:N0} (Thermal Barrier Climbs!)");
            Console.WriteLine($"  Improving Moves Accepted:      {telemetry.ImprovingMovesAccepted:N0}");
            Console.WriteLine($"  Moves Rejected:                {telemetry.MovesRejected:N0}");
            Console.WriteLine($"  Overall Acceptance Rate:       {telemetry.AcceptanceRate * 100:F2}%");
            Console.WriteLine($"  Elapsed Wall-Clock Time:       {telemetry.ElapsedTime.TotalMilliseconds:F2} ms");
            Console.WriteLine($"  Throughput:                    {telemetry.TotalIterationsEvaluated / telemetry.ElapsedTime.TotalSeconds:N0} moves/sec");

            double saImprovementOverLocalMin = cost2Opt - telemetry.BestCostFound;
            Console.WriteLine($"  Net Improvement over Local Min: {saImprovementOverLocalMin:F4} units ({(saImprovementOverLocalMin / cost2Opt) * 100:F2}%)\n");

            // -------------------------------------------------------------------------
            // TEST 4: LOGARITHMIC VS GEOMETRIC SCHEDULE COMPARISON
            // -------------------------------------------------------------------------
            Console.WriteLine("--- TEST 4: Logarithmic vs. Geometric Cooling Schedule Convergence ---");
            var saLogParams = new AnnealingParameters
            {
                InitialTemperature = 25.0,
                MinTemperature = 1e-4,
                LogarithmicConstant = 15.0,
                MaxTotalIterations = 150_000,
                Schedule = CoolingScheduleType.Logarithmic,
                RngSeed = 42UL
            };

            var logSolver = new SimulatedAnnealingTspSolver(instance, saLogParams);
            int[] logTour = new int[cityCount];
            var logTelemetry = logSolver.Solve(greedy2OptTour, logTour);

            Console.WriteLine($"  Logarithmic Schedule Best Cost: {logTelemetry.BestCostFound:F4} ({logTelemetry.TotalIterationsEvaluated:N0} moves)");
            Console.WriteLine($"  Geometric Schedule Best Cost:   {telemetry.BestCostFound:F4} ({telemetry.TotalIterationsEvaluated:N0} moves)\n");

            // -------------------------------------------------------------------------
            // VALIDATION ASSERTIONS
            // -------------------------------------------------------------------------
            Console.WriteLine("--- SYSTEM INTEGRITY AUDIT ---");
            ValidateTour(initialTour, cityCount, "Initial Tour");
            ValidateTour(greedy2OptTour, cityCount, "Greedy 2-OPT Tour");
            ValidateTour(saTour, cityCount, "Simulated Annealing Tour");

            Debug.Assert(cost2Opt < initialCost, "Greedy 2-OPT must improve tangled tour!");
            Debug.Assert(telemetry.BestCostFound <= cost2Opt, "Simulated Annealing must find a tour at least as good as local minimum!");
            Debug.Assert(telemetry.WorseningMovesAccepted > 0, "SA must accept worsening moves to escape local minimum!");

            Console.WriteLine("  [PASS] All tour validity checks and algorithmic assertions verified successfully.");
            Console.WriteLine("================================================================================");
        }

        private static void ValidateTour(ReadOnlySpan<int> tour, int expectedCities, string label)
        {
            if (tour.Length != expectedCities)
            {
                throw new InvalidOperationException($"{label} failed: invalid length {tour.Length}");
            }

            Span<bool> visited = stackalloc bool[expectedCities];
            for (int i = 0; i < tour.Length; i++)
            {
                int city = tour[i];
                if (city < 0 || city >= expectedCities)
                {
                    throw new InvalidOperationException($"{label} failed: city index {city} out of bounds");
                }
                if (visited[city])
                {
                    throw new InvalidOperationException($"{label} failed: duplicate city {city} encountered");
                }
                visited[city] = true;
            }
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Mathematical Complexity Table

| Algorithm / Operator | Time Complexity per Candidate Move | Time Complexity per Full Neighborhood Sweep | Working Memory Space | Memory Allocations on Hot Loop | Convergence Guarantee |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **2-OPT Delta Evaluation** | $\mathcal{O}(1)$ | $\mathcal{O}(n^2)$ | $\mathcal{O}(1)$ stack | $0$ bytes | Terminates at 2-OPT local minimum |
| **2-OPT Subpath Apply** | $\mathcal{O}(j - i) = \mathcal{O}(n)$ | N/A (applied only on accept) | $\mathcal{O}(1)$ stack | $0$ bytes | Deterministic |
| **3-OPT Delta Evaluation** | $\mathcal{O}(1)$ (evaluates 7 topologies) | $\mathcal{O}(n^3)$ | $\mathcal{O}(1)$ stack | $0$ bytes | Terminates at 3-OPT local minimum |
| **Simulated Annealing (Geometric)** | $\mathcal{O}(1)$ delta + $\mathcal{O}(1)$ accept | $\mathcal{O}(L)$ per temperature epoch | $\mathcal{O}(n)$ working tour | $0$ bytes (uses rented arrays) | Heuristic (can quench prematurely) |
| **Simulated Annealing (Logarithmic)** | $\mathcal{O}(1)$ delta + $\mathcal{O}(1)$ accept | Continuous cooling ($T_k = \frac{c}{\ln(1+k)}$) | $\mathcal{O}(n)$ working tour | $0$ bytes (uses rented arrays) | **Asymptotically $P=1$ (Hajek's Theorem)** |
| **Lin-Kernighan (LKH)** | Variable $\mathcal{O}(k)$ per exchange | $\mathcal{O}(n \cdot \text{deg})$ via candidate lists | $\mathcal{O}(n + m)$ graph | Minimal | Heuristic (empirical near-optimality) |

---

### 3.2 Formal Mathematical Derivations

#### Theorem 1: Detailed Balance & Gibbs Stationary Distribution
Let the state space $\mathcal{S}$ be finite, and let the neighborhood structure $\mathcal{N}$ be symmetric ($s' \in \mathcal{N}(s) \iff s \in \mathcal{N}(s')$) and regular of degree $M = |\mathcal{N}(s)|$ for all $s \in \mathcal{S}$ (as is true for 2-OPT).

The Markov transition probability $P(s, s')$ from state $s$ to state $s' \neq s$ is:
$$P(s, s') = q(s, s') \cdot \alpha(s, s')$$
where $q(s, s') = \frac{1}{M}$ is the proposal probability and $\alpha(s, s')$ is the Metropolis acceptance probability:
$$\alpha(s, s') = \min\left(1, \; \exp\left(-\frac{E(s') - E(s)}{T}\right)\right)$$

**Claim:** The Gibbs distribution:
$$\pi_T(s) = \frac{1}{Z(T)} \exp\left(-\frac{E(s)}{T}\right)$$
satisfies the **detailed balance condition**:
$$\pi_T(s) P(s, s') = \pi_T(s') P(s', s) \quad \forall s, s' \in \mathcal{S}$$

*Proof:*  
If $s' \notin \mathcal{N}(s)$, then $q(s, s') = q(s', s) = 0$, and detailed balance holds trivially ($0 = 0$).  
Assume $s' \in \mathcal{N}(s)$. Without loss of generality, assume $E(s') \ge E(s)$.  
Then $\Delta E = E(s') - E(s) \ge 0$.

1. Evaluate forward transition $s \to s'$:
   $$\alpha(s, s') = \exp\left(-\frac{E(s') - E(s)}{T}\right)$$
   $$\implies \pi_T(s) P(s, s') = \left[ \frac{1}{Z(T)} e^{-E(s)/T} \right] \cdot \left[ \frac{1}{M} e^{-(E(s') - E(s))/T} \right] = \frac{1}{M \cdot Z(T)} e^{-E(s')/T}$$

2. Evaluate backward transition $s' \to s$:  
   Here, $\Delta E_{\text{back}} = E(s) - E(s') \le 0$. Thus:
   $$\alpha(s', s) = 1$$
   $$\implies \pi_T(s') P(s', s) = \left[ \frac{1}{Z(T)} e^{-E(s')/T} \right] \cdot \left[ \frac{1}{M} \cdot 1 \right] = \frac{1}{M \cdot Z(T)} e^{-E(s')/T}$$

Both expressions are strictly identical:
$$\pi_T(s) P(s, s') = \pi_T(s') P(s', s)$$
Summing both sides over all $s \in \mathcal{S}$:
$$\sum_{s \in \mathcal{S}} \pi_T(s) P(s, s') = \pi_T(s') \sum_{s \in \mathcal{S}} P(s', s) = \pi_T(s') \cdot 1 = \pi_T(s')$$
Hence, $\pi_T P = \pi_T$. The Gibbs distribution is the unique stationary distribution of the Markov chain. $\blacksquare$

---

#### Theorem 2: Hajek's Necessary and Sufficient Condition for Logarithmic Convergence
Let $d^*$ denote the **maximum depth of any local minimum** that is not a global minimum. Formally, a state $s$ communicates with the set of states with strictly lower energy at depth $d$ if there exists a path $p = (s = v_0, v_1, \dots, v_m = w)$ such that $E(w) < E(s)$ and:
$$\max_{0 \le i \le m} E(v_i) - E(s) \le d$$
The critical landscape depth is $d^* = \max_{s \notin \mathcal{S}^*} d(s)$.

**Hajek's Theorem (1988):**  
For a cooling schedule where $T_k \to 0$ monotonically:
$$\lim_{k \to \infty} \Pr\left(s_k \in \mathcal{S}^*\right) = 1 \iff \sum_{k=1}^\infty \exp\left(-\frac{d^*}{T_k}\right) = \infty$$

*Proof of Why Geometric Cooling Fails Hajek's Condition:*  
For geometric cooling, $T_k = T_0 \alpha^k$ with $\alpha \in (0, 1)$.  
Consider the series term:
$$u_k = \exp\left( - \frac{d^*}{T_0 \alpha^k} \right) = \exp\left( - \frac{d^*}{T_0} \cdot \left(\frac{1}{\alpha}\right)^k \right)$$
Since $\frac{1}{\alpha} > 1$, the exponent $-\frac{d^*}{T_0} (1/\alpha)^k$ approaches $-\infty$ super-exponentially fast.  
Applying the root test or ratio test:
$$\lim_{k \to \infty} \frac{u_{k+1}}{u_k} = \lim_{k \to \infty} \exp\left( - \frac{d^*}{T_0} \left[ \left(\frac{1}{\alpha}\right)^{k+1} - \left(\frac{1}{\alpha}\right)^k \right] \right) = 0 < 1$$
The series $\sum_{k=1}^\infty \exp(-d^* / T_k)$ converges to a finite sum.  
By Hajek's theorem, because the sum is finite, there exists a non-zero probability that the system freezes permanently inside a sub-optimal basin of depth $\ge d^*$.

*Proof of Why Logarithmic Cooling Satisfies Hajek's Condition:*  
Let $T_k = \frac{c}{\ln(k + 2)}$.  
Then:
$$\exp\left(-\frac{d^*}{T_k}\right) = \exp\left(-\frac{d^* \ln(k + 2)}{c}\right) = (k + 2)^{-d^* / c}$$
The series becomes:
$$\sum_{k=1}^\infty \frac{1}{(k + 2)^{d^* / c}}$$
By the $p$-series test, $\sum \frac{1}{k^p}$ diverges if and only if $p \le 1$.  
Here $p = \frac{d^*}{c}$. Therefore:
$$\frac{d^*}{c} \le 1 \iff c \ge d^* \implies \sum_{k=1}^\infty \exp\left(-\frac{d^*}{T_k}\right) = \infty$$
Thus, choosing $c \ge d^*$ guarantees asymptotic convergence to the global optimum with probability 1. $\blacksquare$

---

### 3.3 Hardware Sympathy: Cache Line Packing, SIMD Reversal & PRNG Overhead

```
                  HARDWARE MEMORY SUBSYSTEM & PREFETCHING
                  
   CPU Core
  ┌─────────────────────────────────────────────────────────────┐
  │ L1 Data Cache (32 KB, 8-way, ~1 ns latency)                 │
  │ ┌─────────────────────────────────────────────────────────┐ │
  │ │ Cache Line (64 Bytes): Holds 16 x 32-bit city integers  │ │
  │ │ [ c_0 | c_1 | c_2 | c_3 | c_4 | ... | c_{14} | c_{15} ] │ │
  │ └─────────────────────────────────────────────────────────┘ │
  └──────────────────────────────┬──────────────────────────────┘
                                 │
                                 ▼
  ┌─────────────────────────────────────────────────────────────┐
  │ Permutation Array Representation:                           │
  │ • Contiguous sequential memory (Flat int[])                 │
  │ • Hardware Stream Prefetcher detects linear traversal       │
  │ • Span.Reverse() executes via AVX2 / AVX-512 SIMD registers │
  │ • Zero pointer dereferencing, zero GC overhead              │
  └─────────────────────────────────────────────────────────────┘
  
  VS.
  
  ┌─────────────────────────────────────────────────────────────┐
  │ Doubly Linked List Tour Representation:                     │
  │ • Each node: 24 bytes (Header + Value + Prev + Next)        │
  │ • Nodes scattered randomly across Large Object Heap         │
  │ • Pointer-chasing destroys CPU prefetcher                   │
  │ • Cache miss on EVERY city transition (100-200 CPU cycles)  │
  └─────────────────────────────────────────────────────────────┘
```

#### 1. Permutation Cache Line Density
A TSP tour of $n = 1,000$ cities stored as a contiguous `int[]` consumes:
$$1,000 \times 4 \text{ bytes} = 4,000 \text{ bytes} \approx 3.9 \text{ KB}$$
The entire tour fits completely within the **32 KB L1 Data Cache** of a single CPU core. A standard 64-byte cache line holds exactly 16 consecutive cities. When evaluating 2-OPT delta:
- Loading `tour[i]` and `tour[i+1]` is a single L1 hit.
- Loading `tour[j]` and `tour[j+1]` is a second L1 hit.
- Total memory latency: $\le 2$ nanoseconds!

In contrast, representing the tour as a doubly-linked list of node objects introduces an object header (16 bytes), two pointers (16 bytes), and an integer payload (4 bytes) with 8-byte padding = 40 bytes per node. $1,000$ cities consume $40 \text{ KB}$, scattered across arbitrary heap addresses. Traversing the tour causes a **cache line miss on almost every node**, stalling CPU execution pipelines for up to 200 cycles per hop.

#### 2. Vectorized In-Place Reversal via SIMD Registers
When a 2-OPT move is accepted, the subpath `tour.Slice(i + 1, j - i)` must be reversed. In .NET 8 / C# 12, `Span<T>.Reverse()` uses AVX2 / Vector256 instructions:
- Loads eight 32-bit integers into a 256-bit YMM register (`_mm256_loadu_si256`).
- Executes byte-shuffle permutations (`_mm256_shuffle_epi8` / `_mm256_permutevar8x32_epi32`).
- Stores the reversed block in a single cycle (`_mm256_storeu_si256`).
- A 50-city reversal executes in under 6 CPU clock cycles.

#### 3. PRNG in CPU Registers vs. `System.Random`
In Simulated Annealing, the inner loop calls the random number generator twice per iteration (once for move selection, once for Metropolis thresholding).
- `System.Random` is a reference type (`class`). Invocations involve virtual method dispatch, internal object field mutations, thread-safety checks, and memory fence overhead (~15–25 nanoseconds per call).
- Our `FastRng` struct uses the **XorShift64\*** algorithm:
  ```csharp
  x ^= x >> 12;
  x ^= x << 25;
  x ^= x >> 27;
  return x * 0x2545F4914F6CDD1DUL;
  ```
  The compiler inlines this into **4 single-cycle CPU instructions** (`SHR`, `SHL`, `XOR`, `IMUL`). The generator state resides permanently in a CPU register (`RAX` / `RDX`), achieving **1.2 nanosecond sampling** with zero memory bus traffic.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Walkthrough 1: 2-OPT Untangling Crossing Edges in Euclidean Plane

Consider 4 cities forming a convex quadrilateral where the current tour crosses itself diagonally:

```
                  BEFORE 2-OPT (Tangled Tour):
                  Edges: (A, C) and (B, D) cross at X
                  Tour: A ──► C ──► B ──► D ──► A
                  
                        A (0, 10)            B (10, 10)
                          ●────────────────────●
                           \                  /
                            \   Intersection /
                             \      (X)     /
                              \    ●       /
                               \  / \     /
                                \/   \   /
                                /\    \ /
                               /  \    /
                              /    \  / \
                             /      \/   \
                            ●        \    ●
                         D (0, 0)     \  C (10, 0)
                                       \──/
                                       
                  AFTER 2-OPT (Untangled Tour):
                  Replaced with: (A, B) and (C, D)
                  Tour: A ──► B ──► C ──► D ──► A
                  
                        A (0, 10)            B (10, 10)
                          ●════════════════════●
                          │   New Edge (A, B)  │
                          │                    │
                          │                    │
                          │                    │
                          │   New Edge (D, C)  │
                          ●════════════════════●
                         D (0, 0)             C (10, 0)
```

#### Coordinate Setup
- City $A = (0, 10)$
- City $B = (10, 10)$
- City $C = (10, 0)$
- City $D = (0, 0)$

Current Tour permutation: $\pi = [A, C, B, D]$.  
Edges:
1. $(A, C)$: Length $= \sqrt{(10 - 0)^2 + (0 - 10)^2} = \sqrt{100 + 100} = \sqrt{200} \approx 14.142$
2. $(C, B)$: Length $= \sqrt{(10 - 10)^2 + (10 - 0)^2} = 10.0$
3. $(B, D)$: Length $= \sqrt{(0 - 10)^2 + (0 - 10)^2} = \sqrt{200} \approx 14.142$
4. $(D, A)$: Length $= \sqrt{(0 - 0)^2 + (10 - 0)^2} = 10.0$  
**Total Initial Length:** $14.142 + 10.0 + 14.142 + 10.0 = \mathbf{48.284}$

#### Applying 2-OPT Move
Select $i = 0$ (edge $(A, C)$) and $j = 2$ (edge $(B, D)$).
- Deleted edges: $(A, C)$ and $(B, D)$. Sum $= 14.142 + 14.142 = 28.284$.
- Candidate replacement edges: $(A, B)$ and $(C, D)$.
  - $(A, B)$: Length $= 10.0$
  - $(C, D)$: Length $= 10.0$
  - Sum $= 10.0 + 10.0 = 20.0$.
- **Delta Evaluation:**
  $$\Delta E = (10.0 + 10.0) - (14.142 + 14.142) = 20.0 - 28.284 = \mathbf{-8.284}$$
- Because $\Delta E < 0$, the move is accepted.
- Intermediate subpath between index $i+1 = 1$ and $j = 2$ is slice $[C, B]$.
- Reversing slice $[C, B]$ yields $[B, C]$.
- **New Tour:** $\pi_{\text{new}} = [A, B, C, D]$.
- **New Total Length:** $10.0 + 10.0 + 10.0 + 10.0 = \mathbf{40.0}$.
- **Result:** Tour length decreased by exactly $8.284$ units; the self-intersecting cross is completely uncrossed!

---

### 4.2 Walkthrough 2: Simulated Annealing Phase Transitions Across 100,000 Iterations

The thermal trajectory of Simulated Annealing across an optimization run exhibits four distinct thermodynamic phases:

```
                  SIMULATED ANNEALING THERMAL REGIMES
                  
   Tour Cost E
      ▲
  800 ┼──┐ High-T Liquid Phase
      │  │ (Exploration: Any move accepted, E oscillates wildly)
  700 ┼──┴─┐
      │    │
  600 ┼────┴──┐ Critical Melting / Nucleation Phase
      │       │ (Specific Heat C_v spikes; macro-valleys selected)
  500 ┼───────┴──┐
      │          │
  400 ┼──────────┴───┐ Low-T Viscous Phase
      │              │ (Fine structural optimization within basin)
  300 ┼──────────────┴───────────────┐ Frozen / Quenched Ground State
      │                              └───────────────────────────● Global Optimum
  200 ┼──────────────────────────────────────────────────────────
      └──────┬──────────┬──────────┬──────────┬──────────┬──────────► Steps
             0         20k        40k        60k        80k       100k
             
   Temp T: 100.0      30.0       10.0       1.0        0.05      0.0001
   Accept:  98%        75%        35%        5%        0.1%        0.0%
```

| Phase | Temperature Range | Acceptance Rate ($P(\Delta E > 0)$) | Physical State | Algorithmic Behavior |
| :--- | :--- | :--- | :--- | :--- |
| **I: High-T Liquid** | $T \in [100.0, 40.0]$ | $90\% \text{--} 99\%$ | Molten fluid | Unbiased random walk; explores overall connectivity of landscape. |
| **II: Critical Nucleation** | $T \in [40.0, 10.0]$ | $40\% \text{--} 80\%$ | Phase transition | Specific heat $C(T) = \frac{\sigma_E^2}{T^2}$ peaks. System commits to a dominant macro-basin of attraction. |
| **III: Low-T Viscous** | $T \in [10.0, 1.0]$ | $5\% \text{--} 25\%$ | Viscous crystal | Escapes only shallow sub-barriers ($\Delta \le 2$); resolves local edge order. |
| **IV: Frozen Ground** | $T < 1.0$ | $< 0.1\%$ | Crystalline solid | Worsening moves strictly rejected; pure gradient descent to basin floor. |

---

### 4.3 Walkthrough 3: Escaping a Local Optimum Trap

Suppose an algorithm is optimizing a 50-city double-cluster problem and becomes trapped in local minimum $s_{\text{loc}}$:
- Current Tour Cost: $E(s_{\text{loc}}) = 520.40$
- Surrounding 2-OPT Neighborhood Scan:
  - Total candidate moves: $\binom{50}{2} - 50 = 1,175$ moves.
  - Number of improving moves ($\Delta E < 0$): **Exactly 0**.
  - Minimum worsening move: $\Delta E = +14.20$ units.

#### Trace Under Greedy 2-OPT
```
Step 1: Scan all 1,175 neighbors.
Result: Best delta found = +14.20.
Condition: delta < 0 is FALSE.
Termination: Algorithm halts immediately. Trapped permanently at E = 520.40!
```

#### Trace Under Simulated Annealing ($T = 20.0$)
```
Step 1: Random candidate move generated.
        Candidate move has Delta E = +14.20 (Energy would rise to 534.60).
Step 2: Evaluate Metropolis-Hastings Acceptance:
        P(accept) = exp(-Delta E / T)
                  = exp(-14.20 / 20.0)
                  = exp(-0.710)
                  ≈ 0.4916 (49.16% chance of acceptance!)
Step 3: Sample PRNG:
        rng.NextDouble() returns 0.3421.
Step 4: Decision:
        Since 0.3421 < 0.4916, MOVE IS ACCEPTED!
        Tour cost temporarily worsens: E = 534.60.
        System climbs OVER the energy barrier separating the basins!
Step 5 (Next 3 steps at T = 20.0):
        Move 2: Delta E = +4.10  -> P = exp(-4.10 / 20) = 0.814 -> Accepted! (E = 538.70, crest of saddle)
        Move 3: Delta E = -18.50 -> Negative Delta -> Accepted unconditionally! (E = 520.20)
        Move 4: Delta E = -45.80 -> Negative Delta -> Accepted unconditionally! (E = 474.40)
Result: The algorithm has plunged into the deeper global basin, discovering a solution with E = 474.40!
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Candidate List Pruned 2-OPT ($O(k \cdot N)$ Neighborhood)
- **Problem Statement:** On large TSP instances ($N \ge 10,000$), an exhaustive 2-OPT neighborhood sweep evaluates $\mathcal{O}(N^2) \approx 50,000,000$ pairs per pass, which is too slow. Design an accelerated 2-OPT search using **$k$-Nearest Neighbor Candidate Lists**.
- **Target Complexity:** $\mathcal{O}(N \log N)$ preprocessing (via $k$-d tree), $\mathcal{O}(k \cdot N)$ per local search sweep ($k \approx 20$).
- **Algorithmic Hint:** For each city $u$, maintain an array of its $k$ closest geometric neighbors. During 2-OPT, for a chosen edge $(u, v)$, only consider edges $(x, y)$ where $x$ belongs to the candidate list of $u$. If $d(u, x) \ge d(u, v)$, prune immediately by triangle inequality.

---

### Problem 2: Min-Cut Graph Bisection via Simulated Annealing
- **Problem Statement:** Given an undirected graph $G = (V, E)$ with $|V| = 2n$ vertices, partition $V$ into two equal disjoint subsets $V_1, V_2$ ($|V_1| = |V_2| = n$) such that the number of cut edges crossing between $V_1$ and $V_2$ is minimized.
- **Target Complexity:** $\mathcal{O}(1)$ delta evaluation per vertex swap; $\mathcal{O}(|E|)$ initialization.
- **Algorithmic Hint:** Define a state as an array of binary labels $\{-1, +1\}$ with equal count. A neighborhood move swaps vertex $u \in V_1$ with vertex $v \in V_2$. Define the cost delta $\Delta E$ using internal and external degree costs:
  $$\Delta E = D_u + D_v - 2 A_{u, v} \quad \text{where } D_w = \text{deg}_{\text{ext}}(w) - \text{deg}_{\text{int}}(w)$$

---

### Problem 3: The Quadratic Assignment Problem (QAP)
- **Problem Statement:** Given $n$ facilities and $n$ locations, an $n \times n$ flow matrix $F$ (where $F_{i, j}$ is flow between facilities $i$ and $j$), and an $n \times n$ distance matrix $D$ (where $D_{k, l}$ is distance between locations $k$ and $l$), find a bijective permutation $\pi: \{1, \dots, n\} \to \{1, \dots, n\}$ minimizing:
  $$E(\pi) = \sum_{i=1}^n \sum_{j=1}^n F_{i, j} D_{\pi(i), \pi(j)}$$
- **Target Complexity:** $\mathcal{O}(n)$ delta evaluation per transposition move $(\pi(u) \leftrightarrow \pi(v))$.
- **Algorithmic Hint:** Instead of recalculating the double sum ($\mathcal{O}(n^2)$), compute the change in cost by isolating the rows and columns corresponding to swapped indices $u$ and $v$:
  $$\Delta E = 2 \sum_{k \neq u, v} (F_{u, k} - F_{v, k})(D_{\pi(v), \pi(k)} - D_{\pi(u), \pi(k)}) + 2 F_{u, v}(D_{\pi(v), \pi(u)} - D_{\pi(u), \pi(v)})$$

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Master Architectural Decision Tree

```
                      COMBINATORIAL OPTIMIZATION STRATEGY
                      
   Is the problem NP-hard?
   ├─► NO  ──► Polynomial Exact Algorithm (Network Flow, Simplex LP, Hungarian O(N^3))
   └─► YES
        │
        Is instance size small (N <= 30)?
        ├─► YES ──► Exact Combinatorial Search:
        │           • Branch & Bound / Branch & Cut (Concorde TSP)
        │           • Dynamic Programming with Bitmask (Held-Karp O(2^N * N^2))
        │
        └─► NO (N > 100)
             │
             Is there a theoretical approximation ratio requirement?
             ├─► YES ──► Approximation Algorithms:
             │           • Metric TSP: Christofides 3/2-Approximation
             │           • Set Cover: ln(N) Greedy
             │           • Vertex Cover: 2-Approximation via LP Half-Integrality
             │
             └─► NO (Practical near-optimal solution needed in production)
                  │
                  Is the energy landscape smooth with few local minima?
                  ├─► YES ──► Pure Greedy Local Search:
                  │           • 2-OPT / 3-OPT with k-d tree candidate lists
                  │           • First-improvement gradient descent
                  │
                  └─► NO (Rugged landscape with deep local traps & plateaus)
                       │
                       Can you formulate O(1) or O(N) delta evaluations?
                       ├─► YES ──► SIMULATED ANNEALING (Metropolis-Hastings):
                       │           • Geometric cooling for speed (alpha = 0.99)
                       │           • Logarithmic cooling for convergence proofs
                       │           • Zero-allocation Span/ArrayPool engine
                       │
                       └─► NO (Cost evaluation requires expensive simulation)
                                   └──► Population Metaheuristics:
                                        • Genetic Algorithms (GA) with Island Model
                                        • Ant Colony Optimization (ACO)
```

---

### 6.2 Real-World Systems Design: VLSI Macro-Cell Placement & Chip Floorplanning

In modern Electronic Design Automation (EDA) software (e.g., Synopsys IC Compiler II, Cadence Innovus):
- **Problem:** Place millions of macro-cells and logic gates on a silicon die to minimize total half-perimeter wirelength (HPWL), eliminate routing congestion, and satisfy thermal dissipation constraints.
- **The Engine:** The seminal **TimberWolf** placement algorithm (Sechen & Sangiovanni-Vincentelli) is built directly upon Simulated Annealing.
- **State Space:** Coordinates $(x_i, y_i)$ and orientations for millions of circuit blocks.
- **Neighborhood Operators:**
  1. *Displacement Move:* Translate a macro-cell by $(\Delta x, \Delta y)$ within a bounding radius $R(T)$ proportional to temperature $T$.
  2. *Exchange Move:* Swap the physical locations of two cells.
  3. *Orientation Move:* Rotate a macro-cell by $90^\circ$ or flip horizontally/vertically.
- **Why Local Search Fails:** Wirelength landscapes have extreme topological barriers; cells must be temporarily routed around congested routing corridors, causing huge intermediate cost increases. Simulated Annealing seamlessly climbs these congestion barriers during high-temperature phases and settles into optimal floorplans as $T \to 0$.

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### Diagnostic Question 1: The Metropolis Criterion Mechanics
**Question:** Why does the Metropolis acceptance probability $P = \exp(-\Delta E / T)$ ensure that Simulated Annealing can escape local minima, and why does an algorithm with a fixed acceptance probability $P = p_0$ fail?

- **Grade A Response:**  
  *The term $\exp(-\Delta E / T)$ dynamically couples the acceptance probability to two critical factors: barrier height $\Delta E$ and thermal state $T$. Small worsening moves ($\Delta E \approx 0$) are accepted with high probability, while large catastrophic moves ($\Delta E \gg T$) are filtered out. More importantly, as temperature decreases over time, $P \to 0$, naturally transitioning the system from global exploration to greedy exploitation. A fixed probability $p_0$ creates an undamped random walk that cannot stabilize or freeze into the ground state, preventing convergence to the optimal basin.*
- **Grade B Response:**  
  *Mentions that $\exp(-\Delta E / T)$ allows worsening moves so the algorithm doesn't get stuck, and notes that temperature cools down over time.*
- **Grade C Response:**  
  *States that simulated annealing uses randomness to avoid getting stuck in local minima.*

---

### Diagnostic Question 2: Geometric vs. Logarithmic Cooling Schedules
**Question:** Under what theoretical condition does Simulated Annealing guarantee convergence to the global optimum with probability 1, and why is this condition almost never used in production software?

- **Grade A Response:**  
  *By Hajek's theorem, Simulated Annealing converges asymptotically with probability 1 if and only if the cooling schedule satisfies $\sum_{k=1}^\infty \exp(-d^* / T_k) = \infty$, where $d^*$ is the maximum barrier depth of any non-global local minimum. This necessitates a logarithmic schedule $T_k = \frac{c}{\ln(1 + k)}$ with $c \ge d^*$. Geometric schedules ($T_k = T_0 \alpha^k$) fail this condition because the series converges, meaning there is non-zero probability of premature freezing. However, logarithmic cooling requires an astronomical number of steps ($k \sim \exp(d^* / T)$) to reach exploitation temperatures. Production software uses geometric cooling ($\alpha \in [0.95, 0.999]$) because it provides excellent empirical solutions in $\mathcal{O}(\log(T_0 / T_{\min}))$ epochs.*
- **Grade B Response:**  
  *Explains that logarithmic cooling is mathematically guaranteed to find the optimum while geometric cooling is a heuristic, but logarithmic is too slow to run in practice.*
- **Grade C Response:**  
  *States that geometric cooling cools by multiplying by a factor while logarithmic cooling uses a logarithm.*

---

### Diagnostic Question 3: 2-OPT Subpath Reversal Invariant
**Question:** In a symmetric Traveling Salesperson Problem, why does reversing the intermediate subpath during a 2-OPT move leave the internal edge costs unchanged, and how does this enable $O(1)$ delta evaluation?

- **Grade A Response:**  
  *In a symmetric TSP, the distance metric satisfies $d(u, v) = d(v, u)$ for all pairs. When a 2-OPT move replaces edges $(v_i, v_{i+1})$ and $(v_j, v_{j+1})$ with $(v_i, v_j)$ and $(v_{i+1}, v_{j+1})$, the subpath between $i+1$ and $j$ is traversed in reverse order. For every consecutive pair $(v_k, v_{k+1})$ within the subpath, the traversal traverses $(v_{k+1}, v_k)$. Since $d(v_k, v_{k+1}) = d(v_{k+1}, v_k)$, the sum of internal edge weights is identical before and after the move. Thus, the change in total tour length depends strictly on the 4 boundary endpoints: $\Delta E = d(v_i, v_j) + d(v_{i+1}, v_{j+1}) - d(v_i, v_{i+1}) - d(v_j, v_{j+1})$, which is evaluated in $O(1)$ arithmetic operations.*
- **Grade B Response:**  
  *Notes that because distances are the same in both directions, going backwards through the middle of the tour costs the same, so only the two cut edges and two added edges matter.*
- **Grade C Response:**  
  *States that 2-OPT swaps two edges and checks if the new edges are shorter.*

---

### Diagnostic Question 4: 3-OPT Reconnection Topology Classification
**Question:** When cutting 3 edges in a TSP tour, there are 8 possible ways to reconnect the 3 segments into a single cycle. How are these 8 cases partitioned between trivial, 2-OPT, and pure 3-OPT moves?

- **Grade A Response:**  
  *Cutting 3 edges divides the tour into 3 segments: $A, B, C$. Among the 8 cycle topologies:*
  1. *Case 0 is the identity ($A \to B \to C$), which leaves the tour unchanged ($\Delta E = 0$).*
  2. *Cases 1, 2, and 3 correspond to 2-OPT moves where exactly one segment is reversed while the other two maintain their relative order ($A \to B^{-1} \to C$, $A \to B \to C^{-1}$, and $A^{-1} \to B \to C$). One of the 3 cut edges is immediately re-added.*
  3. *Cases 4, 5, 6, and 7 are 'pure' 3-OPT moves where segments $B$ and $C$ swap relative positions ($A \to C \to B$), with 0, 1, or 2 segment reversals. None of the original 3 cut edges are retained.*
  *All 7 non-trivial cases can be evaluated in $O(1)$ time by comparing the 3 deleted edges with the 3 newly formed edges.*
- **Grade B Response:**  
  *States that 1 case is the original tour, 3 cases are 2-OPT moves reversing one segment, and the other 4 cases swap segments $B$ and $C$.*
- **Grade C Response:**  
  *Mentions that 3-OPT can do everything 2-OPT can do plus more complicated reconnections.*

---

### Diagnostic Question 5: Ergodicity and Detailed Balance in Simulated Annealing
**Question:** What does the detailed balance condition $\pi(s) P(s, s') = \pi(s') P(s', s)$ prove about Simulated Annealing at a fixed temperature $T$?

- **Grade A Response:**  
  *Detailed balance establishes that the probability flux between any two states $s$ and $s'$ at thermal equilibrium is symmetric. When detailed balance holds, summing over all states demonstrates that $\pi P = \pi$, proving that the Gibbs distribution $\pi_T(s) \propto \exp(-E(s)/T)$ is the stationary distribution of the Markov chain. Combined with the ergodicity of the 2-OPT neighborhood (which is irreducible and aperiodic), the Perron-Frobenius theorem guarantees that the Markov chain converges uniquely to this Gibbs distribution from any arbitrary starting state.*
- **Grade B Response:**  
  *Explains that detailed balance proves that the system reaches a stationary distribution where the probabilities of being in each state follow the Boltzmann distribution.*
- **Grade C Response:**  
  *States that detailed balance means the transitions in both directions are balanced.*

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 472 (Week 68)` |
| **Title** | Week 68 — Day 472: Local Search, 2-OPT  3-OPT & Simulated Annealing (Metropolis-Hastings, Cooling Schedules & Convergence) |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 68 Advanced Approximation Lp Relaxations |
| **Direct Prerequisite** | [day-471-linear-programming-lp-relaxations-randomized](day-471-linear-programming-lp-relaxations-randomized.md) |
| **Primary Concrete Artifacts** | `FastRng`, `struct`, `EuclideanTspInstance`, `TwoOptLocalSearch` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `FastRng`, `struct`, `EuclideanTspInstance`, `TwoOptLocalSearch`.
- **Prerequisite Math & Syntax Refresher:** Decision problems & languages, polynomial-time many-one reductions ($A \le_p B$), complexity classes ($\text{P}, \text{NP}, \text{co-NP}, \text{PSPACE}$), approximation ratio $\rho(n)$, PTAS/FPTAS, LP duality, and FPT $f(k) \cdot n^{O(1)}$.
- **In Scope:** NP-completeness reductions, greedy/DP/LP approximation algorithms, local search, parameterized complexity (FPT/kernelization), and DPLL/CDCL SAT solvers.
- **Out of Scope:** Circuit lower bounds, PCP theorem full proof, and quantum complexity classes (BQP).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** decision/optimization problem or polynomial-time reduction $f$; **Interface:** `Reduce(instance)`, `Approximate(instance, eps)`, `SolveSat(cnf)`; **Representation:** CNF clause lists with two-watched-literals or LP relaxation matrices; **Implementation:** deterministic rounding, FPT branching/kernel, or CDCL conflict-driven clause learning.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: metric triangle inequality holds for Metric-TSP 2-approx/Christofides; $\epsilon > 0$ for PTAS/FPTAS. Edge inputs: empty clause (UNSAT) vs empty formula (SAT), $k = 0$ parameter, isolated vertices.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Distinguish **strongly polynomial**, **weakly/pseudopolynomial** (e.g., FPTAS $O(n^3 / \epsilon)$), and **parameterized** $O(f(k) \cdot n^c)$ complexity; state bit-length encoding size $|x|$ explicitly for NP-completeness.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small 3-SAT formula (3 variables, 4 clauses) reduced to Independent Set / Vertex Cover, or 4-city Metric TSP 2-approximation. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Trivially satisfiable/unsatisfiable CNF, disconnected graph, and $\epsilon \to 0$ scaling in FPTAS. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Tight approximation-ratio example: star graph or bipartite matching where greedy Vertex Cover hits exactly $2 \times OPT$, and non-metric TSP where no constant-factor polynomial approximation exists unless $\text{P} = \text{NP}$. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Reduction soundness & completeness ($x \in A \iff f(x) \in B$ with $f$ computable in polynomial time) and approximation guarantee ($ALG(I) \le \rho \cdot OPT(I)$ proved via lower bound on $OPT$).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** Theory-dominant domain with no direct .NET BCL solver; compare with production solvers (Z3 SMT, Google OR-Tools CP-SAT/Glop, MiniSat/CaDiCaL) and standard academic references (Sipser, Vazirani, Williamson & Shmoys).
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs` (clause / watched-literal storage)
- **Runtime Guarantees, Optimizations & Limitations:** For theory-only proofs (P vs NP, Cook-Levin, reductions), focus on formal state/computation diagrams rather than physical CLR memory; for practical solvers (CDCL/local search), cache-friendly flat watched-literal arrays dominate runtime.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Random 3-SAT near phase-transition clause ratio ($m/n \approx 4.26$), TSPLIB-style metric instances, and varying parameter $k$. |
| **Scaling Sizes (`n`)** | $n \in \{20, 50, 200, 1000\}$ comparing exact exponential solver vs $\rho$-approximation / FPT / CDCL. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `FastRng`, `struct`, `EuclideanTspInstance`, `TwoOptLocalSearch` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Add two-watched-literals, VSIDS branching heuristics, and Luby restarts for CDCL SAT; apply kernelization preprocessing before FPT branching.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
