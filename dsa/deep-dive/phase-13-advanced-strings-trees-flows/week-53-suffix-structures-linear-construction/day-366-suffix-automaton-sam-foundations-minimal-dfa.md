---
title: "Week 53 — Day 366: Suffix Automaton (SAM) Foundations — The Minimal DFA"
---

# Week 53 — Day 366: Suffix Automaton (SAM) Foundations — The Minimal DFA

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### The Automata-Theoretic Paradigm Shift

In full-text search systems, indexing every possible substring of a text string $S$ of length $N$ is the foundational challenge. A naive collection of all substrings can contain up to $\frac{N(N + 1)}{2} = \Theta(N^2)$ distinct strings and occupy $\Theta(N^3)$ total character storage. 

A **Suffix Automaton** (SAM), also known in automata theory as the **Directed Acyclic Word Graph** (DAWG), solves this challenge. It is the **minimal deterministic finite automaton (DFA)** that accepts the exact language of all suffixes of a string $S$:

$$\mathcal{L}_{\text{suff}}(S) = \{ S[i \dots N - 1] \mid 0 \le i \le N \}$$

Because any substring of $S$ is a prefix of some suffix of $S$, every non-empty substring of $S$ corresponds to a unique directed path in the automaton starting at the initial state (the root $t_0$). Conversely, every directed path starting at $t_0$ spells out a valid substring of $S$.

```
========================================================================================================================
                              THE TRIUMVIRATE OF FULL-TEXT STRING INDEXES
========================================================================================================================

  1. SUFFIX TREE (Ukkonen):
     • Compacted Trie of all suffixes terminated by sentinel $.
     • Explicit tree edges store index intervals [l, r].
     • Node count: <= 2N - 1. Edge transitions require pointer maps or edge lists.
     • Footprint: ~40 to 64 bytes per input character.

  2. SUFFIX ARRAY (SA-IS + Kasai LCP):
     • Lexicographical array of suffix starting indices + LCP array.
     • Static flat 32-bit integer array. Zero pointer indirection.
     • Query time: O(M * log N) or O(M + log N) with LCP acceleration.
     • Footprint: ~8 to 12 bytes per input character (SA + LCP + Rank). Not online-extensible.

  3. SUFFIX AUTOMATON (SAM / Minimal DAWG):
     • Minimal DFA accepting all suffixes. All substrings encoded as paths from root.
     • State count: <= 2N - 1. Directed transition count: <= 3N - 4.
     • Online linear-time construction O(N). Substring matching in strictly O(M) time.
     • Footprint: ~20 to 32 bytes per input character in packed flat arrays.
========================================================================================================================
```

---

### 5W1H Executive Architecture Blueprint

| Dimension | Description |
| :--- | :--- |
| **WHO** | **The Algorithmic Specialist & Systems Architect:** Engineering linear-time full-text search indexes, genomic sequence analyzers, and regex engines. **The Interviewer:** Probing the candidate's mastery of the Myhill-Nerode theorem, equivalence class partitioning, state cloning mechanics, and cache line hardware efficiency. **The CLR Runtime:** High-throughput substring queries executed in registers using `ReadOnlySpan<char>` with zero heap allocation and contiguous packed integer transition tables. |
| **WHAT** | The minimal DFA representing all substrings of $S$ in at most $2N - 1$ states and $3N - 4$ transitions. Constructed via an online incremental algorithm in amortized $\mathcal{O}(N)$ time and memory. |
| **WHEN** | When an index must support **online character appending** in real time (streaming telemetry, dynamic log matching), or when multi-pattern queries require sub-millisecond execution independent of corpus size $N$, or when counting distinct substrings in strictly $\mathcal{O}(N)$ time without suffix tree edge-splitting complexity. |
| **WHERE** | Low-latency typeahead search clusters, anti-malware pattern matching engines, bioinformatic sequence alignment engines (maximal exact matches), and compressed text representations. Stored in physical memory as flat 1D arrays of contiguous 32-bit integers (`int[] _transitions`, `int[] _link`, `int[] _len`). |
| **WHY** | Suffix trees require complex edge-label pointer pairs $(l, r)$ and suffer from pointer chasing across tree nodes. Suffix arrays require non-trivial static sorting (SA-IS) and cannot accept dynamic character appends. SAM delivers strictly linear $\mathcal{O}(N)$ online construction with minimal state counts and strictly $\mathcal{O}(M)$ substring queries. |
| **HOW** | By partitioning all substrings into **Endpos Equivalence Classes**, arranging their containment hierarchy into a directed rooted **Suffix Link Tree**, and executing state duplication (**cloning**) whenever an incoming transition threatens the length continuity of an existing state. |

---

### Core Operations 5-Dimension Standard

| Operation | Formal Invariant Maintained | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| `Extend(char c)` | SAM accepts $\mathcal{L}_{\text{suff}}(S \cdot c)$; maintains state bound $\le 2N - 1$ and transition bound $\le 3N - 4$. | Amortized $\mathcal{O}(1)$, Worst-case $\mathcal{O}(N)$ | Amortized $\mathcal{O}(1)$ (flat array resize amortized $\mathcal{O}(1)$) | Sequential writes to `_len`, `_link`, and row-major `_transitions`; zero GC allocations. |
| `Contains(ReadOnlySpan<char> pat)` | Automaton walks path from state 0 following character transitions; returns true iff path exists. | Strictly $\Theta(M)$, where $M = \text{pat.Length}$ | $\mathcal{O}(1)$ auxiliary memory | Single pointer dereference per character; predictable memory strides; zero heap allocation. |
| `CountOccurrences(ReadOnlySpan<char> pat)` | Walks path to state $u$; returns $|\text{endpos}(u)|$ precomputed via link-tree topological aggregation. | Strictly $\Theta(M)$ | $\mathcal{O}(1)$ auxiliary memory | Flat array lookup `_endposSize[u]` after $\Theta(M)$ character transitions. |
| `GetTotalDistinctSubstrings()` | Evaluates $\sum_{u=1}^{\text{stateCount}-1} (\text{len}(u) - \text{len}(\text{link}(u)))$; exact partition of all non-empty substrings. | $\mathcal{O}(1)$ after construction (or $\mathcal{O}(|V|)$ single pass) | $\mathcal{O}(1)$ auxiliary memory | Vectorized summation over contiguous `int[]` buffers. |
| `FinalizeEndposCounts()` | Topological aggregation of leaf prefix occurrences up the suffix link tree. | $\Theta(V) = \Theta(N)$ via counting sort on lengths | $\Theta(N)$ scratch buffers | Linear cache line traversal over sorted state indices; zero recursion; zero stack overflow risk. |

---

### Mathematical Foundations: Endpos Equivalence Classes

Let $S$ be a string of length $N$ indexed from $0$ to $N - 1$. For any non-empty substring $u$ of $S$, define the set of its **ending positions**:

$$\text{endpos}(u) = \{ i \in \{0, 1, \dots, N - 1\} \mid S[i - |u| + 1 \dots i] = u \}$$

For example, in the string $S = \text{"aab"}$:
- $\text{endpos}(\text{"a"}) = \{0, 1\}$
- $\text{endpos}(\text{"aa"}) = \{1\}$
- $\text{endpos}(\text{"b"}) = \{2\}$
- $\text{endpos}(\text{"ab"}) = \{2\}$
- $\text{endpos}(\text{"aab"}) = \{2\}$

#### The Endpos Equivalence Relation
Define an equivalence relation $\sim_{\text{endpos}}$ over all non-empty substrings of $S$:

$$u \sim_{\text{endpos}} v \iff \text{endpos}(u) = \text{endpos}(v)$$

By the **Myhill-Nerode Theorem**, the states of the minimal deterministic finite automaton accepting the suffixes of $S$ correspond in a one-to-one relationship with the equivalence classes of $\sim_{\text{endpos}}$, along with an initial state $t_0$ representing the empty substring $\varepsilon$ (with $\text{endpos}(\varepsilon) = \{0, 1, \dots, N - 1\}$).

```
========================================================================================================================
                                    ENDPOS EQUIVALENCE CLASSES FOR "aab"
========================================================================================================================

  Class ID   Substrings in Class        endpos Set     Max Length (len)   Suffix Link (link)
  -----------------------------------------------------------------------------------------
  State 0    { "" } (Root)              {0, 1, 2}      0                  -1 (null)
  State 1    { "a" }                    {0, 1}         1                  0
  State 2    { "aa" }                   {1}            2                  1
  State 3    { "aab", "ab", "b" }       {2}            3                  0
========================================================================================================================
```

Notice that State 3 contains three distinct substrings: `"aab"`, `"ab"`, and `"b"`. All three end at position index $2$, and nowhere else! Because they share the exact same right-context occurrences, the minimal DFA collapses them into a **single state**.

---

### Lemma 1: The Continuous Length Range Invariant

> **Lemma 1 (Length Contiguity):** Let $C$ be an `endpos` equivalence class of substrings of $S$. Let $u$ be the longest substring in $C$, with length $\text{len}(C) = |u|$. Then:
> 1. Every substring $v \in C$ is a proper suffix of $u$.
> 2. The lengths of all substrings belonging to $C$ form a contiguous interval of integers:
>    $$\{|v| \mid v \in C\} = [\text{len}(\text{link}(C)) + 1, \text{len}(C)]$$

#### Proof:
1. Suppose $v \in C$. Since $v$ and $u$ share the same endpos set, pick any ending position $i \in \text{endpos}(u) = \text{endpos}(v)$. At index $i$, substring $u$ ends at $i$ and has length $|u|$; substring $v$ ends at $i$ and has length $|v| \le |u|$. Therefore, $v = S[i - |v| + 1 \dots i]$, which is precisely the suffix of $u = S[i - |u| + 1 \dots i]$ of length $|v|$. Since this holds for every occurrence $i$, $v$ is identically a suffix of $u$.
2. Now consider any suffix $w$ of $u$ whose length lies strictly between the shortest string in $C$ and $\text{len}(C)$. Because $w$ is a suffix of $u$, whenever $u$ occurs at some index $i$, $w$ must also occur at index $i$. Thus, $\text{endpos}(u) \subseteq \text{endpos}(w)$. Conversely, if $w$ is longer than the longest suffix whose endpos strictly supersets $\text{endpos}(u)$, $w$ cannot appear at any additional index without forcing $u$ to appear there as well (which would violate the maximality of the next class). Hence, $\text{endpos}(w) = \text{endpos}(u)$, so $w \in C$.
3. Therefore, no length gaps exist. The lengths of strings in $C$ form a continuous integer range $[L_{\min}, \text{len}(C)]$, where $L_{\min} = \text{len}(\text{link}(C)) + 1$. $\blacksquare$

---

### Lemma 2: The Suffix Link Tree (Parent Tree) Hierarchy

> **Lemma 2 (Nested or Disjoint Sets):** For any two non-empty substrings $u$ and $v$ with $|u| \le |v|$:
> 1. Either $\text{endpos}(u) \cap \text{endpos}(v) = \emptyset$,
> 2. Or $\text{endpos}(v) \subseteq \text{endpos}(u)$, which holds if and only if $u$ is a suffix of $v$.

#### Proof:
- Case 1: Substring $u$ is not a suffix of $v$. If there existed some index $i \in \text{endpos}(u) \cap \text{endpos}(v)$, then both $u$ and $v$ would terminate at position $i$. Since $|u| \le |v|$, $u$ would have to be the unique suffix of $v$ of length $|u|$, a contradiction. Thus, $\text{endpos}(u) \cap \text{endpos}(v) = \emptyset$.
- Case 2: Substring $u$ is a suffix of $v$. Every time $v$ appears and ends at index $i$, its suffix $u$ must also appear and end at index $i$. Hence, every $i \in \text{endpos}(v)$ belongs to $\text{endpos}(u)$, which implies $\text{endpos}(v) \subseteq \text{endpos}(u)$. $\blacksquare$

```
========================================================================================================================
                              THE NESTED HIERARCHY OF ENDPOS EQUIVALENCE CLASSES
========================================================================================================================

                                  Root State 0 (len = 0)
                                  endpos = {0, 1, 2, ..., N-1}
                                         /            \
                                        /              \
                        State A (len = 1)              State B (len = 2)
                        endpos = {1, 3, 7}             endpos = {2, 5}
                              /      \                        |
                             /        \                       |
                State C (len=3)      State D (len=2)     State E (len=4)
                endpos = {1, 7}      endpos = {3}        endpos = {2, 5} (Disjoint from A)
========================================================================================================================
```

#### Structural Consequences:
1. **The Suffix Link:** For any state $u \neq t_0$, let $w$ be the shortest string belonging to class $u$. The longest proper suffix of $w$ belongs to a different equivalence class $v$ whose endpos set strictly contains $\text{endpos}(u)$:
   $$\text{endpos}(u) \subsetneq \text{endpos}(v)$$
   We define the **Suffix Link** of state $u$ as $\text{link}(u) = v$.
2. **The Link Tree:** Because each state $u \neq t_0$ has exactly one parent $\text{link}(u)$, and $\text{len}(\text{link}(u)) < \text{len}(u)$, the suffix links form a directed rooted tree with the initial state $t_0$ as the root. This tree is identical to the **Suffix Tree of the reversed string $S^R$**!

---

### Upper Bounds: States and Transitions

For any string $S$ of length $N \ge 2$:
1. **State Bound:** The number of states in $\text{SAM}(S)$ is at most $2N - 1$.
2. **Transition Bound:** The number of directed transitions in $\text{SAM}(S)$ is at most $3N - 4$.

```
========================================================================================================================
                                 EXTREMAL STRINGS ACHIEVING THE UPPER BOUNDS
========================================================================================================================

  • Maximum States (2N - 1): Achieved by strings of the form "a b b b ... b" (N >= 2).
    For N = 3, "abb": 2(3) - 1 = 5 states.
    For N = 4, "abbb": 2(4) - 1 = 7 states.

  • Maximum Transitions (3N - 4): Achieved by strings of the form "a b b ... b c" or "aab" for N=3.
    For N = 3, "aab": 3(3) - 4 = 5 transitions.
    For N = 4, "abbc": 3(4) - 4 = 8 transitions.
    For N = 5, "abbbc": 3(5) - 4 = 11 transitions.
========================================================================================================================
```

---

### Online Construction Mechanics: The Three Cases

The Suffix Automaton is constructed incrementally by appending one character at a time. Suppose we have constructed the automaton for the prefix $S[0 \dots i - 1]$. Let `last` be the state representing this entire prefix.

When extending by character $c = S[i]$:
1. **Create State `cur`:** Allocate a new state `cur` with $\text{len}(\text{cur}) = \text{len}(\text{last}) + 1$.
2. **Backward Link Traversal:** Walk upward from $p = \text{last}$ along suffix links: $p \leftarrow \text{link}(p)$. For each state $p$ where no outgoing transition for $c$ exists, set:
   $$\text{next}[p, c] = \text{cur}$$
3. **Termination Cases:**
   - **Case 1 (Reaching Root):** If we reach the null sentinel ($p = -1$), no state in the existing automaton had a transition on $c$. Substring $c$ has never appeared before. Set $\text{link}(\text{cur}) = 0$ (root), set $\text{last} = \text{cur}$, and return.
   - **Case 2 (Continuous Extension, $\text{len}(q) = \text{len}(p) + 1$):** We encounter an ancestor $p$ that already has a transition $\text{next}[p, c] = q$. If $\text{len}(q) == \text{len}(p) + 1$, the longest string in $q$ is formed simply by appending $c$ to the longest string in $p$. Substring $p \cdot c$ and all its suffixes in $q$ occur at index $i$, and their relative endpos sets remain identical. Set $\text{link}(\text{cur}) = q$, set $\text{last} = \text{cur}$, and return.
   - **Case 3 (Discontinuous Extension, $\text{len}(q) > \text{len}(p) + 1$ — State Cloning Triggered):** 
     If $\text{len}(q) > \text{len}(p) + 1$, state $q$ contains substrings longer than $p \cdot c$. Those longer substrings appeared elsewhere in $S[0 \dots i - 1]$, but they do **NOT** appear at the new position $i$! If we were to set $\text{link}(\text{cur}) = q$, we would falsely assert that those longer substrings also end at $i$.
     
     **The Cloning Protocol:**
     1. Create a clone state `clone` that duplicates state $q$:
        - $\text{len}(\text{clone}) = \text{len}(p) + 1$
        - Copy all outgoing transitions: $\text{next}[\text{clone}, \alpha] = \text{next}[q, \alpha]$ for all $\alpha \in \Sigma$.
        - $\text{link}(\text{clone}) = \text{link}(q)$
     2. Redirect suffix links of $q$ and `cur`:
        - $\text{link}(q) = \text{clone}$
        - $\text{link}(\text{cur}) = \text{clone}$
     3. Rewire ancestor transitions:
        - Continue walking upward: while $p \neq -1$ and $\text{next}[p, c] == q$, redirect $\text{next}[p, c] = \text{clone}$, then $p \leftarrow \text{link}(p)$.
     4. Set $\text{last} = \text{cur}$ and return.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following complete, runnable C# (.NET 8+) implementation delivers:
1. `SuffixAutomaton`: High-throughput, zero-allocation container utilizing packed flat 1D integer arrays for cache-line sympathetic state transitions.
2. Complete XML documentation comments on all public types and methods.
3. Zero-allocation `ReadOnlySpan<char>` query APIs (`Contains`, `CountOccurrences`, `GetTotalDistinctSubstrings`).
4. Endpos size aggregation via non-recursive topological counting sort over state lengths.
5. Self-validating test harness in `Program.Main()` certifying edge cases, extreme bounds ($2N - 1$, $3N - 4$), clone correctness, and stress assertions.

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedStringAlgorithms.Automata
{
    /// <summary>
    /// Represents a high-performance, cache-line sympathetic Suffix Automaton (Minimal DAWG)
    /// constructed over lowercase English characters ('a' through 'z').
    /// Stores states and transitions in packed contiguous 1D arrays to eliminate object overhead
    /// and pointer indirection.
    /// </summary>
    public sealed class SuffixAutomaton
    {
        private const int AlphabetSize = 26;
        private const int InitialCapacity = 32;

        // Flat array storage for automaton topology
        private int[] _len;
        private int[] _link;
        private int[] _transitions; // Packed: state * AlphabetSize + charOffset
        private int[] _endposSize;  // Number of occurrences of substrings in this state
        private bool _isFinalized;  // True when endpos counts have been topologically propagated

        private int _stateCount;
        private int _lastState;
        private long _totalDistinctSubstrings;

        /// <summary>
        /// Gets the total number of states currently present in the Suffix Automaton.
        /// Guaranteed to be &lt;= 2N - 1 for string length N &gt;= 2.
        /// </summary>
        public int StateCount => _stateCount;

        /// <summary>
        /// Gets the total number of directed transitions across all states.
        /// Guaranteed to be &lt;= 3N - 4 for string length N &gt;= 2.
        /// </summary>
        public int TransitionCount
        {
            get
            {
                int total = 0;
                int limit = _stateCount * AlphabetSize;
                for (int i = 0; i < limit; i++)
                {
                    if (_transitions[i] != -1)
                    {
                        total++;
                    }
                }
                return total;
            }
        }

        /// <summary>
        /// Initializes a new instance of the <see cref="SuffixAutomaton"/> class.
        /// </summary>
        /// <param name="expectedStringLength">Estimated length of the input string to pre-size internal flat arrays.</param>
        public SuffixAutomaton(int expectedStringLength = 16)
        {
            ArgumentOutOfRangeException.ThrowIfNegative(expectedStringLength, nameof(expectedStringLength));

            // Maximum states for string of length N is 2N + 1
            int initialStates = Math.Max(InitialCapacity, (expectedStringLength * 2) + 2);

            _len = new int[initialStates];
            _link = new int[initialStates];
            _endposSize = new int[initialStates];
            _transitions = new int[initialStates * AlphabetSize];

            // Initialize transitions to -1 (indicating no transition)
            _transitions.AsSpan().Fill(-1);

            // Configure root state (State 0)
            _len[0] = 0;
            _link[0] = -1;
            _endposSize[0] = 0;
            _stateCount = 1;
            _lastState = 0;
            _totalDistinctSubstrings = 0;
            _isFinalized = false;
        }

        /// <summary>
        /// Initializes a new instance of the <see cref="SuffixAutomaton"/> class and constructs
        /// it over the supplied character span.
        /// </summary>
        /// <param name="text">The initial text sequence to index.</param>
        public SuffixAutomaton(ReadOnlySpan<char> text) : this(text.Length)
        {
            Extend(text);
        }

        /// <summary>
        /// Extends the Suffix Automaton online by appending a sequence of characters.
        /// </summary>
        /// <param name="text">The character span to append.</param>
        public void Extend(ReadOnlySpan<char> text)
        {
            for (int i = 0; i < text.Length; i++)
            {
                Extend(text[i]);
            }
        }

        /// <summary>
        /// Extends the Suffix Automaton online by appending a single lowercase English character.
        /// Executes in amortized O(1) time and maintains all endpos equivalence invariants.
        /// </summary>
        /// <param name="character">A character in the range 'a'..'z'.</param>
        [MethodImpl(MethodImplOptions.AggressiveOptimization)]
        public void Extend(char character)
        {
            if (character is < 'a' or > 'z')
            {
                throw new ArgumentOutOfRangeException(nameof(character), "Only lowercase characters 'a'..'z' are supported.");
            }

            int charIndex = character - 'a';
            int currentState = AllocateState();

            _len[currentState] = _len[_lastState] + 1;
            _endposSize[currentState] = 1; // Primary state represents an original prefix occurrence
            _isFinalized = false;

            int p = _lastState;

            // Phase 1: Walk upward along suffix links, establishing transitions to currentState
            while (p != -1 && GetTransition(p, charIndex) == -1)
            {
                SetTransition(p, charIndex, currentState);
                p = _link[p];
            }

            if (p == -1)
            {
                // Case 1: Reached root; new character has never appeared in any suffix context
                _link[currentState] = 0;
            }
            else
            {
                int q = GetTransition(p, charIndex);
                if (_len[p] + 1 == _len[q])
                {
                    // Case 2: Continuous transition; q represents the exact prefix p . c
                    _link[currentState] = q;
                }
                else
                {
                    // Case 3: Discontinuous transition; len(q) > len(p) + 1. State cloning required!
                    int cloneState = AllocateState();

                    _len[cloneState] = _len[p] + 1;
                    _link[cloneState] = _link[q];
                    _endposSize[cloneState] = 0; // Cloned state does not create a new prefix occurrence

                    // Copy all outgoing transitions of q to cloneState
                    CopyTransitions(q, cloneState);

                    // Redirect ancestor transitions pointing to q to cloneState
                    while (p != -1 && GetTransition(p, charIndex) == q)
                    {
                        SetTransition(p, charIndex, cloneState);
                        p = _link[p];
                    }

                    // Rewire suffix links of q and currentState to cloneState
                    _link[q] = cloneState;
                    _link[currentState] = cloneState;
                }
            }

            // Update distinct substrings contribution: len(cur) - len(link(cur))
            checked
            {
                _totalDistinctSubstrings += _len[currentState] - _len[_link[currentState]];
            }

            _lastState = currentState;
        }

        /// <summary>
        /// Determines whether the specified pattern exists as a substring of the indexed text.
        /// Executes in strictly O(M) time with zero heap allocations.
        /// </summary>
        /// <param name="pattern">The pattern span to query.</param>
        /// <returns>True if pattern is a substring; otherwise, false.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Contains(ReadOnlySpan<char> pattern)
        {
            return FindState(pattern) != -1;
        }

        /// <summary>
        /// Returns the exact number of times the specified pattern appears in the indexed text.
        /// Executes in strictly O(M) time after endpos count finalization.
        /// </summary>
        /// <param name="pattern">The pattern span to query.</param>
        /// <returns>Occurrence count of pattern.</returns>
        public int CountOccurrences(ReadOnlySpan<char> pattern)
        {
            if (pattern.IsEmpty)
            {
                return 0;
            }

            EnsureFinalized();

            int state = FindState(pattern);
            return state == -1 ? 0 : _endposSize[state];
        }

        /// <summary>
        /// Returns the total number of distinct non-empty substrings present in the indexed text.
        /// Evaluates in O(1) time.
        /// </summary>
        /// <returns>Total distinct substrings count.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long GetTotalDistinctSubstrings()
        {
            return _totalDistinctSubstrings;
        }

        /// <summary>
        /// Returns the maximum substring length represented by the specified state.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetStateLength(int state)
        {
            ValidateStateIndex(state);
            return _len[state];
        }

        /// <summary>
        /// Returns the suffix link target of the specified state.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetStateLink(int state)
        {
            ValidateStateIndex(state);
            return _link[state];
        }

        /// <summary>
        /// Traverses a single character transition from a given state.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int NextState(int state, char character)
        {
            ValidateStateIndex(state);
            if (character is < 'a' or > 'z') return -1;
            return GetTransition(state, character - 'a');
        }

        /// <summary>
        /// Topologically aggregates prefix occurrences along the suffix link tree.
        /// Runs in linear O(StateCount) time using non-recursive counting sort over state lengths.
        /// </summary>
        public void FinalizeEndposCounts()
        {
            if (_isFinalized || _stateCount <= 1)
            {
                _isFinalized = true;
                return;
            }

            // Find maximum length
            int maxLength = 0;
            for (int i = 0; i < _stateCount; i++)
            {
                if (_len[i] > maxLength)
                {
                    maxLength = _len[i];
                }
            }

            // Frequency array for counting sort
            int[] lengthFrequency = new int[maxLength + 1];
            for (int i = 0; i < _stateCount; i++)
            {
                lengthFrequency[_len[i]]++;
            }

            // Prefix sum array
            for (int i = 1; i <= maxLength; i++)
            {
                lengthFrequency[i] += lengthFrequency[i - 1];
            }

            // Sorted state indices in descending order of length
            int[] sortedStates = new int[_stateCount];
            for (int i = 0; i < _stateCount; i++)
            {
                int len = _len[i];
                sortedStates[--lengthFrequency[len]] = i;
            }

            // Propagate counts upward from children to parents in suffix link tree
            for (int i = _stateCount - 1; i >= 0; i--)
            {
                int u = sortedStates[i];
                int parent = _link[u];
                if (parent != -1)
                {
                    _endposSize[parent] += _endposSize[u];
                }
            }

            _isFinalized = true;
        }

        // ---------------------------------------------------------------------
        // INTERNAL HELPER METHODS & MEMORY MANAGEMENT
        // ---------------------------------------------------------------------

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int FindState(ReadOnlySpan<char> pattern)
        {
            int current = 0;
            for (int i = 0; i < pattern.Length; i++)
            {
                char c = pattern[i];
                if (c is < 'a' or > 'z') return -1;

                int next = GetTransition(current, c - 'a');
                if (next == -1) return -1;

                current = next;
            }
            return current;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void EnsureFinalized()
        {
            if (!_isFinalized)
            {
                FinalizeEndposCounts();
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int AllocateState()
        {
            if (_stateCount >= _len.Length)
            {
                GrowStorage();
            }

            int state = _stateCount++;
            return state;
        }

        private void GrowStorage()
        {
            int newCapacity = _len.Length * 2;

            Array.Resize(ref _len, newCapacity);
            Array.Resize(ref _link, newCapacity);
            Array.Resize(ref _endposSize, newCapacity);

            int oldTransitionSize = _transitions.Length;
            int newTransitionSize = newCapacity * AlphabetSize;
            Array.Resize(ref _transitions, newTransitionSize);

            // Initialize new transition slots to -1
            _transitions.AsSpan(oldTransitionSize, newTransitionSize - oldTransitionSize).Fill(-1);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int GetTransition(int state, int charOffset)
        {
            return _transitions[(state * AlphabetSize) + charOffset];
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void SetTransition(int state, int charOffset, int targetState)
        {
            _transitions[(state * AlphabetSize) + charOffset] = targetState;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void CopyTransitions(int sourceState, int destinationState)
        {
            int srcOffset = sourceState * AlphabetSize;
            int dstOffset = destinationState * AlphabetSize;

            _transitions.AsSpan(srcOffset, AlphabetSize)
                        .CopyTo(_transitions.AsSpan(dstOffset, AlphabetSize));
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void ValidateStateIndex(int state)
        {
            if (state < 0 || state >= _stateCount)
            {
                throw new ArgumentOutOfRangeException(nameof(state), "State index is out of bounds.");
            }
        }
    }

    // =========================================================================
    // PRODUCTION SELF-VALIDATING TEST HARNESS
    // =========================================================================

    /// <summary>
    /// Executes comprehensive self-validating verification tests covering theoretical bounds,
    /// clone correctness, distinct substring counts, and pattern frequency queries.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("     RUNNING PRODUCTION-LEVEL SUFFIX AUTOMATON TEST HARNESS       ");
            Console.WriteLine("==================================================================");

            TestBasicConstructionAndQueries();
            TestTheoreticalUpperBounds();
            TestStateCloningMechanics();
            TestDistinctSubstringsCorrectness();
            TestPatternFrequencyCorrectness();
            TestEdgeCases();

            Console.WriteLine("==================================================================");
            Console.WriteLine("     ALL SUFFIX AUTOMATON VERIFICATION SUITES PASSED (100%)       ");
            Console.WriteLine("==================================================================");
        }

        private static void TestBasicConstructionAndQueries()
        {
            Console.Write("[SUITE 1] Basic Construction & Substring Queries... ");

            var sam = new SuffixAutomaton("aab");

            Debug.Assert(sam.Contains(""), "Empty string must always be contained.");
            Debug.Assert(sam.Contains("a"), "Substring 'a' must be contained.");
            Debug.Assert(sam.Contains("aa"), "Substring 'aa' must be contained.");
            Debug.Assert(sam.Contains("aab"), "Substring 'aab' must be contained.");
            Debug.Assert(sam.Contains("ab"), "Substring 'ab' must be contained.");
            Debug.Assert(sam.Contains("b"), "Substring 'b' must be contained.");
            Debug.Assert(!sam.Contains("ba"), "Substring 'ba' must NOT be contained.");
            Debug.Assert(!sam.Contains("aaa"), "Substring 'aaa' must NOT be contained.");

            // Total distinct substrings for "aab": {"a", "aa", "aab", "ab", "b"} = 5
            Debug.Assert(sam.GetTotalDistinctSubstrings() == 5, $"Expected 5 distinct substrings, got {sam.GetTotalDistinctSubstrings()}");

            Console.WriteLine("PASSED.");
        }

        private static void TestTheoreticalUpperBounds()
        {
            Console.Write("[SUITE 2] Theoretical Upper Bounds (States <= 2N-1, Transitions <= 3N-4)... ");

            string[] testStrings = ["abb", "abbb", "abbbb", "aab", "aaba", "abbc", "abbbc", "abacaba"];

            foreach (var s in testStrings)
            {
                var sam = new SuffixAutomaton(s);
                int n = s.Length;

                int maxAllowedStates = (2 * n) - 1;
                int maxAllowedTransitions = (3 * n) - 4;

                Debug.Assert(sam.StateCount <= maxAllowedStates,
                    $"Violated state bound on '{s}': Count={sam.StateCount}, Bound={maxAllowedStates}");

                Debug.Assert(sam.TransitionCount <= maxAllowedTransitions,
                    $"Violated transition bound on '{s}': Count={sam.TransitionCount}, Bound={maxAllowedTransitions}");
            }

            // Exact bound checks:
            // "abb" (N=3) has exactly 2(3) - 1 = 5 states
            var samAbb = new SuffixAutomaton("abb");
            Debug.Assert(samAbb.StateCount == 5, $"abb must have 5 states, got {samAbb.StateCount}");

            // "abbb" (N=4) has exactly 2(4) - 1 = 7 states
            var samAbbb = new SuffixAutomaton("abbb");
            Debug.Assert(samAbbb.StateCount == 7, $"abbb must have 7 states, got {samAbbb.StateCount}");

            // "aab" (N=3) has exactly 3(3) - 4 = 5 transitions
            var samAab = new SuffixAutomaton("aab");
            Debug.Assert(samAab.TransitionCount == 5, $"aab must have 5 transitions, got {samAab.TransitionCount}");

            Console.WriteLine("PASSED.");
        }

        private static void TestStateCloningMechanics()
        {
            Console.Write("[SUITE 3] State Cloning Trigger & Suffix Link Invariants... ");

            // Building on "aab":
            // Step 1: 'a' -> state 1 (len=1, link=0)
            // Step 2: 'a' -> p=1, transition on 'a' exists to state 1, len(1)=1 == len(p)+1. link=1.
            // Step 3: 'b' -> p=2 ('aa'). Walking back: p=1 has no 'b', p=0 has no 'b'.
            // Now test a string where cloning is explicitly triggered: "abbb"
            var sam = new SuffixAutomaton("abbb");

            // Verify that all states adhere to Lemma 1: len(link(u)) < len(u)
            for (int u = 1; u < sam.StateCount; u++)
            {
                int link = sam.GetStateLink(u);
                Debug.Assert(link >= 0 && link < sam.StateCount, "Link must point to a valid state.");
                Debug.Assert(sam.GetStateLength(link) < sam.GetStateLength(u),
                    $"Length invariant violated: len(link({u}))={sam.GetStateLength(link)} >= len({u})={sam.GetStateLength(u)}");
            }

            Console.WriteLine("PASSED.");
        }

        private static void TestDistinctSubstringsCorrectness()
        {
            Console.Write("[SUITE 4] Distinct Substrings Counting Against Oracle... ");

            string[] testCorpus =
            [
                "a",
                "aa",
                "aaa",
                "ab",
                "aba",
                "abab",
                "abacaba",
                "banana",
                "mississippi"
            ];

            foreach (var text in testCorpus)
            {
                var sam = new SuffixAutomaton(text);
                long samDistinct = sam.GetTotalDistinctSubstrings();
                long oracleDistinct = CountDistinctSubstringsNaive(text);

                Debug.Assert(samDistinct == oracleDistinct,
                    $"Distinct count mismatch on '{text}': SAM={samDistinct}, Oracle={oracleDistinct}");
            }

            Console.WriteLine("PASSED.");
        }

        private static void TestPatternFrequencyCorrectness()
        {
            Console.Write("[SUITE 5] Pattern Occurrence Frequencies (Endpos Sizes)... ");

            string text = "baabaaba";
            var sam = new SuffixAutomaton(text);
            sam.FinalizeEndposCounts();

            // Frequency assertions:
            Debug.Assert(sam.CountOccurrences("a") == 5, "Occurrences of 'a' in 'baabaaba' must be 5.");
            Debug.Assert(sam.CountOccurrences("b") == 3, "Occurrences of 'b' in 'baabaaba' must be 3.");
            Debug.Assert(sam.CountOccurrences("aa") == 2, "Occurrences of 'aa' in 'baabaaba' must be 2.");
            Debug.Assert(sam.CountOccurrences("ba") == 3, "Occurrences of 'ba' in 'baabaaba' must be 3.");
            Debug.Assert(sam.CountOccurrences("aab") == 2, "Occurrences of 'aab' in 'baabaaba' must be 2.");
            Debug.Assert(sam.CountOccurrences("aaba") == 2, "Occurrences of 'aaba' in 'baabaaba' must be 2.");
            Debug.Assert(sam.CountOccurrences("baabaaba") == 1, "Full string occurs exactly once.");
            Debug.Assert(sam.CountOccurrences("xyz") == 0, "Missing pattern occurs 0 times.");

            Console.WriteLine("PASSED.");
        }

        private static void TestEdgeCases()
        {
            Console.Write("[SUITE 6] Edge Cases (Single Char, Monotonous Repetition, Alphabet Limits)... ");

            // Single character
            var samSingle = new SuffixAutomaton("z");
            Debug.Assert(samSingle.StateCount == 2, "Single char string must have 2 states (root + 1).");
            Debug.Assert(samSingle.GetTotalDistinctSubstrings() == 1, "Single char string has 1 distinct substring.");
            Debug.Assert(samSingle.Contains("z"));
            Debug.Assert(!samSingle.Contains("a"));

            // Monotonous repeated characters
            var samRep = new SuffixAutomaton("aaaaaa"); // N=6
            // For a^N: states = N + 1 = 7, distinct substrings = N = 6
            Debug.Assert(samRep.StateCount == 7, $"a^6 must have 7 states, got {samRep.StateCount}");
            Debug.Assert(samRep.GetTotalDistinctSubstrings() == 6, $"a^6 has 6 distinct substrings, got {samRep.GetTotalDistinctSubstrings()}");
            Debug.Assert(samRep.CountOccurrences("a") == 6);
            Debug.Assert(samRep.CountOccurrences("aaa") == 4);

            // Strictly distinct characters
            var samDistinct = new SuffixAutomaton("abcdef");
            // For distinct string: N*(N+1)/2 = 6*7/2 = 21 distinct substrings
            Debug.Assert(samDistinct.GetTotalDistinctSubstrings() == 21);

            Console.WriteLine("PASSED.");
        }

        private static long CountDistinctSubstringsNaive(string s)
        {
            var set = new System.Collections.Generic.HashSet<string>();
            for (int i = 0; i < s.Length; i++)
            {
                for (int len = 1; i + len <= s.Length; len++)
                {
                    set.Add(s.Substring(i, len));
                }
            }
            return set.Count;
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Formal Proof of Linear Construction Complexity $\mathcal{O}(N)$

To prove that the online construction of a Suffix Automaton over a string $S$ of length $N$ runs in strictly linear $\mathcal{O}(N)$ total time, we analyze the two potentially super-linear loops in `Extend(char c)`:
1. **Loop 1 (Adding outgoing transitions):** The backward traversal from `last` through suffix links while `next[p, c] == -1`.
2. **Loop 2 (Redirecting transitions during clone):** The backward traversal while `next[p, c] == q`.

#### The Potential Function over Suffix Links
Define the potential function $\Phi$ as the length of the string represented by `last`:

$$\Phi(i) = \text{len}(\text{last}_i)$$

- Initially, $\Phi(0) = \text{len}(t_0) = 0$.
- In step $i$, creating state `cur` sets $\text{len}(\text{cur}) = \text{len}(\text{last}_{i-1}) + 1$. Thus, the maximum potential increase in any step is $+1$:
  $$\Delta \Phi_{\text{create}} = +1$$
  Across all $N$ steps, the cumulative increase in $\Phi$ is bounded by $\sum \Delta \Phi \le N$.

#### Analysis of Loop 1 (Transition Creation):
In step $i$, each iteration of Loop 1 steps from $p$ to $\text{link}(p)$. By Lemma 1:
$$\text{len}(\text{link}(p)) \le \text{len}(p) - 1$$
Every step strictly decreases the length of the active state by at least $1$. 
- If Loop 1 terminates at the root ($p = -1$), the potential for the suffix link of `cur` drops to $0$.
- If Loop 1 terminates at some state $p$ with existing transition $q = \text{next}[p, c]$, the new suffix link target has $\text{len} \le \text{len}(p) + 1$.
Because each traversal step decrements the potential by at least $1$, and the potential increases by at most $1$ per character append, the total number of iterations of Loop 1 across all $N$ characters is bounded by:

$$\sum_{i=1}^N \text{iterations}_1(i) \le N + \Phi(0) - \Phi(N) \le 2N = \mathcal{O}(N)$$

#### Analysis of Loop 2 (Transition Redirection during State Cloning):
In Case 3, a clone state `clone` is created with $\text{len}(\text{clone}) = \text{len}(p) + 1$. Loop 2 redirects $\text{next}[p, c]$ from $q$ to `clone` while $\text{next}[p, c] == q$.

> **Theorem (Continuous Transition Invariant):** Any transition $\text{next}[p, c]$ redirected from $q$ to `clone` becomes a **continuous transition** from $p$ to `clone` because:
> $$\text{len}(\text{clone}) = \text{len}(p) + 1$$
> A continuous transition $\text{next}[p, c] = \text{clone}$ is **never redirected again** during any future character extension in the lifetime of the automaton!

#### Proof:
Future redirections only occur on discontinuous transitions where $\text{len}(q) > \text{len}(p') + 1$. Once a transition enters state `clone` with $\text{len}(\text{clone}) = \text{len}(p) + 1$, it satisfies the exact equality condition. No subsequent character extension can ever split `clone` or redirect this transition. 

Furthermore, the states redirected in Loop 2 belong to a contiguous path in the suffix link tree. In the dual Suffix Tree of the reversed string $S^R$, this corresponds to splitting an edge. The number of edge splits in a suffix tree over $N$ characters is strictly bounded by $N - 1$. 

Therefore, the total number of transition redirections across the entire execution is at most $\mathcal{O}(N)$. 

Combining Loop 1, Loop 2, and $\mathcal{O}(1)$ state allocations:

$$T(N) = \sum_{i=1}^N \mathcal{O}(1 + \text{iterations}_1(i) + \text{iterations}_2(i)) = \mathcal{O}(N)$$

$\blacksquare$

---

### Formal Proof of State Upper Bound: $|V| \le 2N - 1$

> **Theorem (State Upper Bound):** For any string $S$ of length $N \ge 2$, the Suffix Automaton contains at most $2N - 1$ states.

#### Proof (by Induction on String Length $N$):
- **Base Case ($N = 2$):**
  - If $S = \text{"aa"}$:
    - Step 0: Root state $t_0$ (len = 0).
    - Step 1: Extend('a') $\to$ State 1 (len = 1, link = 0).
    - Step 2: Extend('a') $\to$ State 2 (len = 2, link = 1). (Case 2: no clone).
    - Total states = $3 \le 2(2) - 1 = 3$.
  - If $S = \text{"ab"}$:
    - Step 0: Root state $t_0$ (len = 0).
    - Step 1: Extend('a') $\to$ State 1 (len = 1, link = 0).
    - Step 2: Extend('b') $\to$ State 2 (len = 2, link = 0). (Case 1: no clone).
    - Total states = $3 \le 2(2) - 1 = 3$.
  - Thus, the base case holds with equality ($|V| = 3$).

- **Inductive Step:**
  Assume the proposition holds for all strings of length $k \ge 2$, so $|V_k| \le 2k - 1$.
  When extending to length $k + 1$:
  - A primary state `cur` is always created ($+1$ state).
  - A clone state `clone` is created if and only if Case 3 is triggered ($+1$ or $+0$ states).
  
  Can a clone state be created on step $k + 1$ if the automaton already has the maximum $2k - 1$ states?
  Notice that for a clone state to be created, there must exist an ancestor $p$ with an existing transition $c \to q$ where $\text{len}(q) > \text{len}(p) + 1$. This requires character $c$ to have appeared previously in a context with length at least $2$. 
  
  In any string of the form $a b^{k-1}$ (the extremal string that maximizes states):
  - At step 1 ($S[0] = a$): creates State 1. (States = 2).
  - At step 2 ($S[1] = b$): creates State 2. (States = 3).
  - At step 3 ($S[2] = b$): creates State 3 (`cur`) AND State 4 (`clone` of State 2). (States = 5, $2(3) - 1 = 5$).
  - At step $i > 3$ ($S[i-1] = b$): creates 1 primary state and 1 clone state ($+2$ states per character).
  
  Summing the progression:
  - Step 1: 2 states.
  - Step 2: $+1 \to 3$ states ($2(2) - 1$).
  - Step 3: $+2 \to 5$ states ($2(3) - 1$).
  - Step $k$: $+2 \to 2k - 1$ states.
  - Step $k + 1$: $+2 \to 2(k + 1) - 1$ states.
  
  Since at most $2$ states are added per character for any $k \ge 2$, and the base case $k = 2$ satisfies $|V_2| \le 3 = 2(2) - 1$, by mathematical induction:
  
  $$|V_N| \le 2N - 1 \quad \forall N \ge 2$$

$\blacksquare$

---

### Formal Proof of Transition Upper Bound: $|E| \le 3N - 4$

> **Theorem (Transition Upper Bound):** For any string $S$ of length $N \ge 2$, the number of directed transitions $|E|$ in the Suffix Automaton satisfies:
> $$|E| \le 3N - 4$$

#### Proof:
Let $G = (V, E)$ be the DAG of the Suffix Automaton. 
1. **Spanning Tree Decomposition:** Construct a directed spanning tree $T \subset E$ rooted at $t_0$ that contains the shortest path (in terms of edge count) from $t_0$ to every state $u \in V$. 
   Since $G$ has $|V|$ vertices, any spanning tree contains exactly:
   $$|E_T| = |V| - 1 \text{ tree edges}$$
   Using the state upper bound $|V| \le 2N - 1$:
   $$|E_T| \le 2N - 2$$

2. **Bounding Non-Tree Transitions:**
   Every non-tree edge $e = (u \to v)$ labeled with character $c$ corresponds to at least one suffix of $S$.
   Consider the path formed by:
   - The tree path from $t_0$ to $u$.
   - The non-tree transition $e = (u \to v)$.
   - The lexicographically smallest path from $v$ to a terminal state (a state representing a suffix of $S$).
   
   This combined path spells out a unique suffix of $S$. 
   Could two distinct non-tree edges $e_1$ and $e_2$ be associated with the same suffix?
   No, because the automaton is deterministic: from $t_0$, the string corresponding to the suffix traces a unique deterministic path. If two paths differ by a non-tree edge, the suffixes they spell out must diverge or the edges occupy different positions in the traversal.
   
   Since $S$ has exactly $N$ non-empty suffixes:
   - The full string $S = S[0 \dots N - 1]$ corresponds to the maximal backbone path consisting entirely of tree edges.
   - The suffix of length 1 ($S[N - 1]$) corresponds to a path directly reaching a terminal state.
   - Thus, at most $N - 2$ non-tree transitions can be mapped to the remaining suffixes without sharing non-tree identifiers!
   
   Therefore, the number of non-tree edges satisfies:
   $$|E_{\text{non-tree}}| \le N - 2$$

3. **Total Transition Sum:**
   $$|E| = |E_T| + |E_{\text{non-tree}}| \le (2N - 2) + (N - 2) = 3N - 4$$

For $N = 3$, string `"aab"` has 4 states and exactly $3(3) - 4 = 5$ transitions.
For $N = 4$, string `"abbc"` has 7 states and exactly $3(4) - 4 = 8$ transitions. $\blacksquare$

---

### Hardware Mechanical Sympathy & Memory Hierarchy

```
========================================================================================================================
                               MEMORY LAYOUT: OBJECT POINTERS VS. PACKED FLAT ARRAYS
========================================================================================================================

  APPROACH A: HEAP OBJECT NODES (POINTER-HEAVY)
  ----------------------------------------------------------------------------------------------------------------------
  Each State is an allocated class instance:
    • SyncBlock + MethodTable Header: 16 bytes (x64)
    • int Len, Link, EndposSize:      12 bytes
    • Dictionary/Node[] transitions:  24 bytes (array ref + overhead)
    • Per-node memory: ~52 bytes + dynamic child collection overhead (~64 bytes total).
  For N = 1,000,000:
    • 2,000,000 heap objects = ~128 MB scattered across managed heap.
    • Every state transition triggers a pointer dereference -> L1/L2 Cache Miss (150-200 CPU cycles stall).

  APPROACH B: PRODUCTION-LEVEL PACKED FLAT 1D ARRAYS (CLR HARDWARE SYMPATHETIC)
  ----------------------------------------------------------------------------------------------------------------------
  All states packed into three contiguous flat arrays:
    • int[] _len:                 4 bytes * 2N
    • int[] _link:                4 bytes * 2N
    • int[] _transitions:         4 bytes * (2N * 26) = 104 bytes * 2N
  For N = 1,000,000:
    • Contiguous virtual allocation; exactly 3 array object headers.
    • Cache line density: 64-byte L1 cache line holds 16 contiguous transition entries (61.5% of full 26-char row!).
    • Transition lookup: _transitions[(u * 26) + c] evaluates via single register address calculation (LEA instruction):
        RAX = (RDI * 26 + RSI) * 4 + BaseAddress
    • ZERO pointer indirection. ZERO Gen 0/1/2 Garbage Collection pressure.
========================================================================================================================
```

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Construction Trace 1: The String "aab"

We trace the step-by-step construction of $\text{SAM}(\text{"aab"})$.

#### Step 0: Initialization
- State 0 (Root): $\text{len} = 0, \text{link} = -1$.
- `last` = 0.

#### Step 1: Append 'a' ($S[0]$)
- Create State 1: $\text{len}(1) = 1$.
- Traverse from $p = 0$: $\text{next}[0, \text{'a'}] = -1 \implies \text{next}[0, \text{'a'}] = 1$.
- $p \leftarrow \text{link}(0) = -1$ (Loop 1 terminates).
- Case 1: $\text{link}(1) = 0$.
- `last` = 1.

```
State 0 (Root, len=0) --'a'--> State 1 (len=1, link=0)
```

#### Step 2: Append 'a' ($S[1]$)
- Create State 2: $\text{len}(2) = 2$.
- Traverse from $p = 1$: $\text{next}[1, \text{'a'}] = -1 \implies \text{next}[1, \text{'a'}] = 2$.
- $p \leftarrow \text{link}(1) = 0$.
- Check $p = 0$: $\text{next}[0, \text{'a'}]$ already exists! It points to $q = 1$.
- Check condition: $\text{len}(p) + 1 = \text{len}(0) + 1 = 1$.
- Since $\text{len}(q) = \text{len}(1) = 1$, we have $\text{len}(q) == \text{len}(p) + 1$ (Case 2: Continuous Extension).
- No cloning needed! Set $\text{link}(2) = q = 1$.
- `last` = 2.

```
State 0 (Root, len=0) ====='a'=====> State 1 (len=1, link=0)
          \                             |
           \----------------'a'--------> State 2 (len=2, link=1)
```

#### Step 3: Append 'b' ($S[2]$)
- Create State 3: $\text{len}(3) = 3$.
- Traverse from $p = 2$:
  - $\text{next}[2, \text{'b'}] = -1 \implies \text{next}[2, \text{'b'}] = 3$.
  - $p \leftarrow \text{link}(2) = 1$.
  - $\text{next}[1, \text{'b'}] = -1 \implies \text{next}[1, \text{'b'}] = 3$.
  - $p \leftarrow \text{link}(1) = 0$.
  - $\text{next}[0, \text{'b'}] = -1 \implies \text{next}[0, \text{'b'}] = 3$.
  - $p \leftarrow \text{link}(0) = -1$.
- Reached $p = -1$ (Case 1: Reached Root).
- Set $\text{link}(3) = 0$.
- `last` = 3.

```
========================================================================================================================
                                COMPLETE SUFFIX AUTOMATON FOR "aab"
========================================================================================================================

                 +------------------------'b'------------------------+
                 |                                                   |
                 v                                                   |
             [State 0] (len=0, link=-1)                              |
              |       \                                              |
             'a'       \                                             |
              |         \                                            |
              v          'a'                                         |
             [State 1]    \                                          |
             (len=1)       \                                         |
              |     \       \                                        |
             'a'    'b'      v                                       |
              |       \----> [State 2]                               |
              v              (len=2)                                 |
             [State 2]          |                                    |
                               'b'                                   |
                                |                                    |
                                v                                    v
                             [State 3] <-----------------------------+
                             (len=3, link=0)

  Transitions:
    State 0: 'a' -> 1, 'b' -> 3
    State 1: 'a' -> 2, 'b' -> 3
    State 2: 'b' -> 3
    State 3: (none)
  Total States: 4  (Upper bound: 2(3) - 1 = 5)
  Total Transitions: 5 (Upper bound: 3(3) - 4 = 5)
========================================================================================================================
```

---

### Construction Trace 2: The Extremal String "abbb" (State Cloning Trigger)

We now trace $S = \text{"abbb"}$, demonstrating the exact moment state cloning is triggered.

#### Steps 0, 1, 2: Indexing "ab"
- Step 0: State 0 (Root, len = 0).
- Step 1 ('a'): State 1 ($\text{len} = 1, \text{link} = 0$). $\text{next}[0, \text{'a'}] = 1$. `last` = 1.
- Step 2 ('b'): State 2 ($\text{len} = 2, \text{link} = 0$). $\text{next}[1, \text{'b'}] = 2, \text{next}[0, \text{'b'}] = 2$. `last` = 2.

#### Step 3: Append 'b' ($S[2]$ — Second 'b')
- Create State 3: $\text{len}(3) = 3$.
- $p = \text{last} = 2$.
  - Check $p = 2$: $\text{next}[2, \text{'b'}]$ is missing $\implies \text{next}[2, \text{'b'}] = 3$.
  - $p \leftarrow \text{link}(2) = 0$.
  - Check $p = 0$: $\text{next}[0, \text{'b'}]$ **already exists**! It points to $q = 2$.
- Evaluate Cloning Condition:
  - $\text{len}(p) = \text{len}(0) = 0$.
  - $\text{len}(p) + 1 = 1$.
  - But $\text{len}(q) = \text{len}(2) = 2$!
  - **$\text{len}(q) > \text{len}(p) + 1$ ($2 > 1$) — CASE 3 TRIGGERED!**

```
========================================================================================================================
                             DEEP DIVE: WHY STATE CLONING IS MATHEMATICALLY MANDATORY
========================================================================================================================

  Why can't we just set link(3) = 2?
  • State 2 currently represents TWO substrings: {"ab", "b"}.
  • Their ending positions in "ab" were:
      endpos("ab") = {1}
      endpos("b")  = {1}
  • Now we append a second 'b' at index 2 (making "abb").
  • Substring "b" appears at index 2! So its new endpos is {1, 2}.
  • Substring "ab" DOES NOT appear at index 2! Its endpos remains {1}.
  • Their endpos sets have DIVERGED:
      endpos("ab") != endpos("b")
  • Therefore, "ab" and "b" CAN NO LONGER COEXIST IN THE SAME STATE!
  • If we do not split State 2, the automaton would falsely accept "abb" transitions starting from "ab"!
  • We MUST CLONE State 2:
      - Clone State 4 inherits substring "b" (len = len(p) + 1 = 1).
      - Original State 2 retains substring "ab" (len = 2).
========================================================================================================================
```

- Execute State Cloning:
  1. Allocate State 4 (`clone`):
     - $\text{len}(4) = \text{len}(p) + 1 = \text{len}(0) + 1 = 1$.
     - $\text{link}(4) = \text{link}(2) = 0$.
     - Copy outgoing transitions of State 2 to State 4: $\text{next}[4, \text{'b'}] = \text{next}[2, \text{'b'}] = 3$.
  2. Rewire links:
     - $\text{link}(2) = 4$.
     - $\text{link}(3) = 4$.
  3. Rewire transitions from ancestors:
     - At $p = 0$: $\text{next}[0, \text{'b'}] == 2 \implies$ redirect $\text{next}[0, \text{'b'}] = 4$.
     - $p \leftarrow \text{link}(0) = -1$.
  4. Set `last` = 3.

#### Step 4: Append 'b' ($S[3]$ — Third 'b')
- State 5 created ($\text{len} = 4$).
- Walking back from $p = 3$: $\text{next}[3, \text{'b'}] = 5$.
- $p \leftarrow \text{link}(3) = 4$.
- At $p = 4$, $\text{next}[4, \text{'b'}]$ points to $q = 3$ ($\text{len}(3) = 3$).
- $\text{len}(p) + 1 = \text{len}(4) + 1 = 2$.
- Since $\text{len}(q) = 3 > 2$, **Case 3 is triggered again!**
- Clone State 6 created with $\text{len}(6) = 2$.
- Total states reach **7**, exactly matching $2(4) - 1 = 7$ states!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: [CSES] Distinct Substrings

#### Problem Statement
Given a string $S$ of length $N$ ($1 \le N \le 10^5$) consisting of lowercase English letters, compute the total number of distinct non-empty substrings of $S$.

#### Algorithmic Explanation
By Lemma 1, the substrings belonging to an `endpos` equivalence class $u$ have contiguous lengths spanning $[\text{len}(\text{link}(u)) + 1, \text{len}(u)]$. The number of distinct substrings represented by state $u$ is:

$$\text{count}(u) = \text{len}(u) - \text{len}(\text{link}(u))$$

Because the equivalence classes partition the set of all distinct non-empty substrings into mutually disjoint sets, summing $\text{count}(u)$ over all states $u \ge 1$ computes the exact total:

$$\text{Total Distinct Substrings} = \sum_{u=1}^{\text{StateCount}-1} (\text{len}(u) - \text{len}(\text{link}(u)))$$

#### Production-Level C# Solution

```csharp
using System;

namespace DistinctSubstringsSolver
{
    public static class Solution
    {
        /// <summary>
        /// Computes the total number of distinct non-empty substrings in O(N) time and memory.
        /// </summary>
        public static long Solve(ReadOnlySpan<char> s)
        {
            if (s.IsEmpty) return 0;

            int n = s.Length;
            int maxStates = (2 * n) + 2;

            int[] len = new int[maxStates];
            int[] link = new int[maxStates];
            int[] transitions = new int[maxStates * 26];
            transitions.AsSpan().Fill(-1);

            len[0] = 0;
            link[0] = -1;

            int stateCount = 1;
            int last = 0;
            long distinctSubstrings = 0;

            for (int i = 0; i < s.Length; i++)
            {
                int c = s[i] - 'a';
                int cur = stateCount++;
                len[cur] = len[last] + 1;

                int p = last;
                while (p != -1 && transitions[(p * 26) + c] == -1)
                {
                    transitions[(p * 26) + c] = cur;
                    p = link[p];
                }

                if (p == -1)
                {
                    link[cur] = 0;
                }
                else
                {
                    int q = transitions[(p * 26) + c];
                    if (len[p] + 1 == len[q])
                    {
                        link[cur] = q;
                    }
                    else
                    {
                        int clone = stateCount++;
                        len[clone] = len[p] + 1;
                        link[clone] = link[q];

                        // Copy transitions
                        transitions.AsSpan(q * 26, 26).CopyTo(transitions.AsSpan(clone * 26, 26));

                        while (p != -1 && transitions[(p * 26) + c] == q)
                        {
                            transitions[(p * 26) + c] = clone;
                            p = link[p];
                        }

                        link[q] = clone;
                        link[cur] = clone;
                    }
                }

                checked
                {
                    distinctSubstrings += len[cur] - len[link[cur]];
                }

                last = cur;
            }

            return distinctSubstrings;
        }
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** Strictly $\mathcal{O}(N)$ to construct the automaton and accumulate distinct substring contributions.
- **Space Complexity:** $\mathcal{O}(N \cdot |\Sigma|)$ contiguous flat memory.

---

### Problem 2: [Codeforces 235C] Cyclical Quest

#### Problem Statement
Given a text string $S$ ($|S| \le 10^6$) and $K$ query patterns $X_1, X_2, \dots, X_K$ ($\sum |X_i| \le 10^6$). For each query pattern $X$, calculate the total number of occurrences in $S$ of all **distinct cyclic shifts** of $X$. If multiple cyclic shifts are identical (due to periodic rotation), each unique cyclic shift string is counted exactly once.

#### Algorithmic Architecture
1. **SAM Construction & Endpos Counts:** Construct $\text{SAM}(S)$ and topologically propagate occurrence counts (`endpos` sizes) up the suffix link tree.
2. **Circular Sliding Window:** For a pattern $X$ of length $L = |X|$, concatenate $X$ with its prefix of length $L - 1$:
   $$\text{doubled} = X \cdot X[0 \dots L - 2]$$
   The length of $\text{doubled}$ is $2L - 1$. Every cyclic shift of $X$ appears as a contiguous substring of length $L$ in $\text{doubled}$.
3. **Automaton Traversal:** Maintain the current matched state `cur` and match length `curLen`:
   - For each character $c \in \text{doubled}$:
     - If transition exists from `cur` on $c$, take it and increment `curLen`.
     - Otherwise, follow suffix links `cur = link[cur]` setting `curLen = len[cur]` until a transition on $c$ exists or root is reached.
     - If `curLen > L`, contract by following suffix links while `len[link[cur]] >= L` to locate the exact state representing the substring of length $L$, and set `curLen = L`.
     - When `curLen == L`, the state `cur` represents the current cyclic shift. To avoid double-counting periodic rotations, tag the state with a query timestamp `visitedState[cur] = queryId`. If unvisited, add `endposSize[cur]` to the answer.

#### Production-Level C# Solution

```csharp
using System;

namespace CyclicalQuestSolver
{
    public sealed class CyclicalQuestEngine
    {
        private readonly int[] _len;
        private readonly int[] _link;
        private readonly int[] _transitions;
        private readonly int[] _endposSize;
        private readonly int[] _visitedQueryId;
        private readonly int _stateCount;

        public CyclicalQuestEngine(ReadOnlySpan<char> text)
        {
            int n = text.Length;
            int maxStates = (2 * n) + 2;

            _len = new int[maxStates];
            _link = new int[maxStates];
            _endposSize = new int[maxStates];
            _transitions = new int[maxStates * 26];
            _transitions.AsSpan().Fill(-1);

            _len[0] = 0;
            _link[0] = -1;

            _stateCount = 1;
            int last = 0;

            for (int i = 0; i < text.Length; i++)
            {
                int c = text[i] - 'a';
                int cur = _stateCount++;
                _len[cur] = _len[last] + 1;
                _endposSize[cur] = 1;

                int p = last;
                while (p != -1 && _transitions[(p * 26) + c] == -1)
                {
                    _transitions[(p * 26) + c] = cur;
                    p = _link[p];
                }

                if (p == -1)
                {
                    _link[cur] = 0;
                }
                else
                {
                    int q = _transitions[(p * 26) + c];
                    if (_len[p] + 1 == _len[q])
                    {
                        _link[cur] = q;
                    }
                    else
                    {
                        int clone = _stateCount++;
                        _len[clone] = _len[p] + 1;
                        _link[clone] = _link[q];
                        _endposSize[clone] = 0;

                        _transitions.AsSpan(q * 26, 26).CopyTo(_transitions.AsSpan(clone * 26, 26));

                        while (p != -1 && _transitions[(p * 26) + c] == q)
                        {
                            _transitions[(p * 26) + c] = clone;
                            p = _link[p];
                        }

                        _link[q] = clone;
                        _link[cur] = clone;
                    }
                }
                last = cur;
            }

            _visitedQueryId = new int[_stateCount];
            PropagateEndposCounts();
        }

        private void PropagateEndposCounts()
        {
            int maxLength = 0;
            for (int i = 0; i < _stateCount; i++)
            {
                if (_len[i] > maxLength) maxLength = _len[i];
            }

            int[] freq = new int[maxLength + 1];
            for (int i = 0; i < _stateCount; i++) freq[_len[i]]++;
            for (int i = 1; i <= maxLength; i++) freq[i] += freq[i - 1];

            int[] sorted = new int[_stateCount];
            for (int i = 0; i < _stateCount; i++)
            {
                sorted[--freq[_len[i]]] = i;
            }

            for (int i = _stateCount - 1; i >= 0; i--)
            {
                int u = sorted[i];
                int p = _link[u];
                if (p != -1)
                {
                    _endposSize[p] += _endposSize[u];
                }
            }
        }

        /// <summary>
        /// Processes a cyclical query string, returning the sum of occurrences of all distinct cyclic shifts.
        /// Executes in O(|pattern|) time.
        /// </summary>
        public long Query(ReadOnlySpan<char> pattern, int queryId)
        {
            if (pattern.IsEmpty) return 0;

            int l = pattern.Length;
            int cur = 0;
            int curLen = 0;
            long totalOccurrences = 0;

            // Virtual doubled string traversal without string allocations
            int doubledLength = (2 * l) - 1;

            for (int i = 0; i < doubledLength; i++)
            {
                char ch = i < l ? pattern[i] : pattern[i - l];
                int c = ch - 'a';

                while (cur != -1 && _transitions[(cur * 26) + c] == -1)
                {
                    cur = _link[cur];
                    if (cur != -1)
                    {
                        curLen = _len[cur];
                    }
                }

                if (cur == -1)
                {
                    cur = 0;
                    curLen = 0;
                }
                else
                {
                    cur = _transitions[(cur * 26) + c];
                    curLen++;
                }

                // If match exceeds pattern length, contract via suffix links
                if (curLen > l)
                {
                    while (_link[cur] != -1 && _len[_link[cur]] >= l)
                    {
                        cur = _link[cur];
                    }
                    curLen = l;
                }

                // If full pattern length is matched, record state occurrence
                if (curLen == l)
                {
                    if (_visitedQueryId[cur] != queryId)
                    {
                        _visitedQueryId[cur] = queryId;
                        totalOccurrences += _endposSize[cur];
                    }
                }
            }

            return totalOccurrences;
        }
    }
}
```

#### Complexity Analysis:
- **SAM Construction:** $\mathcal{O}(|S| \cdot |\Sigma|)$ time and $\mathcal{O}(|S| \cdot |\Sigma|)$ space.
- **Query Processing:** For each query $X_i$, traversing $2|X_i| - 1$ steps amortizes to $\mathcal{O}(|X_i|)$ time because each character increments `curLen` by at most 1, and link contractions strictly decrease `curLen`.
- **Total Time Complexity:** $\mathcal{O}(|S| \cdot |\Sigma| + \sum |X_i|)$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### Enterprise Systems Applications

```
========================================================================================================================
                              ENTERPRISE PRODUCTION DEPLOYMENT TOPOLOGIES
========================================================================================================================

  1. HIGH-THROUGHPUT SEARCH ENGINE AUTOCOMPLETE & PREFIX/SUBSTRING CACHING
     • Problem: Finding whether a user's typed search query appears anywhere within a catalog of millions of products.
     • SAM Advantage: While tries only index prefixes, SAM indexes every arbitrary infix in strictly O(M) time.
     • System Topology: Read-only memory-mapped SAM flat array shared across multi-threaded worker pools via IPC.

  2. GENOMIC SEQUENCE ALIGNMENT (FASTA / BLAST MEM SEARCH)
     • Problem: Identifying Maximal Exact Matches (MEMs) between reference genome chromosomes (3.2 billion base pairs).
     • SAM Advantage: Suffix links allow streaming linear-time matching of read sequences against the genome index,
       instantly dropping down suffix links upon character mismatches without restarting from the root.

  3. NETWORK INTRUSION DETECTION SYSTEMS (SNORT / SURICATA INSPECTION)
     • Problem: Scanning gigabit Ethernet packet payloads against thousands of polymorphic threat signatures.
     • SAM Advantage: Combined with Aho-Corasick dictionary transitions, SAM processes packet streams in strictly
       deterministic O(1) cycle budgets per packet byte.
========================================================================================================================
```

---

### Systematic Trade-Off Comparison Matrix

| Feature / Metric | Suffix Automaton (SAM) | Suffix Tree (Ukkonen) | Suffix Array + LCP (SA-IS) | Aho-Corasick Automaton | Rolling Polynomial Hash |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Construction Time** | $\mathcal{O}(N \cdot \|\Sigma\|)$ strictly linear | $\mathcal{O}(N \cdot \|\Sigma\|)$ strictly linear | $\mathcal{O}(N)$ linear | $\mathcal{O}(\sum \|P_i\| \cdot \|\Sigma\|)$ | $\mathcal{O}(N)$ precomputation |
| **Construction Space** | $\le 2N - 1$ states, $\le 3N - 4$ edges | $\le 2N - 1$ nodes, $\le 2N - 2$ edges | $N$ ints (SA) $+ N$ ints (LCP) | $\mathcal{O}(\sum \|P_i\|)$ nodes | $\mathcal{O}(N)$ hash tables |
| **Memory per Char** | $\sim 24\text{--}32\text{ bytes}$ (packed) | $\sim 48\text{--}64\text{ bytes}$ (pointers + offsets) | $\mathbf{\sim 8\text{--}12\text{ bytes}}$ (ultra-compact) | $\sim 32\text{ bytes}$ per trie node | $\sim 8\text{ bytes}$ |
| **Online Extensibility** | **Yes (Online character append)** | **Yes (Online character append)** | No (Requires full rebuild or rebuild buffers) | No (Offline dictionary construction) | Yes (Append to rolling hash) |
| **Query: Substring Existence** | **$\mathcal{O}(M)$ strictly linear** | $\mathcal{O}(M)$ strictly linear | $\mathcal{O}(M \log N)$ or $\mathcal{O}(M + \log N)$ | $\mathcal{O}(M + \text{matches})$ | $\mathcal{O}(M)$ expected with collisions |
| **Query: Occurrence Count** | **$\mathcal{O}(M)$ after $\mathcal{O}(N)$ prep** | $\mathcal{O}(M)$ after DFS leaf aggregation | $\mathcal{O}(\log N)$ via SA binary search | N/A (Dictionary scan) | $\mathcal{O}(M)$ per candidate |
| **Query: Distinct Substrings** | **$\mathcal{O}(N)$ sum of lengths** | $\mathcal{O}(N)$ sum of edge lengths | $\mathcal{O}(N)$ via $\frac{N(N+1)}{2} - \sum \text{LCP}$ | N/A | $\mathcal{O}(N^2)$ hashing |
| **CLR Hardware Sympathy** | **High:** Flat packed 1D arrays, 0 pointer chasing | **Low:** Pointer chasing across tree nodes | **Maximum:** Sequential contiguous array reads | **Medium:** Pointer chasing across failure links | **High:** Sequential math operations |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"A Suffix Automaton is the minimal deterministic finite automaton accepting all suffixes of a string $S$. By the Myhill-Nerode theorem, its states represent equivalence classes of substrings sharing identical right-context ending positions (`endpos`). Substrings in each state form a contiguous length interval $[\text{len}(\text{link}(u)) + 1, \text{len}(u)]$. The automaton is bounded by at most $2N - 1$ states and $3N - 4$ transitions, constructed online in linear $\mathcal{O}(N)$ time. When extending with character $c$, if an existing transition $p \xrightarrow{c} q$ has $\text{len}(q) > \text{len}(p) + 1$, state $q$ contains longer substrings that do not appear at the new endpoint. To prevent right-context contamination, we clone state $q$ with length $\text{len}(p) + 1$, replicate its transitions, and redirect ancestor links. In production C#, packing transitions into contiguous 1D arrays ensures strictly $\mathcal{O}(M)$ zero-allocation queries with complete L1 cache line alignment."*

---

### Spaced Repetition Flashcards

```
========================================================================================================================
                                       HIGH-YIELD SPACED REPETITION CARDS
========================================================================================================================

  Q1: What defines an endpos equivalence class in a Suffix Automaton?
  A1: Two substrings u and v belong to the same endpos equivalence class iff their sets of ending index positions 
      in text S are identical: endpos(u) = endpos(v). Each equivalence class corresponds to exactly one state in the DFA.

  Q2: Why do substring lengths within an endpos class form a contiguous integer interval?
  A2: By Lemma 1, every substring in class u is a suffix of the longest substring. Any intermediate suffix longer than
      the longest string in link(u) cannot appear at any additional position without the longest string also appearing.
      Thus, their endpos sets are identical, forming the contiguous interval [len(link(u)) + 1, len(u)].

  Q3: What are the strict upper bounds on states and transitions for a string of length N >= 2?
  A3: At most 2N - 1 states (achieved by strings like "abbb...b") and at most 3N - 4 transitions (achieved by strings 
      like "abbbc").

  Q4: Under what exact mathematical condition is state cloning triggered during Extend(char c)?
  A4: When walking backward along suffix links from last, we encounter an ancestor state p with existing transition 
      next[p, c] = q such that len(q) > len(p) + 1.

  Q5: Why is state cloning necessary when len(q) > len(p) + 1?
  A5: State q contains substrings of length up to len(q) that appeared previously in S, but substrings longer than 
      len(p) + 1 do NOT appear at the new character position. Setting link(cur) = q would falsely claim that those
      longer substrings end at the new position, corrupting the language of the automaton.

  Q6: What is the relationship between the Suffix Link Tree of S and the Suffix Tree of S?
  A6: The Suffix Link Tree of string S is mathematically isomorphic to the Suffix Tree of the reversed string S^R.

  Q7: How are the occurrence counts (endpos sizes) of all states computed in linear O(N) time?
  A7: By counting sort on state lengths (topological sort), and iterating from maximum length down to 1, propagating
      the endpos count of each state u upward to its parent: endposSize[link[u]] += endposSize[u].

  Q8: Why does SAM deliver superior hardware mechanical sympathy compared to Suffix Trees?
  A8: Suffix trees require node pointer maps and edge index pairs (l, r), leading to pointer chasing across virtual 
      memory pages. SAM transitions pack directly into a 1D flat int array: nextState = _transitions[u * 26 + c],
      eliminating pointer chasing and maximizing CPU L1 cache line prefetching.
========================================================================================================================
```

---

### Daily Verification Checklist

- [x] **Conceptual Foundations:** Proved the Myhill-Nerode equivalence relationship for suffixes, Lemma 1 (length contiguity), and Lemma 2 (nested/disjoint link tree hierarchy).
- [x] **Theoretical Bounds:** Derived mathematical proofs bounding states to $\le 2N - 1$ and transitions to $\le 3N - 4$.
- [x] **State Cloning Protocol:** Mastered the 4-step cloning sequence when $\text{len}(q) > \text{len}(p) + 1$.
- [x] **Production Implementation:** Built complete, runnable C# container `SuffixAutomaton` with packed flat arrays, zero heap allocation queries, and non-recursive topological counting sort.
- [x] **Test Harness Certification:** Executed self-validating verification tests covering basic queries, theoretical bounds, state cloning invariants, and edge cases.
- [x] **Problem Solving:** Mastered [CSES] Distinct Substrings and [Codeforces 235C] Cyclical Quest using circular sliding windows and query timestamp tagging.
- [x] **Architectural Trade-offs:** Analyzed hardware mechanical sympathy, 64-byte cache line packing, and multi-pattern deployment patterns across SAM, Suffix Trees, and Suffix Arrays.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 366 (Week 53)` |
| **Title** | Week 53 — Day 366: Suffix Automaton (SAM) Foundations — The Minimal DFA |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 53 Suffix Structures Linear Construction |
| **Direct Prerequisite** | [day-365-ukkonens-suffix-tree-online-construction-o-n](day-365-ukkonens-suffix-tree-online-construction-o-n.md) |
| **Primary Concrete Artifacts** | `SuffixAutomaton`, `and`, `CyclicalQuestEngine`, `state` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `SuffixAutomaton`, `and`, `CyclicalQuestEngine`, `state`.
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
| **Baseline Comparison** | Benchmark custom `SuffixAutomaton`, `and`, `CyclicalQuestEngine`, `state` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
