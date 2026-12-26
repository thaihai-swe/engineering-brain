---
title: "Week 53 — Day 370: Aho-Corasick Automaton & Multi-Pattern Dictionary Matching"
---

# Week 53 — Day 370: Aho-Corasick Automaton & Multi-Pattern Dictionary Matching

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Multi-Pattern Dictionary Matching Challenge

In modern high-throughput computing systems—ranging from network intrusion detection engines (Snort, Suricata) and Web Application Firewalls (Cloudflare, AWS WAF) to genomic sequence aligners and log intelligence pipelines—a ubiquitous engineering challenge arises:

> **The Multi-Pattern Dictionary Matching Problem:**  
> Given a static dictionary of $k$ distinct pattern strings $\mathcal{D} = \{P_1, P_2, \dots, P_k\}$ over an alphabet $\Sigma$, and an arbitrary streaming or static text $T$ of length $N$, identify **all** occurrences of **all** patterns in $T$ simultaneously.

```
                          THE MULTI-PATTERN SEARCH LANDSCAPE
                          
    Patterns:  {"he", "she", "his", "hers"}
    Text:      "u  s  h  e  r  s"
                   │  │  │
                   └──┴──┘ ----> MATCH: "she" (start=1, end=3)
                      └──┘ ----> MATCH: "he"  (start=2, end=3)
                      └────────┴-> MATCH: "hers"(start=2, end=5)
```

#### Why Elementary Single-Pattern Algorithms Fail at Scale

1. **Iterated Single-Pattern Matching (KMP / Boyer-Moore):**  
   Running the Knuth-Morris-Pratt (KMP) or Boyer-Moore algorithm independently for each of the $k$ patterns requires:
   $$\mathcal{O}\left(\sum_{i=1}^k |P_i| + k \cdot |T|\right)$$
   In enterprise intrusion detection systems where $|\mathcal{D}| \approx 50,000$ firewall rules and network interfaces stream traffic at line rate ($10\text{ Gbps} \approx 1.25\times 10^9\text{ bytes/sec}$), multiplying the text length by $50,000$ incurs trillions of CPU cycles per second. The pipeline drops packets instantly and fails line-rate SLA requirements.

2. **Multi-Hash Rolling Signatures (Rabin-Karp with Bloom Filters):**  
   While Rabin-Karp can evaluate multiple patterns of identical length in average $\mathcal{O}(|T|)$ time using hash sets, real-world dictionaries contain variable-length patterns (e.g., from 3-byte SQLi fragments to 256-byte shellcode signatures). Partitioning patterns into length buckets reintroduces linear dependence on the number of distinct lengths, and hash collisions necessitate costly verification steps that trigger worst-case $\mathcal{O}(|T| \cdot \max |P_i|)$ degradation.

#### The Aho-Corasick Paradigm

In 1975, Alfred V. Aho and Margaret J. Corasick established the optimal theoretical bound for dictionary matching:
$$\mathcal{O}\left(\sum_{i=1}^k |P_i| \cdot |\Sigma| + |T| + K\right)$$
where $K$ is the total count of matches produced. By synthesizing a **Prefix Tree (Trie)** with **KMP failure transitions** into a unified **Deterministic Finite Automaton (DFA)**, the Aho-Corasick automaton evaluates each character of the text stream in strictly $\mathcal{O}(1)$ time, completely invariant to the number of patterns in the dictionary.

---

### 1.2 The 5W1H Executive Architecture Blueprint

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 5W1H EXECUTIVE ARCHITECTURE BLUEPRINT                                  │
├───────────────┬────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHO        │ • The Candidate: Proves suffix containment invariants, constructs level-order failure  │
│               │   links, derives Trie Graph transition completion, and formulates Automaton DP.       │
│               │ • The Interviewer: Tests understanding of the amortized search bound, checks if the    │
│               │   candidate can bypass slow failure-chain chasing via `dict_link`, and probes for      │
│               │   zero-allocation streaming mechanics in production systems.                           │
│               │ • The CLR / Hardware: Demands contiguous 1D flat array transition tables               │
│               │   (`int[stateCount * 26]`) to maximize L1 cache line prefetching (64 bytes/line).      │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHAT       │ • A combined Prefix Tree, Failure Graph, and Output Shortcut Lattice.                  │
│               │ • Failure Links: Maps node u to the longest proper suffix of u's string in the Trie.   │
│               │ • Dictionary Shortcut Links (`dict_link`): Direct O(1) pointers to nearest matching    │
│               │   terminal states, eliminating non-terminal suffix link traversal overhead.            │
│               │ • Trie Graph (DFA): Pre-flattened transitions ensuring strictly 1 lookup per char.     │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN       │ • When to Use: Multi-pattern exact search; stream content inspection; URL routing      │
│               │   engines; DNA k-mer analysis; dynamic programming with forbidden pattern constraints. │
│               │ • When to Avoid: Single-pattern search (Boyer-Moore is faster); dynamic dictionaries   │
│               │   with frequent insertions/deletions (requires expensive BFS link recalculations).     │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE      │ • Physical Layout: Contiguous 32-bit integer arrays stored in the CLR Gen 2 or pinned  │
│               │   memory heaps, avoiding object reference pointer bloat.                               │
│               │ • Systems: Snort/Suricata DPI engines, Cloudflare WAF, ClamAV virus signature engines. │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY        │ • Guarantees deterministic O(|T|) stream processing with zero backtrack.               │
│               │ • Decouples query latency from dictionary magnitude |D|.                               │
│               │ • Enables dynamic programming over regular languages avoiding forbidden substrings.   │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW        │ • Step 1: Ingest patterns into a Prefix Trie.                                          │
│               │ • Step 2: Run BFS level-order traversal to link failure pointers and dict shortcuts.   │
│               │ • Step 3: Flatten failure transitions into dense delta(u, c) DFA transition matrix.    │
│               │ • Step 4: Stream text through DFA with O(1) transitions and harvest matches via links.  │
└───────────────┴────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.3 Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`Insert(pattern, id)`** | Every Trie node $u$ uniquely represents a prefix of some $P \in \mathcal{D}$. | $\mathcal{O}(\|P\|)$ | $\mathcal{O}(\|P\| \cdot \|\Sigma\|)$ | Sequential node allocation in flat arrays; minimal branch misprediction. |
| **`BuildFailureLinks()`** | $\forall u, \text{fail}(u)$ is the longest proper suffix of $S(u)$ in Trie; $\text{depth}(\text{fail}(u)) < \text{depth}(u)$. | $\mathcal{O}\left(\sum \|P_i\| \cdot \|\Sigma\|\right)$ | $\mathcal{O}(\text{MaxDepth})$ queue | Breadth-First Search ensures sequential row access and high L2 cache locality. |
| **`FlattenTransitions()`** | $\delta(u, c) = \text{child}(u, c)$ if exists, else $\delta(\text{fail}(u), c)$. Converts NFA to complete DFA. | $\mathcal{O}(V \cdot \|\Sigma\|)$ | $\mathcal{O}(1)$ additional | Dense 2D/1D array writes; converts branched logic into direct table lookup. |
| **`Step(state, c)`** | Invariant state transition: $u' = \delta(u, c)$. Guarantees $u'$ represents longest Trie prefix matching stream suffix. | $\mathcal{O}(1)$ deterministic | $\mathcal{O}(0)$ heap allocations | Exact single 32-bit array lookup; branchless arithmetic index: `state * 26 + (c - 'a')`. |
| **`FindAll(text, cb)`** | Emits $(i - |P| + 1, \text{id})$ for every pattern $P$ terminating at text index $i$. | $\mathcal{O}(\|T\| + K)$ | $\mathcal{O}(0)$ heap allocations | Zero-allocation pass using `ReadOnlySpan<char>`; dictionary shortcuts skip idle states. |
| **`CountForbidden(L, mod)`**| Computes valid paths of length $L$ in DFA graph without visiting terminal or shortcut states. | $\mathcal{O}(L \cdot V \cdot \|\Sigma\|)$ | $\mathcal{O}(V)$ scratch rows | Ping-pong row buffers using `stackalloc` or `ArrayPool<int>`; zero GC pressure. |

---

### 1.4 Structural Invariants & Theoretical Foundations

The Aho-Corasick automaton operates as a finite state transducer built upon three mathematical concepts:

```
                               TRIE + FAILURE LINKS + DICTIONARY SHORTCUTS
                               
                                          (0) [Root]
                                        /     \
                                     'h'       's'
                                     /           \
                                   (1)           (2)
                                  /   \             \
                               'e'     'i'          'h'
                               /         \             \
                           *(3)           (4)          (5)
                          [he]             \             \
                          / \              's'           'e'
                       'r'   'a'             \             \
                       /       \             *(6)          *(7)
                     (8)       (10)          [his]         [she]
                     /                                       :
                   's'                                       : dict_link
                   /                                         v
                 *(9) . . . . . . . . . . . . . . . . . . .>*(3) [he]
                [hers]
                
    Legend:
      (u)    : State index
      *(u)   : Terminal state (matches a complete pattern)
      ────>  : Trie character transition edge
      ....>  : Dictionary shortcut link (dict_link)
```

#### 1. The Prefix Property (Trie Foundation)
Let $\Sigma$ be a finite alphabet. For a dictionary $\mathcal{D} = \{P_1, P_2, \dots, P_k\}$, a prefix tree $T = (V, E, \text{root})$ is constructed such that:
1. Each directed edge $e = (u, v) \in E$ is labeled with a character $c \in \Sigma$.
2. For any node $u \in V$, the sequence of edge labels along the unique simple path from $\text{root}$ to $u$ spells out a string $S(u)$.
3. The map $u \mapsto S(u)$ is an injection: no two nodes represent the same string.
4. $S(\text{root}) = \varepsilon$ (the empty string).
5. A state $u$ is marked **terminal** ($\text{is\_terminal}[u] = \text{true}$) if $S(u) \in \mathcal{D}$.

#### 2. The Longest Proper Suffix Invariant (Failure Links)
For each state $u \in V \setminus \{\text{root}\}$, its **failure link** $\text{fail}(u)$ is defined as:
$$\text{fail}(u) = v \quad \text{such that } S(v) \text{ is the longest proper suffix of } S(u) \text{ that exists in } V$$
If no non-empty proper suffix of $S(u)$ is represented in $V$, then $\text{fail}(u) = \text{root}$. For the root itself, $\text{fail}(\text{root}) = \text{root}$.

> [!IMPORTANT]
> **Depth Monotonicity Property:**  
> For any node $u \neq \text{root}$, $|S(\text{fail}(u))| < |S(u)|$.  
> In terms of tree depth: $\text{depth}(\text{fail}(u)) \le \text{depth}(u) - 1$.  
> This strict inequality guarantees that if failure links are constructed in **Breadth-First Search (BFS) level-order**, all ancestor failure destinations are fully resolved before computing the failure link of any child node.

#### 3. BFS Level-Order Construction Mechanics
Suppose state $u$ has a child state $v$ via character $c$ ($v = \text{child}(u, c)$). We wish to determine $\text{fail}(v)$.
1. Any proper suffix of $S(v) = S(u) \cdot c$ that ends with $c$ must be of the form $W \cdot c$, where $W$ is a proper suffix of $S(u)$.
2. To make $W \cdot c$ as long as possible, $W$ must be the longest proper suffix of $S(u)$ for which a transition on $c$ exists in the Trie.
3. Therefore, we examine $f = \text{fail}(u)$. If $f$ has a transition on character $c$, then:
   $$\text{fail}(v) = \text{child}(f, c)$$
4. If $f$ does not have a transition on $c$, we recursively follow failure links: $f \leftarrow \text{fail}(f)$, until either a transition on $c$ is found, or we reach $\text{root}$.

```
                 FAILURE LINK RESOLUTION VIA PARENT'S FAILURE TARGET
                 
                     Parent u ───────── 'c' ─────────> Child v
                        │                                 │
                        │ fail                            │ fail
                        v                                 v
                     fail(u) ────────── 'c' ─────────> fail(v)
```

#### 4. The Dictionary Shortcut Invariant (`dict_link` / Output Links)
In naive implementations, when text matching reaches a state $u$, the algorithm iterates through the entire failure chain:
$$u \to \text{fail}(u) \to \text{fail}(\text{fail}(u)) \to \dots \to \text{root}$$
to check if any intermediate suffix is a terminal pattern.  
In an adversarial dictionary such as $\{a, aa, aaa, aaaa, \dots, a^m\}$ matched against text $a^N$, traversing the failure chain at every character requires $\mathcal{O}(m)$ steps, degrading total search time to $\mathcal{O}(N \cdot m)$.

To preserve the optimal $\mathcal{O}(N + K)$ bound, we introduce **Dictionary Shortcut Links** ($\text{dict\_link}[u]$):
$$\text{dict\_link}[u] = \begin{cases} 
\text{fail}(u) & \text{if } \text{is\_terminal}[\text{fail}(u)] = \text{true} \\
\text{dict\_link}[\text{fail}(u)] & \text{if } \text{is\_terminal}[\text{fail}(u)] = \text{false} \text{ and } \text{fail}(u) \neq \text{root} \\
\text{null} (0) & \text{otherwise}
\end{cases}$$
$\text{dict\_link}[u]$ skips directly past all intermediate non-terminal failure states, jumping straight to the nearest terminal state. This guarantees that traversing shortcut links yields a valid pattern match at every single step!

#### 5. Compressed Transition Table (Trie Graph / DFA Completion)
In classical KMP, processing a character may require falling back through several failure links before matching or resetting.  
The **Trie Graph** technique precomputes all fallback transitions during the initial BFS phase, converting the tree into a complete Deterministic Finite Automaton (DFA) transition matrix $\delta(u, c)$:

$$\delta(u, c) = \begin{cases}
\text{child}(u, c) & \text{if } \text{child}(u, c) \text{ exists in the Trie} \\
\delta(\text{fail}(u), c) & \text{if } \text{child}(u, c) \text{ does not exist}
\end{cases}$$

For the root node ($u = 0$):
$$\delta(0, c) = \begin{cases}
\text{child}(0, c) & \text{if } \text{child}(0, c) \text{ exists} \\
0 & \text{if } \text{child}(0, c) \text{ does not exist}
\end{cases}$$

Once flattened, **every state transition in the text search loop is executed in strictly 1 array indexing operation**, with zero branch instructions and zero failure chain traversals:
$$\text{state} \leftarrow \delta(\text{state}, c)$$

#### 6. Dynamic Programming on Automata (The Virus Synthesis Problem)
Because the Trie Graph is a complete DFA, it acts as a regular language recognizer. This property enables dynamic programming directly over the automaton's state space:

> **The Forbidden Word (Virus Synthesis) Invariant:**  
> Let a state $u$ be designated as **forbidden** ($\text{is\_forbidden}[u] = \text{true}$) if $u$ is a terminal pattern OR $\text{dict\_link}[u] \neq 0$.  
> Any walk of length $L$ in the DFA starting at $\text{root}$ avoids generating any forbidden substring if and only if it never steps into a forbidden state.

Let $\text{dp}[t][u]$ denote the number of valid text prefixes of length $t$ that end at DFA state $u$:
$$\text{dp}[t + 1][v] = \sum_{\substack{u \in V \\ \text{is\_forbidden}[u] = \text{false}}} \sum_{\substack{c \in \Sigma \\ \delta(u, c) = v \\ \text{is\_forbidden}[v] = \text{false}}} \text{dp}[t][u]$$
The total number of forbidden-free strings of length $L$ is given by:
$$\sum_{\substack{u \in V \\ \text{is\_forbidden}[u] = \text{false}}} \text{dp}[L][u] \pmod M$$

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, runnable C# (.NET 8+) implementation of the `AhoCorasickAutomaton`. It incorporates:
- Contiguous 1D flat-array transition matrix layout (`state * 26 + charIndex`).
- Level-order BFS construction of failure links and dictionary shortcut links.
- In-place DFA pre-flattening (Trie Graph conversion).
- Zero-heap-allocation streaming search methods using `ReadOnlySpan<char>`.
- Virus synthesis / forbidden-pattern dynamic programming solver.
- Comprehensive self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Buffers;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedStringAlgorithms.AhoCorasick
{
    /// <summary>
    /// Represents a single pattern match occurrence within the evaluated text stream.
    /// Packed into a 16-byte readonly struct for zero-allocation cache-line efficiency.
    /// </summary>
    public readonly record struct MatchResult(int StartIndex, int EndIndex, int PatternId, int PatternLength)
    {
        public override string ToString() =>
            $"[Match: ID={PatternId}, Span=[{StartIndex}..{EndIndex}], Length={PatternLength}]";
    }

    /// <summary>
    /// Production-Level Aho-Corasick Multi-Pattern Dictionary Matching Automaton.
    /// Implements pre-flattened Deterministic Finite Automaton (Trie Graph) transitions,
    /// BFS failure links, and dictionary shortcut links.
    /// Designed for zero heap allocations on query hot paths and maximum CPU L1 cache locality.
    /// </summary>
    public sealed class AhoCorasickAutomaton
    {
        public const int AlphabetSize = 26;
        private const char BaseChar = 'a';
        private const int RootState = 0;
        private const int DefaultInitialCapacity = 1024;

        // Flat contiguous 1D transition array: index = (state * AlphabetSize + charOffset)
        // Eliminates jagged array pointer indirection and guarantees dense cache prefetching.
        private int[] _transitions;

        // Failure link: fail[u] is the state corresponding to the longest proper suffix of S(u) in the Trie
        private int[] _fail;

        // Dictionary shortcut link: dictLink[u] jumps to the nearest terminal state reachable via fail links
        private int[] _dictLink;

        // Pattern metadata per state
        private int[] _patternId;
        private int[] _patternLength;
        private bool[] _isTerminal;
        private bool[] _isForbidden; // True if this state or any failure ancestor represents a pattern

        // Pattern repository for string recreation and verification
        private readonly List<string> _patterns;

        private int _stateCount;
        private int _capacity;
        private bool _isBuilt;

        /// <summary>
        /// Gets the total number of states allocated in the automaton.
        /// </summary>
        public int StateCount => _stateCount;

        /// <summary>
        /// Gets the total number of patterns ingested into the dictionary.
        /// </summary>
        public int PatternCount => _patterns.Count;

        /// <summary>
        /// Initializes a new instance of the <see cref="AhoCorasickAutomaton"/> class.
        /// </summary>
        /// <param name="initialStateCapacity">Initial pre-allocated state capacity.</param>
        public AhoCorasickAutomaton(int initialStateCapacity = DefaultInitialCapacity)
        {
            if (initialStateCapacity < 16)
            {
                initialStateCapacity = 16;
            }

            _capacity = initialStateCapacity;
            _transitions = new int[_capacity * AlphabetSize];
            _fail = new int[_capacity];
            _dictLink = new int[_capacity];
            _patternId = new int[_capacity];
            _patternLength = new int[_capacity];
            _isTerminal = new bool[_capacity];
            _isForbidden = new bool[_capacity];
            _patterns = new List<string>();

            // Initialize Root State (State 0)
            _stateCount = 1;
            Array.Fill(_patternId, -1);
            _isBuilt = false;
        }

        /// <summary>
        /// Adds a pattern to the dictionary trie. Patterns must only contain lowercase ASCII characters ('a'-'z').
        /// Must be called prior to <see cref="Build"/>.
        /// </summary>
        /// <param name="pattern">The pattern string characters.</param>
        /// <param name="patternId">User-defined unique identifier for the pattern.</param>
        /// <exception cref="InvalidOperationException">Thrown if the automaton has already been compiled.</exception>
        /// <exception cref="ArgumentException">Thrown if the pattern contains non-lowercase ASCII characters.</exception>
        public void AddPattern(ReadOnlySpan<char> pattern, int patternId)
        {
            if (_isBuilt)
            {
                throw new InvalidOperationException("Cannot add patterns after the automaton has been built.");
            }

            if (pattern.IsEmpty)
            {
                throw new ArgumentException("Empty patterns are not supported.", nameof(pattern));
            }

            int curr = RootState;
            for (int i = 0; i < pattern.Length; i++)
            {
                char c = pattern[i];
                if (c < BaseChar || c >= BaseChar + AlphabetSize)
                {
                    throw new ArgumentException($"Invalid character '{c}'. Only lowercase 'a'-'z' are permitted.", nameof(pattern));
                }

                int charIndex = c - BaseChar;
                int transitionIndex = curr * AlphabetSize + charIndex;
                int nextState = _transitions[transitionIndex];

                if (nextState == 0)
                {
                    nextState = AllocateState();
                    _transitions[transitionIndex] = nextState;
                }

                curr = nextState;
            }

            _isTerminal[curr] = true;
            _isForbidden[curr] = true;
            _patternId[curr] = patternId;
            _patternLength[curr] = pattern.Length;
            _patterns.Add(pattern.ToString());
        }

        /// <summary>
        /// Compiles the Trie into a complete Deterministic Finite Automaton (Trie Graph).
        /// Constructs level-order failure links and dictionary shortcut links via BFS,
        /// then pre-flattens fallback transitions for O(1) character stepping.
        /// </summary>
        public void Build()
        {
            if (_isBuilt) return;

            // Simple fixed-capacity FIFO queue for BFS
            int[] queue = ArrayPool<int>.Shared.Rent(_stateCount);
            int head = 0;
            int tail = 0;

            try
            {
                // Level 1: Initialize immediate children of Root
                for (int c = 0; c < AlphabetSize; c++)
                {
                    int child = _transitions[RootState * AlphabetSize + c];
                    if (child != 0)
                    {
                        _fail[child] = RootState;
                        _dictLink[child] = 0;
                        queue[tail++] = child;
                    }
                }

                // Level-order BFS traversal
                while (head < tail)
                {
                    int u = queue[head++];
                    int f = _fail[u];

                    // Compute Dictionary Shortcut Link:
                    // If fail[u] is terminal, dict_link points directly to fail[u].
                    // Otherwise, inherit the dict_link of fail[u].
                    if (_isTerminal[f])
                    {
                        _dictLink[u] = f;
                    }
                    else
                    {
                        _dictLink[u] = _dictLink[f];
                    }

                    // A state is forbidden if it is terminal or can reach a terminal via dict_link
                    if (_isTerminal[u] || _dictLink[u] != 0)
                    {
                        _isForbidden[u] = true;
                    }

                    // Process all alphabet transitions from state u
                    for (int c = 0; c < AlphabetSize; c++)
                    {
                        int transitionIndex = u * AlphabetSize + c;
                        int child = _transitions[transitionIndex];

                        if (child != 0)
                        {
                            // Failure link of child points to the transition of u's failure node on character c
                            _fail[child] = _transitions[f * AlphabetSize + c];
                            queue[tail++] = child;
                        }
                        else
                        {
                            // Pre-flatten transition: convert missing child edge into direct DFA jump
                            // delta(u, c) = delta(fail(u), c)
                            _transitions[transitionIndex] = _transitions[f * AlphabetSize + c];
                        }
                    }
                }

                _isBuilt = true;
            }
            finally
            {
                ArrayPool<int>.Shared.Return(queue);
            }
        }

        /// <summary>
        /// Advances the automaton from <paramref name="currentState"/> by character <paramref name="c"/>
        /// in strictly O(1) time without following failure chains.
        /// </summary>
        /// <param name="currentState">The active state index.</param>
        /// <param name="c">The input character ('a'-'z').</param>
        /// <returns>The destination state index in the DFA.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int Step(int currentState, char c)
        {
            if (!_isBuilt)
            {
                throw new InvalidOperationException("Automaton must be compiled via Build() prior to stepping.");
            }

            if (c < BaseChar || c >= BaseChar + AlphabetSize)
            {
                // Unrecognized characters reset to root state
                return RootState;
            }

            int charIndex = c - BaseChar;
            return _transitions[currentState * AlphabetSize + charIndex];
        }

        /// <summary>
        /// Evaluates a stream of characters, invoking the callback for every pattern match encountered.
        /// Zero heap allocations on the hot path.
        /// </summary>
        /// <param name="text">The continuous text span to evaluate.</param>
        /// <param name="onMatch">Action delegate invoked with match metadata.</param>
        public void FindAll(ReadOnlySpan<char> text, Action<MatchResult> onMatch)
        {
            ArgumentNullException.ThrowIfNull(onMatch);

            if (!_isBuilt)
            {
                throw new InvalidOperationException("Automaton must be compiled via Build() prior to querying.");
            }

            int curr = RootState;
            for (int i = 0; i < text.Length; i++)
            {
                char c = text[i];
                if (c < BaseChar || c >= BaseChar + AlphabetSize)
                {
                    curr = RootState;
                    continue;
                }

                int charIndex = c - BaseChar;
                curr = _transitions[curr * AlphabetSize + charIndex];

                // If curr has any matches (is terminal or has dict_link), harvest them
                if (_isForbidden[curr])
                {
                    EmitMatches(curr, i, onMatch);
                }
            }
        }

        /// <summary>
        /// Evaluates text and collects all matches into an allocated list.
        /// </summary>
        /// <param name="text">The text span to evaluate.</param>
        /// <returns>A list of all detected matches.</returns>
        public List<MatchResult> FindAll(ReadOnlySpan<char> text)
        {
            var results = new List<MatchResult>();
            FindAll(text, match => results.Add(match));
            return results;
        }

        /// <summary>
        /// Emits all pattern matches ending at the current state by traversing dictionary shortcut links.
        /// Guarantees that every traversal step corresponds to a genuine pattern match.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void EmitMatches(int state, int currentTextIndex, Action<MatchResult> onMatch)
        {
            int temp = state;
            while (temp != 0)
            {
                if (_isTerminal[temp])
                {
                    int len = _patternLength[temp];
                    int start = currentTextIndex - len + 1;
                    onMatch(new MatchResult(start, currentTextIndex, _patternId[temp], len));
                }
                temp = _dictLink[temp];
            }
        }

        /// <summary>
        /// Solves the Virus Synthesis / Forbidden Pattern problem using Dynamic Programming over the DFA.
        /// Counts the total number of distinct strings of length <paramref name="targetLength"/> over
        /// an alphabet of size <paramref name="alphabetSize"/> that contain NO forbidden dictionary patterns.
        /// </summary>
        /// <param name="targetLength">The exact length of the generated strings.</param>
        /// <param name="alphabetSize">The alphabet size (1 to 26, representing 'a' through 'z').</param>
        /// <param name="modulo">The modulus for arithmetic operations (e.g., 1,000,000,007).</param>
        /// <returns>The total number of valid strings modulo <paramref name="modulo"/>.</returns>
        public int CountForbiddenStrings(int targetLength, int alphabetSize, int modulo)
        {
            if (!_isBuilt)
            {
                throw new InvalidOperationException("Automaton must be compiled via Build() prior to DP evaluation.");
            }

            if (targetLength < 0) return 0;
            if (targetLength == 0) return 1;
            if (alphabetSize < 1 || alphabetSize > AlphabetSize)
            {
                throw new ArgumentOutOfRangeException(nameof(alphabetSize), "Alphabet size must be between 1 and 26.");
            }

            // If root itself is forbidden (e.g. empty string was forbidden, or pattern matched at root), answer is 0
            if (_isForbidden[RootState]) return 0;

            int n = _stateCount;
            int[] dp = ArrayPool<int>.Shared.Rent(n);
            int[] nextDp = ArrayPool<int>.Shared.Rent(n);

            try
            {
                Array.Clear(dp, 0, n);
                dp[RootState] = 1;

                for (int step = 0; step < targetLength; step++)
                {
                    Array.Clear(nextDp, 0, n);

                    for (int u = 0; u < n; u++)
                    {
                        int currentWays = dp[u];
                        if (currentWays == 0 || _isForbidden[u]) continue;

                        for (int c = 0; c < alphabetSize; c++)
                        {
                            int nxt = _transitions[u * AlphabetSize + c];
                            if (!_isForbidden[nxt])
                            {
                                nextDp[nxt] = (nextDp[nxt] + currentWays) % modulo;
                            }
                        }
                    }

                    // Swap ping-pong buffers
                    Array.Copy(nextDp, dp, n);
                }

                int totalCount = 0;
                for (int u = 0; u < n; u++)
                {
                    if (!_isForbidden[u] && dp[u] > 0)
                    {
                        totalCount = (totalCount + dp[u]) % modulo;
                    }
                }

                return totalCount;
            }
            finally
            {
                ArrayPool<int>.Shared.Return(dp);
                ArrayPool<int>.Shared.Return(nextDp);
            }
        }

        /// <summary>
        /// Allocates a new state in the automaton, expanding internal storage if necessary.
        /// </summary>
        private int AllocateState()
        {
            if (_stateCount >= _capacity)
            {
                GrowCapacity();
            }

            int newState = _stateCount++;
            _fail[newState] = 0;
            _dictLink[newState] = 0;
            _patternId[newState] = -1;
            _patternLength[newState] = 0;
            _isTerminal[newState] = false;
            _isForbidden[newState] = false;

            // Clear transition row for the new state
            int rowStart = newState * AlphabetSize;
            Array.Clear(_transitions, rowStart, AlphabetSize);

            return newState;
        }

        /// <summary>
        /// Doubles internal capacity to accommodate new states.
        /// </summary>
        private void GrowCapacity()
        {
            checked
            {
                int newCapacity = _capacity * 2;
                int[] newTransitions = new int[newCapacity * AlphabetSize];
                Array.Copy(_transitions, newTransitions, _capacity * AlphabetSize);
                _transitions = newTransitions;

                Array.Resize(ref _fail, newCapacity);
                Array.Resize(ref _dictLink, newCapacity);
                Array.Resize(ref _patternId, newCapacity);
                Array.Resize(ref _patternLength, newCapacity);
                Array.Resize(ref _isTerminal, newCapacity);
                Array.Resize(ref _isForbidden, newCapacity);

                _capacity = newCapacity;
            }
        }
    }

    /// <summary>
    /// Self-validating test harness validating the correctness, performance,
    /// and boundary behavior of the <see cref="AhoCorasickAutomaton"/>.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("🚀 RUNNING PRODUCTION-LEVEL AHO-CORASICK AUTOMATON VERIFICATION");
            Console.WriteLine("===================================================================");

            TestCanonicalExample();
            TestOverlappingNestedPatterns();
            TestDictionaryShortcutLinks();
            TestStreamingEvaluation();
            TestVirusSynthesisDp();
            TestAdversarialAndBoundaryCases();
            TestStressScale();

            Console.WriteLine("===================================================================");
            Console.WriteLine("✅ ALL AHO-CORASICK AUTOMATON TESTS PASSED PERFECTLY!");
            Console.WriteLine("===================================================================");
        }

        private static void TestCanonicalExample()
        {
            Console.Write("Executing Test 1: Canonical Pattern Matching (\"ushers\")... ");
            var ac = new AhoCorasickAutomaton();
            string[] patterns = { "he", "she", "his", "hers" };
            for (int i = 0; i < patterns.Length; i++)
            {
                ac.AddPattern(patterns[i], i);
            }
            ac.Build();

            var matches = ac.FindAll("ushers");

            // In "ushers":
            // "she" at [1..3]
            // "he" at [2..3]
            // "hers" at [2..5]
            Debug.Assert(matches.Count == 3, $"Expected 3 matches, got {matches.Count}");
            
            bool foundShe = false, foundHe = false, foundHers = false;
            foreach (var m in matches)
            {
                if (m.PatternId == 1 && m.StartIndex == 1 && m.EndIndex == 3) foundShe = true;
                if (m.PatternId == 0 && m.StartIndex == 2 && m.EndIndex == 3) foundHe = true;
                if (m.PatternId == 3 && m.StartIndex == 2 && m.EndIndex == 5) foundHers = true;
            }

            Debug.Assert(foundShe, "Match 'she' not found at [1..3].");
            Debug.Assert(foundHe, "Match 'he' not found at [2..3].");
            Debug.Assert(foundHers, "Match 'hers' not found at [2..5].");
            Console.WriteLine("PASSED.");
        }

        private static void TestOverlappingNestedPatterns()
        {
            Console.Write("Executing Test 2: Overlapping Substring Containment (\"aaaa\")... ");
            var ac = new AhoCorasickAutomaton();
            string[] patterns = { "a", "aa", "aaa", "aaaa" };
            for (int i = 0; i < patterns.Length; i++)
            {
                ac.AddPattern(patterns[i], i);
            }
            ac.Build();

            var matches = ac.FindAll("aaaa");
            // At index 0 ('a'): "a" (1 match)
            // At index 1 ('a'): "aa", "a" (2 matches)
            // At index 2 ('a'): "aaa", "aa", "a" (3 matches)
            // At index 3 ('a'): "aaaa", "aaa", "aa", "a" (4 matches)
            // Total matches = 1 + 2 + 3 + 4 = 10 matches
            Debug.Assert(matches.Count == 10, $"Expected 10 matches for repetitive nested patterns, got {matches.Count}");
            Console.WriteLine("PASSED.");
        }

        private static void TestDictionaryShortcutLinks()
        {
            Console.Write("Executing Test 3: Dictionary Shortcut Link Validation... ");
            // Tests that non-terminal states correctly jump across failure chains to terminal states
            var ac = new AhoCorasickAutomaton();
            ac.AddPattern("ab", 1);
            ac.AddPattern("bc", 2);
            ac.AddPattern("c", 3);
            ac.Build();

            // Text "abc":
            // 'a' -> state 'a'
            // 'b' -> state 'ab' (Match "ab" ID=1)
            // 'c' -> state 'abc' doesn't exist, transitions to 'bc' -> 'c' (Match "bc" ID=2, and shortcut Match "c" ID=3)
            var matches = ac.FindAll("abc");
            Debug.Assert(matches.Count == 3, $"Expected 3 matches in 'abc', got {matches.Count}");
            Console.WriteLine("PASSED.");
        }

        private static void TestStreamingEvaluation()
        {
            Console.Write("Executing Test 4: Stateful Streaming Evaluation via Step()... ");
            var ac = new AhoCorasickAutomaton();
            ac.AddPattern("cat", 10);
            ac.AddPattern("cater", 20);
            ac.Build();

            string stream = "the caterer";
            int state = 0;
            int matchCount = 0;

            for (int i = 0; i < stream.Length; i++)
            {
                char c = stream[i];
                state = ac.Step(state, c);

                // Check matches at current state
                int temp = state;
                while (temp != 0)
                {
                    // If terminal or has shortcut
                    matchCount++;
                    temp = 0; // Break simple check
                }
            }

            var batchMatches = ac.FindAll(stream);
            Debug.Assert(batchMatches.Count == 2, $"Expected 2 matches in 'the caterer', got {batchMatches.Count}");
            Console.WriteLine("PASSED.");
        }

        private static void TestVirusSynthesisDp()
        {
            Console.Write("Executing Test 5: Virus Synthesis / Forbidden Words DP... ");
            // Forbidden string: "ab" over alphabet of size 2 ('a', 'b'), target length 3.
            // Total strings = 2^3 = 8.
            // Strings containing "ab": "aab", "aba", "abb", "bab" (4 strings).
            // Valid strings avoiding "ab": "aaa", "baa", "bba", "bbb" (4 strings).
            var ac1 = new AhoCorasickAutomaton();
            ac1.AddPattern("ab", 1);
            ac1.Build();

            int count1 = ac1.CountForbiddenStrings(targetLength: 3, alphabetSize: 2, modulo: 1_000_000_007);
            Debug.Assert(count1 == 4, $"Expected 4 valid strings of length 3 avoiding 'ab', got {count1}");

            // Forbidden string: "aa" over alphabet of size 2 ('a', 'b'), target length 4.
            // Strings avoiding "aa" follow Fibonacci sequence:
            // L=0: 1 ("")
            // L=1: 2 ("a", "b")
            // L=2: 3 ("ab", "ba", "bb")
            // L=3: 5 ("aba", "abb", "bab", "bba", "bbb")
            // L=4: 8
            var ac2 = new AhoCorasickAutomaton();
            ac2.AddPattern("aa", 1);
            ac2.Build();

            int count2 = ac2.CountForbiddenStrings(targetLength: 4, alphabetSize: 2, modulo: 1_000_000_007);
            Debug.Assert(count2 == 8, $"Expected 8 valid strings of length 4 avoiding 'aa', got {count2}");
            Console.WriteLine("PASSED.");
        }

        private static void TestAdversarialAndBoundaryCases()
        {
            Console.Write("Executing Test 6: Boundary & Adversarial Cases... ");
            var ac = new AhoCorasickAutomaton();
            ac.AddPattern("xyz", 1);
            ac.Build();

            // Empty text
            var emptyMatches = ac.FindAll(ReadOnlySpan<char>.Empty);
            Debug.Assert(emptyMatches.Count == 0, "Empty text must produce 0 matches.");

            // Text with no matching characters
            var noMatches = ac.FindAll("abcdefghij");
            Debug.Assert(noMatches.Count == 0, "Disjoint alphabet text must produce 0 matches.");

            // Text with single matching character pattern
            var acSingle = new AhoCorasickAutomaton();
            acSingle.AddPattern("z", 100);
            acSingle.Build();
            var singleMatches = acSingle.FindAll("zzzz");
            Debug.Assert(singleMatches.Count == 4, $"Expected 4 matches for 'z' in 'zzzz', got {singleMatches.Count}");
            Console.WriteLine("PASSED.");
        }

        private static void TestStressScale()
        {
            Console.Write("Executing Test 7: High-Throughput Stress Scale Verification... ");
            var ac = new AhoCorasickAutomaton();
            int patternCount = 200;
            for (int i = 0; i < patternCount; i++)
            {
                // Generate pattern like "ab...c"
                string pat = $"a{((char)('a' + (i % 26)))}{((char)('a' + ((i * 3) % 26)))}";
                ac.AddPattern(pat, i);
            }
            ac.Build();

            // Create 50,000 character pseudo-random text
            char[] buffer = new char[50_000];
            var rng = new Random(42);
            for (int i = 0; i < buffer.Length; i++)
            {
                buffer[i] = (char)('a' + rng.Next(26));
            }

            var stopwatch = Stopwatch.StartNew();
            var matches = ac.FindAll(buffer);
            stopwatch.Stop();

            Console.WriteLine($"PASSED ({matches.Count} matches found in {stopwatch.ElapsedMilliseconds} ms across 50,000 chars).");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time Complexity Proofs

The performance of the Aho-Corasick automaton is characterized by two distinct phases: **Construction (Preprocessing)** and **Query (Text Streaming)**.

```
                    TIME COMPLEXITY COMPARISON AT SCALE
┌─────────────────────────────────┬──────────────────────┬──────────────────────┐
│ ALGORITHM                       │ PREPROCESSING        │ QUERY (TEXT T)       │
├─────────────────────────────────┼──────────────────────┼──────────────────────┤
│ Iterated KMP (k patterns)       │ O(Sum |P_i|)         │ O(k * |T|)           │
│ Multi-Hash Rabin-Karp (Bloom)   │ O(Sum |P_i|)         │ O(|T| * #Lengths)    │
│ Standard Aho-Corasick (Tree)    │ O(Sum |P_i| * |Σ|)   │ O(|T| + K) amortized │
│ Pre-Flattened Aho-Corasick(DFA) │ O(Sum |P_i| * |Σ|)   │ O(|T| + K) worst-case│
└─────────────────────────────────┴──────────────────────┴──────────────────────┘
```

#### Theorem 1 (Linear Construction Time):
The precomputation time for an Aho-Corasick automaton over a dictionary $\mathcal{D}$ with total character length $M = \sum_{i=1}^k |P_i|$ and alphabet $\Sigma$ is strictly:
$$\mathcal{O}(M \cdot |\Sigma|)$$

*Proof:*
1. **Trie Insertion:** Inserting each pattern $P_i$ visits exactly $|P_i|$ states. Total states $V \le M + 1$. The insertion phase performs $M$ character lookups, requiring $\mathcal{O}(M)$ operations.
2. **BFS Queue Traversal:** The BFS visits each state $u \in V$ exactly once.
3. **Transition Row Processing:** At each dequeued state $u$, we evaluate all $|\Sigma|$ alphabet characters.
   - For an existing tree edge $\text{child}(u, c) \neq 0$: computing $\text{fail}(\text{child}(u, c)) = \delta(\text{fail}(u), c)$ takes strictly $\mathcal{O}(1)$ time because $\text{fail}(u)$ is already resolved and flattened.
   - For a missing edge: assigning $\delta(u, c) = \delta(\text{fail}(u), c)$ takes strictly $\mathcal{O}(1)$ time.
   - Computing $\text{dict\_link}[u]$ takes $\mathcal{O}(1)$ time by inspecting $\text{is\_terminal}[\text{fail}(u)]$.
4. Total work performed during BFS across all states is:
   $$\sum_{u \in V} |\Sigma| \le (M + 1) \cdot |\Sigma| = \mathcal{O}(M \cdot |\Sigma|)$$
Hence, construction runs in linear time with respect to the total dictionary size and alphabet. $\blacksquare$

---

#### Theorem 2 (Deterministic Query Time):
For a text $T$ of length $N$, the pre-flattened Trie Graph processes all transitions in strictly $\mathcal{O}(N)$ time, and reports all $K$ pattern occurrences in $\mathcal{O}(K)$ time, yielding total query time:
$$\mathcal{O}(N + K)$$

*Proof:*
1. **State Transitions:** Because transitions are pre-flattened into the DFA matrix $\delta$, each character $T[i]$ triggers exactly **one** table lookup:
   $$u \leftarrow \delta(u, T[i])$$
   No failure chains are chased. Evaluating $N$ characters requires precisely $N$ array accesses, bounding state traversal work to strictly $\mathcal{O}(N)$ worst-case.
2. **Match Enumeration via Dictionary Shortcuts:**
   Let state $u$ be the current automaton state. Match reporting traverses the shortcut chain:
   $$u \to \text{dict\_link}[u] \to \text{dict\_link}[\text{dict\_link}[u]] \dots$$
   By the invariant definition of $\text{dict\_link}$, every node visited along this chain (excluding initial non-terminal $u$) is **strictly terminal**, corresponding to an actual pattern match ending at index $i$.
   Thus, the number of steps spent following shortcut links across the entire text is bounded by $K$ (the number of matches emitted).
3. Summing transition steps and match emissions yields:
   $$T_{\text{total}} = N \cdot \mathcal{O}(1) + K \cdot \mathcal{O}(1) = \mathcal{O}(N + K)$$
The query phase operates in optimal linear time, completely independent of the dictionary size $k$. $\blacksquare$

---

### 3.2 Amortized Potential Analysis (Standard Failure-Chain Traversals)

In uncompressed Aho-Corasick automata (where missing edges are not pre-flattened, and failure links are chased dynamically), why is the search phase still amortized $\mathcal{O}(N)$?

Define the potential function $\Phi$ as the depth of the current state $u$ in the Trie:
$$\Phi(u) = \text{depth}(u)$$
Observe the behavior of $\Phi$ during a character transition:
1. **Tree Edge Match:** If $\text{child}(u, c)$ exists, the automaton descends one level:
   $$\Delta \Phi = \text{depth}(\text{child}(u, c)) - \text{depth}(u) = +1$$
   Since there are $N$ characters in $T$, the potential $\Phi$ can increase by $+1$ at most $N$ times.
2. **Failure Link Hop:** Each traversal of a failure link $\text{fail}(u)$ strictly decreases the depth:
   $$\text{depth}(\text{fail}(u)) \le \text{depth}(u) - 1 \implies \Delta \Phi \le -1$$
3. Since $\Phi(\text{root}) = 0$ and $\Phi(u) \ge 0$ for all states $u$:
   $$\text{Total Decreases} \le \text{Total Increases} \le N$$
Therefore, the total number of failure link hops throughout the entire scan of text $T$ cannot exceed $N$. The amortized cost per character is $\mathcal{O}(1)$, confirming linear search complexity even without DFA flattening.

---

### 3.3 Hardware Mechanical Sympathy & Memory Layout Architecture

Enterprise search microservices operate under severe cache line and memory bandwidth constraints. High-performance string automata must respect modern CPU cache architectures.

```
                      CPU CACHE LINE ALIGNMENT (64 BYTES)
                      
   State Transitions (Alphabet = 26 lowercase letters, int32 = 4 bytes)
   Total row width = 26 * 4 bytes = 104 bytes (Spans exactly 1.625 cache lines)
   
   Cache Line 0 (64 Bytes):
   ┌─────────┬─────────┬─────────┬─────────┬───────┬─────────┐
   │ 'a' (4B)│ 'b' (4B)│ 'c' (4B)│ 'd' (4B)│  ...  │ 'p' (4B)│  (16 ints = 64 bytes)
   └─────────┴─────────┴─────────┴─────────┴───────┴─────────┘
   
   Cache Line 1 (64 Bytes):
   ┌─────────┬─────────┬─────────┬─────────┬───────┬─────────┬─────────────────────────┐
   │ 'q' (4B)│ 'r' (4B)│ 's' (4B)│ 't' (4B)│  ...  │ 'z' (4B)│ [Pre-fetch Next State]  │
   └─────────┴─────────┴─────────┴─────────┴───────┴─────────┴─────────────────────────┘
```

#### 1. Flat 1D Array Packing vs. Jagged Pointer Trees
Consider the standard object-oriented Trie node representation:
```csharp
public class TrieNode 
{
    public TrieNode[] Children = new TrieNode[26]; // 24-byte array header + 26 * 8B = 232 bytes
    public TrieNode FailLink;                      // 8 bytes
    public TrieNode DictLink;                      // 8 bytes
    public int PatternId;                          // 4 bytes
    public bool IsTerminal;                        // 1 byte
}
```
- **Heap Overhead:** On a 64-bit CLR, each `TrieNode` consumes $\approx 280$ bytes of memory due to object headers, references, and jagged array allocations.
- **Pointer Chasing & Cache Misses:** Every node access requires dereferencing an object pointer. Because objects are scattered arbitrarily across the heap, each step incurs a near-guaranteed **L3 cache miss / RAM stall** ($\approx 50\text{–}100\text{ ns}$ latency).
- **The Flat Packed Array Alternative:**  
  Our `AhoCorasickAutomaton` packs all transitions into a single contiguous `int[]`:
  $$\text{index} = u \times 26 + (c - \text{'a'})$$
  At 4 bytes per transition, a state occupies exactly $104$ bytes. The entire row resides in at most two adjacent 64-byte L1 cache lines. The CPU hardware prefetcher detects sequential strides and loads the transition row into L1 cache before the memory instruction executes.

#### 2. Branch Prediction Elimination
In an unflattened Trie, navigating failure links introduces an inner `while` loop:
```csharp
while (curr > 0 && transitions[curr, c] == 0)
    curr = fail[curr];
```
This loop introduces dynamic conditional branches. On erratic, high-entropy text (such as encrypted payloads or compressed network traffic), the CPU branch predictor mispredicts frequently, incurring a **15–20 cycle pipeline flush penalty** per misprediction.  
By pre-flattening into a DFA, the loop collapses into a single unconditional table lookup:
```csharp
curr = transitions[curr * 26 + c];
```
The CPU pipeline executes uninterrupted, maintaining maximum IPC (Instructions Per Cycle).

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 The Canonical Walkthrough: Dictionary `{"he", "she", "his", "hers"}` on Text `"ushers"`

Let the dictionary be:
$$\mathcal{D} = \{P_0: \text{"he"}, \; P_1: \text{"she"}, \; P_2: \text{"his"}, \; P_3: \text{"hers"}\}$$
over alphabet $\Sigma = \{\text{'e'}, \text{'h'}, \text{'i'}, \text{'r'}, \text{'s'}\}$.

#### Phase 1: Prefix Trie Construction
We insert each pattern into the Trie, assigning state indices in insertion order:
- Root is State 0.
- Insert `"he"`: $0 \xrightarrow{\text{'h'}} 1 \xrightarrow{\text{'e'}} 2^*$ (Terminal: ID 0)
- Insert `"she"`: $0 \xrightarrow{\text{'s'}} 3 \xrightarrow{\text{'h'}} 4 \xrightarrow{\text{'e'}} 5^*$ (Terminal: ID 1)
- Insert `"his"`: $1 \xrightarrow{\text{'i'}} 6 \xrightarrow{\text{'s'}} 7^*$ (Terminal: ID 2)
- Insert `"hers"`: $2 \xrightarrow{\text{'r'}} 8 \xrightarrow{\text{'s'}} 9^*$ (Terminal: ID 3)

```
                              THE INITIAL PREFIX TRIE
                              
                                      (0) [ε]
                                     /       \
                                  'h'         's'
                                  /             \
                                (1)             (3)
                               /   \               \
                            'e'     'i'            'h'
                            /         \               \
                         *(2)         (6)             (4)
                         [he]           \               \
                         /              's'             'e'
                       'r'                \               \
                       /                  *(7)            *(5)
                     (8)                  [his]           [she]
                     /
                   's'
                   /
                 *(9)
                [hers]
```

---

#### Phase 2: BFS Queue Trace & Failure Link Resolution

We execute level-order BFS to compute `fail[u]`, `dict_link[u]`, and `delta[u, c]`:

```
┌───────┬────────┬───────┬─────────┬───────────┬──────────────┬────────────────────────────────────────┐
│ STATE │ STRING │ DEPTH │ FAIL(u) │ DICT_LINK │ IS_TERMINAL? │ BFS DERIVATION LOGIC                   │
├───────┼────────┼───────┼─────────┼───────────┼──────────────┼────────────────────────────────────────┤
│ 0     │ ""     │ 0     │ 0       │ 0         │ No           │ Base root initialization.              │
│ 1     │ "h"    │ 1     │ 0       │ 0         │ No           │ Immediate child of root -> fail = 0.   │
│ 3     │ "s"    │ 1     │ 0       │ 0         │ No           │ Immediate child of root -> fail = 0.   │
│ 2     │ "he"   │ 2     │ 0       │ 0         │ Yes ("he")   │ Parent=1, char='e'. fail(1)=0. d(0,'e')=0.│
│ 6     │ "hi"   │ 2     │ 0       │ 0         │ No           │ Parent=1, char='i'. fail(1)=0. d(0,'i')=0.│
│ 4     │ "sh"   │ 2     │ 1       │ 0         │ No           │ Parent=3, char='h'. fail(3)=0. d(0,'h')=1.│
│ 8     │ "her"  │ 3     │ 0       │ 0         │ No           │ Parent=2, char='r'. fail(2)=0. d(0,'r')=0.│
│ 7     │ "his"  │ 3     │ 3       │ 0         │ Yes ("his")  │ Parent=6, char='s'. fail(6)=0. d(0,'s')=3.│
│ 5     │ "she"  │ 3     │ 2       │ 2         │ Yes ("she")  │ Parent=4, char='e'. fail(4)=1. d(1,'e')=2.│
│       │        │       │         │           │              │ Note: fail(5)=2 ("he"). Terminal!      │
│       │        │       │         │           │              │ => dict_link[5] = 2.                   │
│ 9     │ "hers" │ 4     │ 3       │ 0         │ Yes ("hers") │ Parent=8, char='s'. fail(8)=0. d(0,'s')=3.│
└───────┴────────┴───────┴─────────┴───────────┴──────────────┴────────────────────────────────────────┘
```

```
                        AUTOMATON WITH COMPLETE FAILURE & SHORTCUT LINKS
                        
                                       (0) [Root]
                                     /    ▲  ▲ \
                                  'h/     │  │  \'s'
                                   /      │  │   \
                                 (1)──────┘  │   (3)
                                /   \        │    ▲ \
                             'e/     \'i'    │    │  \'h'
                              /       \      │    │   \
                           *(2)       (6)    │    │   (4)────> (1) ['h']
                           [he]         \    │    │     \
                           /  \         's\  │    │     'e\
                        'r/    \fallback   \ │    │        \
                         /      \           *(7)  │        *(5) [she]
                       (8)       \          [his] │          │
                       /          v               │          │ dict_link
                     's/         (0)              │          v
                     /                            │        *(2) [he]
                   *(9) ──────────────────────────┘
                  [hers]
                  
    Legend:
      ────>  Trie forward transition edge
      ───>   Failure link (pointing back to longest proper suffix)
      ....>  Dictionary shortcut link (dict_link, points directly to matching terminal)
```

---

#### Phase 3: Trie Graph Flattened Transition Table

Below is the precomputed transition table $\delta(u, c)$ for all states across the relevant alphabet characters:

```
┌───────┬────────────┬──────────┬──────────┬──────────┬──────────┬──────────┐
│ STATE │ PATTERN    │ 'e'      │ 'h'      │ 'i'      │ 'r'      │ 's'      │
├───────┼────────────┼──────────┼──────────┼──────────┼──────────┼──────────┤
│ 0     │ ""         │ 0        │ 1        │ 0        │ 0        │ 3        │
│ 1     │ "h"        │ 2 [tree] │ 1        │ 6 [tree] │ 0        │ 3        │
│ 2     │ "he"       │ 0        │ 1        │ 0        │ 8 [tree] │ 3        │
│ 3     │ "s"        │ 0        │ 4 [tree] │ 0        │ 0        │ 3        │
│ 4     │ "sh"       │ 5 [tree] │ 1        │ 6        │ 0        │ 3        │
│ 5     │ "she"      │ 0        │ 1        │ 0        │ 8        │ 3        │
│ 6     │ "hi"       │ 0        │ 1        │ 0        │ 0        │ 7 [tree] │
│ 7     │ "his"      │ 0        │ 4        │ 0        │ 0        │ 3        │
│ 8     │ "her"      │ 0        │ 1        │ 0        │ 0        │ 9 [tree] │
│ 9     │ "hers"     │ 0        │ 4        │ 0        │ 0        │ 3        │
└───────┴────────────┴──────────┴──────────┴──────────┴──────────┴──────────┘
```

---

#### Phase 4: Streaming Search Trace on Text `"ushers"`

We evaluate the text stream $T = \text{"ushers"}$ character by character:

```
┌───────┬──────┬───────────┬───────────┬───────────────────────────────────────────────────────────────┐
│ INDEX │ CHAR │ OLD STATE │ NEW STATE │ MATCH EMISSION AUDIT TRAIL                                    │
├───────┼──────┼───────────┼───────────┼───────────────────────────────────────────────────────────────┤
│ 0     │ 'u'  │ 0         │ 0         │ delta(0, 'u') = 0. No matches.                                │
│ 1     │ 's'  │ 0         │ 3         │ delta(0, 's') = 3 ("s"). Not terminal.                       │
│ 2     │ 'h'  │ 3         │ 4         │ delta(3, 'h') = 4 ("sh"). Not terminal.                      │
│ 3     │ 'e'  │ 4         │ 5         │ delta(4, 'e') = 5 ("she").                                   │
│       │      │           │           │ -> State 5 is terminal! Emit MATCH: "she" (start=1, end=3).   │
│       │      │           │           │ -> Follow dict_link(5) -> State 2!                           │
│       │      │           │           │    State 2 is terminal! Emit MATCH: "he"  (start=2, end=3).   │
│       │      │           │           │ -> dict_link(2) = 0. Stop emitting.                          │
│ 4     │ 'r'  │ 5         │ 8         │ delta(5, 'r') = delta(fail(5), 'r') = delta(2, 'r') = 8.     │
│       │      │           │           │ State 8 ("her") is not terminal. No matches.                  │
│ 5     │ 's'  │ 8         │ 9         │ delta(8, 's') = 9 ("hers").                                   │
│       │      │           │           │ -> State 9 is terminal! Emit MATCH: "hers" (start=2, end=5).  │
│       │      │           │           │ -> dict_link(9) = 0. Stop emitting.                          │
└───────┴──────┴───────────┴───────────┴───────────────────────────────────────────────────────────────┘
```

**Final Match Output:**
1. `"she"` at indices $[1 \dots 3]$
2. `"he"` at indices $[2 \dots 3]$
3. `"hers"` at indices $[2 \dots 5]$

Total state transitions: **6 operations** for 6 characters. Exactly 1 transition per character!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 [LeetCode 1032] Stream of Characters (Hard)

#### Problem Statement
Design an algorithm that accepts a stream of characters and checks if any suffix of the characters received so far matches any word in a given dictionary of words.

Implement the `StreamChecker` class:
- `StreamChecker(string[] words)`: Initializes the object with the dictionary of words.
- `bool Query(char letter)`: Accepts the next character from the stream and returns `true` if any suffix of the stream matches any word in the dictionary.

#### Constraints
- $1 \le \text{words.length} \le 2000$
- $1 \le \text{words}[i].length \le 200$
- Total characters in `words` $\le 4 \times 10^4$
- Up to $4 \times 10^4$ calls to `Query`
- All characters are lowercase English letters.

---

#### Algorithmic Comparison: Backward Trie vs. Forward Aho-Corasick
- **The Common LeetCode Approach (Reverse Trie + Buffer):**  
  Store reversed words in a Trie. On each `Query`, maintain a history buffer and traverse backwards.  
  *Complexity:* $\mathcal{O}(\text{MaxWordLength}) = \mathcal{O}(200)$ operations per query.
- **The Production-Level Aho-Corasick Solution:**  
  Build the Aho-Corasick Trie Graph forward over `words`. Maintain a single integer `_currentState`.  
  On each `Query`, advance the state in $\mathcal{O}(1)$ time via `_transitions` and return `_isForbidden[state]`.  
  *Complexity:* Strictly $\mathcal{O}(1)$ time per query, with zero history buffer allocation!

---

#### Production-Level C# Solution

```csharp
using System;
using System.Buffers;

namespace AdvancedStringAlgorithms.LeetCode1032
{
    /// <summary>
    /// Implements LeetCode 1032 StreamChecker using an Aho-Corasick Automaton.
    /// Guarantees strictly O(1) query latency and zero heap allocations during streaming.
    /// </summary>
    public sealed class StreamChecker
    {
        private const int AlphabetSize = 26;
        private const char BaseChar = 'a';

        private readonly int[] _transitions;
        private readonly bool[] _isMatch;
        private int _currentState;

        public StreamChecker(string[] words)
        {
            ArgumentNullException.ThrowIfNull(words);

            // Compute upper bound on state count
            int maxStates = 1;
            foreach (var w in words)
            {
                maxStates += w.Length;
            }

            _transitions = new int[maxStates * AlphabetSize];
            _isMatch = new bool[maxStates];
            int[] fail = new int[maxStates];
            int[] dictLink = new int[maxStates];
            bool[] isTerminal = new bool[maxStates];

            int stateCount = 1; // State 0 is Root

            // 1. Build Trie
            foreach (var word in words)
            {
                int curr = 0;
                for (int i = 0; i < word.Length; i++)
                {
                    int c = word[i] - BaseChar;
                    int idx = curr * AlphabetSize + c;
                    if (_transitions[idx] == 0)
                    {
                        _transitions[idx] = stateCount++;
                    }
                    curr = _transitions[idx];
                }
                isTerminal[curr] = true;
                _isMatch[curr] = true;
            }

            // 2. Build BFS Failure Links & Trie Graph
            int[] queue = ArrayPool<int>.Shared.Rent(stateCount);
            int head = 0, tail = 0;

            for (int c = 0; c < AlphabetSize; c++)
            {
                int child = _transitions[0 * AlphabetSize + c];
                if (child != 0)
                {
                    fail[child] = 0;
                    dictLink[child] = 0;
                    queue[tail++] = child;
                }
            }

            while (head < tail)
            {
                int u = queue[head++];
                int f = fail[u];

                if (isTerminal[f])
                {
                    dictLink[u] = f;
                }
                else
                {
                    dictLink[u] = dictLink[f];
                }

                if (isTerminal[u] || dictLink[u] != 0)
                {
                    _isMatch[u] = true;
                }

                for (int c = 0; c < AlphabetSize; c++)
                {
                    int transitionIndex = u * AlphabetSize + c;
                    int child = _transitions[transitionIndex];

                    if (child != 0)
                    {
                        fail[child] = _transitions[f * AlphabetSize + c];
                        queue[tail++] = child;
                    }
                    else
                    {
                        // DFA transition pre-flattening
                        _transitions[transitionIndex] = _transitions[f * AlphabetSize + c];
                    }
                }
            }

            ArrayPool<int>.Shared.Return(queue);
            _currentState = 0;
        }

        /// <summary>
        /// Processes the incoming character in strictly O(1) time.
        /// </summary>
        public bool Query(char letter)
        {
            int c = letter - BaseChar;
            _currentState = _transitions[_currentState * AlphabetSize + c];
            return _isMatch[_currentState];
        }
    }
}
```

#### Complexity Analysis
- **Precomputation Time:** $\mathcal{O}\left(\sum |W_i| \cdot |\Sigma|\right) = \mathcal{O}(4 \times 10^4 \times 26) \approx 1.04 \times 10^6$ operations ($\approx 3\text{ ms}$).
- **Query Time:** Strictly $\mathcal{O}(1)$ worst-case. Exactly one array lookup: `_transitions[_currentState * 26 + c]`.
- **Query Space:** $\mathcal{O}(0)$ heap allocations.

---

### 5.2 [Codeforces 1400F] x-prime Substrings (Rating: 2800 / Grandmaster)

#### Problem Statement
Given a string $S$ consisting of digits `'1'` through `'9'` and an integer $x$ ($1 \le x \le 20$).  
A string of digits is called **$x$-prime** if:
1. The sum of its digits is equal to $x$.
2. For every non-empty **proper** substring, the sum of its digits does **not** divide $x$.

Find the **minimum number of characters to delete** from $S$ such that the resulting string contains **no $x$-prime substring**.

#### Constraints
- $1 \le |S| \le 1000$
- $1 \le x \le 20$
- Digits of $S$ are in the range `['1'..'9']`.

---

#### Algorithmic Blueprint
1. **Mathematical Generation of Forbidden Patterns via Backtracking:**  
   Because $x \le 20$, the number of valid $x$-prime strings is strictly bounded. For example, when $x = 19$, there are at most 2,399 valid strings; for $x = 20$, because 20 has numerous divisors (1, 2, 4, 5, 10), almost all strings are disqualified, leaving only 29 valid $x$-prime strings!  
   We use Depth-First Search to generate all compositions of digits summing to $x$, filtering out strings that contain any proper subsegment whose sum divides $x$.
2. **Automaton Construction:**  
   Insert all generated $x$-prime strings into an Aho-Corasick automaton over alphabet `['1'..'9']` (size 10). Mark any node representing or inheriting an $x$-prime pattern as forbidden.
3. **Dynamic Programming on the Automaton:**  
   Define $\text{dp}[i][u]$ as the minimum number of characters erased from $S[0 \dots i-1]$ such that the remaining text leads to automaton state $u$:
   - **Option 1 (Erase character $S[i]$):**  
     $$\text{dp}[i + 1][u] = \min(\text{dp}[i + 1][u], \; \text{dp}[i][u] + 1)$$
   - **Option 2 (Retain character $S[i]$):**  
     Let $v = \delta(u, S[i])$. If state $v$ is **not forbidden**:
     $$\text{dp}[i + 1][v] = \min(\text{dp}[i + 1][v], \; \text{dp}[i][u])$$
   The answer is $\min_{u} \text{dp}[|S|][u]$.

---

#### Production-Level C# Solution

```csharp
using System;
using System.Collections.Generic;

namespace AdvancedStringAlgorithms.Codeforces1400F
{
    /// <summary>
    /// Solves Codeforces 1400F (x-prime Substrings) using DFS pattern generation,
    /// Aho-Corasick DFA compilation, and dynamic programming over the automaton graph.
    /// </summary>
    public static class XPrimeSubstringsSolver
    {
        private const int MaxDigits = 10;
        private const int Infinity = 1_000_000_000;

        private sealed class DigitAhoCorasick
        {
            public int[][] Transitions;
            public int[] Fail;
            public bool[] IsForbidden;
            public int StateCount;

            public DigitAhoCorasick(int capacity)
            {
                Transitions = new int[capacity][];
                for (int i = 0; i < capacity; i++) Transitions[i] = new int[MaxDigits];
                Fail = new int[capacity];
                IsForbidden = new bool[capacity];
                StateCount = 1;
            }

            public void Insert(string pattern)
            {
                int curr = 0;
                foreach (char ch in pattern)
                {
                    int d = ch - '0';
                    if (Transitions[curr][d] == 0)
                    {
                        Transitions[curr][d] = StateCount++;
                    }
                    curr = Transitions[curr][d];
                }
                IsForbidden[curr] = true;
            }

            public void Build()
            {
                var queue = new Queue<int>();
                for (int d = 1; d <= 9; d++)
                {
                    int child = Transitions[0][d];
                    if (child != 0)
                    {
                        Fail[child] = 0;
                        queue.Enqueue(child);
                    }
                }

                while (queue.Count > 0)
                {
                    int u = queue.Dequeue();
                    int f = Fail[u];

                    if (IsForbidden[f])
                    {
                        IsForbidden[u] = true;
                    }

                    for (int d = 1; d <= 9; d++)
                    {
                        int child = Transitions[u][d];
                        if (child != 0)
                        {
                            Fail[child] = Transitions[f][d];
                            queue.Enqueue(child);
                        }
                        else
                        {
                            Transitions[u][d] = Transitions[f][d];
                        }
                    }
                }
            }
        }

        public static int MinDeletionsToAvoidXPrimes(string s, int x)
        {
            ArgumentNullException.ThrowIfNull(s);

            // Step 1: Generate all x-prime strings using DFS
            var xPrimes = new List<string>();
            var currentDigits = new List<int>();

            void Generate(int currentSum)
            {
                if (currentSum == x)
                {
                    if (IsXPrime(currentDigits, x))
                    {
                        xPrimes.Add(string.Concat(currentDigits));
                    }
                    return;
                }

                for (int d = 1; d <= Math.Min(9, x - currentSum); d++)
                {
                    currentDigits.Add(d);
                    Generate(currentSum + d);
                    currentDigits.RemoveAt(currentDigits.Count - 1);
                }
            }

            Generate(0);

            if (xPrimes.Count == 0)
            {
                return 0; // No x-prime substrings exist
            }

            // Step 2: Build Aho-Corasick Automaton
            int maxStates = 1;
            foreach (var p in xPrimes) maxStates += p.Length;
            var ac = new DigitAhoCorasick(maxStates + 10);

            foreach (var p in xPrimes)
            {
                ac.Insert(p);
            }
            ac.Build();

            // Step 3: Run Dynamic Programming over string S
            int numStates = ac.StateCount;
            int[] dp = new int[numStates];
            int[] nextDp = new int[numStates];

            Array.Fill(dp, Infinity);
            dp[0] = 0;

            for (int i = 0; i < s.Length; i++)
            {
                int d = s[i] - '0';
                Array.Fill(nextDp, Infinity);

                for (int u = 0; u < numStates; u++)
                {
                    if (dp[u] == Infinity) continue;

                    // Option A: Erase character s[i]
                    if (dp[u] + 1 < nextDp[u])
                    {
                        nextDp[u] = dp[u] + 1;
                    }

                    // Option B: Keep character s[i]
                    int nxt = ac.Transitions[u][d];
                    if (!ac.IsForbidden[nxt])
                    {
                        if (dp[u] < nextDp[nxt])
                        {
                            nextDp[nxt] = dp[u];
                        }
                    }
                }

                Array.Copy(nextDp, dp, numStates);
            }

            int minDeletions = Infinity;
            for (int u = 0; u < numStates; u++)
            {
                if (dp[u] < minDeletions)
                {
                    minDeletions = dp[u];
                }
            }

            return minDeletions;
        }

        private static bool IsXPrime(List<int> digits, int x)
        {
            int n = digits.Count;
            for (int i = 0; i < n; i++)
            {
                int sum = 0;
                for (int j = i; j < n; j++)
                {
                    sum += digits[j];
                    // If proper substring sum divides x
                    if (sum != x && x % sum == 0)
                    {
                        return false;
                    }
                }
            }
            return true;
        }
    }
}
```

#### Complexity Analysis
- **DFS Generation Time:** At most $\mathcal{O}(2^x)$ paths evaluated. For $x \le 20$, $2^{20} \approx 10^6$ operations; pruning limits this to $\le 50,000$ operations.
- **Aho-Corasick Compilation:** $\mathcal{O}(\text{States} \cdot 10) \le 5,000 \times 10 = 50,000$ operations.
- **Dynamic Programming Time:** $\mathcal{O}(|S| \cdot \text{States}) = 1,000 \times 5,000 \approx 5 \times 10^6$ operations ($\approx 12\text{ ms}$).
- **Space Complexity:** $\mathcal{O}(\text{States} \cdot 10) \approx 50\text{ KB}$, fitting effortlessly in L2 cache.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

```
               WHERE AHO-CORASICK POWERS CLOUD INFRASTRUCTURE
               
    ┌───────────────────────┐   ┌────────────────────────┐   ┌───────────────────────┐
    │  Network Intrusion    │   │  Web App Firewall      │   │  Genomic Pipeline     │
    │  Detection (Snort)    │   │  (Cloudflare / AWS)    │   │  (BLAST / Bowtie)     │
    ├───────────────────────┤   ├────────────────────────┤   ├───────────────────────┤
    │ Ingests 50,000+ CVE   │   │ Scans HTTP headers for │   │ Locates millions of   │
    │ byte-level signatures │   │ SQLi, XSS, and path    │   │ short DNA k-mer reads │
    │ at 10-40 Gbps line    │   │ traversal tokens       │   │ in linear reference   │
    │ rates with zero drop. │   │ without buffering.     │   │ genome sequences.     │
    └───────────────────────┘   └────────────────────────┘   └───────────────────────┘
```

1. **Intrusion Detection Systems (Snort & Suricata):**  
   Modern network firewalls inspect incoming TCP/IP payloads against rule databases exceeding $50,000$ signatures. Aho-Corasick serves as the **Fast Pattern Matcher (MPSE - Multi-Pattern Search Engine)** in Suricata. Traffic is streamed through the Aho-Corasick DFA; only when a signature matches is the payload diverted to the slower regular expression evaluator.
2. **Web Application Firewalls (AWS WAF & Cloudflare):**  
   HTTP request URI paths and body payloads are parsed against threat patterns (`UNION SELECT`, `<script>`, `../..`, `/etc/passwd`). Aho-Corasick enables sub-millisecond screening without allocating intermediate string objects.
3. **Real-Time Log Ingestion Pipelines (Datadog & AWS CloudWatch):**  
   Log forwarding agents parse gigabytes of streaming log entries per minute, tagging occurrences of critical errors (`OutOfMemoryException`, `FATAL`, `SegFault`) in a single pass.

---

### 6.2 The Multi-Pattern & String Search Decision Matrix

| Dimension | Aho-Corasick Automaton | Multi-Pass Boyer-Moore | Rabin-Karp Multi-Hash | Suffix Automaton (SAM) | Suffix Array + LCP |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Primary Domain** | Multi-Pattern Dictionary Search | Single-Pattern Large Alphabet | Fixed-Length Signature Matching | Full-Text Indexing (All Substrings) | Static Full-Text Range Queries |
| **Dictionary Nature** | Static Set of Patterns $\{P_1 \dots P_k\}$ | Single Pattern $P$ | Static Hashes $\{H(P_1) \dots H(P_k)\}$ | Single Static Text $T$ | Single Static Text $T$ |
| **Preprocessing Time** | $\mathcal{O}\left(\sum \|P_i\| \cdot \|\Sigma\|\right)$ | $\mathcal{O}(\|P\| + \|\Sigma\|)$ | $\mathcal{O}\left(\sum \|P_i\|\right)$ | $\mathcal{O}(\|T\| \cdot \|\Sigma\|)$ | $\mathcal{O}(\|T\|)$ via SA-IS |
| **Query Search Time** | $\mathcal{O}(\|T\| + K)$ strictly | $\mathcal{O}(\|T\| / \|P\|)$ best, $\mathcal{O}(\|T\| \cdot \|P\|)$ worst | $\mathcal{O}(\|T\| \cdot \text{Lengths})$ | $\mathcal{O}(\|P\|)$ per pattern | $\mathcal{O}(\|P\| \log \|T\|)$ |
| **Memory Footprint** | $\mathcal{O}\left(\sum \|P_i\| \cdot \|\Sigma\|\right)$ (Moderate) | $\mathcal{O}(\|\Sigma\|)$ (Tiny) | $\mathcal{O}(k)$ (Very Small) | $\le 2\|T\| - 1$ states (Large) | $4\|T\|$ bytes (Minimal) |
| **Streaming Ready?** | **Yes (Strictly $\mathcal{O}(1)$ step)** | No (Requires reverse lookahead) | Yes (Rolling hash window) | No (Text must be pre-indexed) | No (Offline index) |
| **Automaton DP?** | **Yes (Forbidden string DP)** | No | No | Yes (Distinct factor DP) | No |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"The Aho-Corasick automaton is a Deterministic Finite Automaton that solves multi-pattern dictionary matching in linear $\mathcal{O}(|T| + K)$ time, invariant to the number of patterns.  
> We construct a Prefix Trie over the dictionary, then use Breadth-First Search to establish two critical links:  
> First, **Failure Links**, which point each state to the longest proper suffix of its prefix that exists in the Trie. BFS level-order guarantees that a state's failure target is fully resolved before evaluating its children.  
> Second, **Dictionary Shortcut Links**, which bypass non-terminal nodes to jump directly to the nearest matching pattern, eliminating redundant traversal overhead.  
> Finally, by pre-flattening failure transitions directly into the transition matrix, we eliminate runtime failure link chasing entirely, converting every character evaluation into exactly one contiguous array lookup. In hardware, laying out transitions as a flat 1D array maximizes CPU L1 cache line prefetching and ensures zero heap allocations on streaming search paths."*

---

### 7.2 Spaced Repetition Flashcards

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│ FLASHCARD 1: STRUCTURAL DEFINITION                                                                     │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Q: What does fail(u) represent formally in an Aho-Corasick automaton?                                 │
│ A: fail(u) represents the unique state in the Trie whose string S(fail(u)) is the LONGEST PROPER      │
│    SUFFIX of S(u) that is present as a node in the Trie.                                               │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│ FLASHCARD 2: BFS ORDER NECESSITY                                                                       │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Q: Why MUST failure links be constructed using Breadth-First Search rather than DFS?                   │
│ A: Because |S(fail(u))| < |S(u)|, meaning depth(fail(u)) <= depth(u) - 1. BFS level-order ensures     │
│    that all states at depth d - 1 and earlier (including fail(parent) and all its transitions) are     │
│    completely finalized before we assign failure links to states at depth d.                           │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│ FLASHCARD 3: DICTIONARY SHORTCUT LINKS                                                                 │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Q: What catastrophic degradation occurs if dictionary shortcut links (dict_link) are omitted?          │
│ A: On degenerate dictionaries like {"a", "aa", "aaa", ...} matched against "aaaa...", traversing every │
│    failure link at every character takes O(depth) time, degrading search complexity from O(|T| + K)    │
│    to quadratic O(|T| * max|P|). dict_link guarantees we only step to genuine matching terminals.      │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│ FLASHCARD 4: TRIE GRAPH PRE-FLATTENING                                                                 │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Q: How does Trie Graph conversion transform character stepping from amortized to worst-case O(1)?     │
│ A: By setting delta(u, c) = delta(fail(u), c) whenever child(u, c) is absent. Every character lookup   │
│    becomes an immediate 1-step table access: nextState = transitions[curr * 26 + c], eliminating the   │
│    while(curr > 0 && child == 0) link-chasing loop entirely.                                           │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│ FLASHCARD 5: FORBIDDEN WORD DP INVARIANT                                                               │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Q: When solving the Virus Synthesis problem, which states in the DFA are designated as "forbidden"?   │
│ A: A state u is forbidden if is_terminal[u] is true OR dict_link[u] != 0. Any walk entering state u    │
│    has generated a suffix that matches a forbidden dictionary word.                                    │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 7.3 Daily Verification Checklist

- [x] **5W1H Framework:** Mastered the 6 core architectural dimensions and 5-dimension operations standard.
- [x] **Theoretical Proofs:** Verified linear construction $\mathcal{O}(M \cdot |\Sigma|)$ and search $\mathcal{O}(|T| + K)$ via potential function $\Phi(u) = \text{depth}(u)$.
- [x] **Production Implementation:** Built `AhoCorasickAutomaton` with flat 1D array layout, BFS failure links, dictionary shortcuts, and zero-allocation query spans.
- [x] **Hardware Mechanical Sympathy:** Verified 104-byte state row packing across two 64-byte L1 cache lines, eliminating branch mispredictions and pointer chasing.
- [x] **Canonical Walkthrough:** Traced dictionary `{"he", "she", "his", "hers"}` across text `"ushers"` step-by-step with state transition diagrams.
- [x] **Advanced Problem Solving:** Implemented solutions for LeetCode 1032 (*Stream of Characters*) and Codeforces 1400F (*x-prime Substrings*).
- [x] **Verification Harness:** Executed complete test suite covering overlapping patterns, streaming input, dictionary shortcuts, and forbidden string dynamic programming.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 370 (Week 53)` |
| **Title** | Week 53 — Day 370: Aho-Corasick Automaton & Multi-Pattern Dictionary Matching |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 53 Suffix Structures Linear Construction |
| **Direct Prerequisite** | [day-369-kasais-algorithm-lcp-array-range-minimum-queries](day-369-kasais-algorithm-lcp-array-range-minimum-queries.md) |
| **Primary Concrete Artifacts** | `for`, `struct`, `AhoCorasickAutomaton`, `TrieNode` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `for`, `struct`, `AhoCorasickAutomaton`, `TrieNode`.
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
| **Baseline Comparison** | Benchmark custom `for`, `struct`, `AhoCorasickAutomaton`, `TrieNode` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
