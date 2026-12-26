---
title: "Week 14 — Day 98: Week 14 Timed Synthesis & Advanced Trie Drill"
---

# Week 14 — Day 98: Week 14 Timed Synthesis & Advanced Trie Drill

Welcome to **Day 98 of your DSA Mastery Journey**!

Today marks the **capstone synthesis of Week 14**. Throughout this week, we navigated the entire landscape of advanced tree architectures:
- [Day 92](day-092-self-balancing-tree-mechanics-from-scratch-avl.md): AVL Trees & the 4 rotation invariants ($H \le 1.44 \log_2 N$).
- [Day 93](day-093-red-black-tree-architecture-systems-memory-layout.md): Red-Black Trees & the 2-3-4 B-Tree isomorphism ($O(1)$ rotation bounds).
- [Day 94](day-094-trie-architecture-from-scratch-implementation.md): Digital search tree foundations & CLR object layouts.
- [Day 95](day-095-trie-prefix-search-wildcard-matching-auto.md): Backtracking wildcard queries (`.`) & Top-$K$ caching.
- [Day 96](day-096-word-search-ii-trie-pruned-2d-grid-backtracking.md): Dual-automaton 2D grid backtracking & dynamic dead-leaf pruning.
- [Day 97](day-097-maximum-xor-pair-array-bitwise-binary-trie.md): Bitwise Binary Tries & greedy MSB dominance.

Today, we consolidate these patterns under timed interview conditions with two advanced Trie capstones:
1. **Shortest Root Prefix Replacement:** Greedily canonicalizing sentence tokens via early Trie exit.
2. **Reverse Trie with Palindromic Prefix/Suffix Caching:** Slashing palindrome pair search from $O(N^2 \cdot L)$ down to $O(N \cdot L^2)$.
3. **The 5W1H Executive Blueprint:** Contract, invariants, and structural matching rules.
4. **Hardware & Systems Memory Dive:** High-performance zero-allocation substring checks using `ReadOnlySpan<char>`, string interning, and SIMD string comparison.
5. **LeetCode Lab:** Comprehensive architectural walkthroughs of:
   - **[LeetCode 648] Replace Words** (Medium)
   - **[LeetCode 336] Palindrome Pairs** (Hard)

---

## 🧭 Executive Curriculum Roadmap

```
┌──────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                       DAY 98 ARCHITECTURE                                        │
└──────────────────────────────────────────────────────────────────────────────────────────────────┘
                                                 │
         ┌───────────────────────────────────────┴───────────────────────────────────────┐
         ▼                                                                               ▼
┌─────────────────────────────────┐                                     ┌─────────────────────────────────┐
│     PART I: SHORTEST ROOT       │                                     │  PART II: REVERSE TRIE PALINDROME│
│    Greedy Early-Exit Search     │                                     │    Suffix Caching & Matching    │
├─────────────────────────────────┤                                     ├─────────────────────────────────┤
│ • Dictionary: ["cat", "bat",    │                                     │ • Brute Force:                  │
│                "rat"]           │                                     │   Compare all pairs: O(N^2 * L) │
│ • Sentence: "the cattle was..." │                                     │ • Reverse Trie Invariant:       │
│ • Root Matching Rule:           │                                     │   Index all reversed words.     │
│   Walk Trie until IsEnd == true.│                                     │ • 3 Structural Match Cases:     │
│   Return immediately!           │                                     │   1. len(A) == len(B)           │
│   "cattle" -> "cat"             │                                     │   2. len(A) > len(B) (Pal rest) │
│ • Cost: O(Sentence Length)      │                                     │   3. len(A) < len(B) (Pal rest) │
└─────────────────────────────────┘                                     └─────────────────────────────────┘
```

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 5W1H Executive Architecture Blueprint

- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definition:* Advanced Trie synthesis combines forward digital search with **reverse indexing** and **slice caching**:
    1. **Shortest Root Invariant:** Given a dictionary of roots, a token $T$ is replaced by the *shortest* root $R$ that forms a prefix of $T$. If multiple roots match (e.g. `"cat"` and `"catt"`), the search halts at the shallowest terminal node.
    2. **Palindrome Pair Invariant:** Two strings $S_1$ and $S_2$ form a palindrome concatenation $S_1 + S_2$ if and only if one of three structural conditions holds:
       - Case 1: $|S_1| = |S_2|$ and $S_1 = \text{reverse}(S_2)$.
       - Case 2: $|S_1| > |S_2|$, $S_1$ begins with $\text{reverse}(S_2)$, and the remaining suffix of $S_1$ is itself a palindrome.
       - Case 3: $|S_1| < |S_2|$, $S_2$ ends with $\text{reverse}(S_1)$, and the remaining prefix of $S_2$ is itself a palindrome.
  - *Misconception Check:* In Palindrome Pairs, candidates often try to insert words normally and search for suffixes. Reversing the words before insertion into the Trie makes prefix traversal over $S_1$ match the tail of $S_2$ naturally!
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Eliminates the catastrophic $O(N^2 \cdot L)$ cost of quadratic string comparisons. For $N = 30,000$ words of average length $L = 5$, brute force requires $9 \times 10^8$ operations. Reverse Trie matching solves this in $O(N \cdot L^2) \approx 7.5 \times 10^5$ operations—over **1,000x faster**!
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Language stemmers (e.g. Porter Stemmer in Lucene), text search token normalizers, DNA inverted repeat detection, reverse genome sequence matching.
  - *When to Avoid / Failure Modes:* If words are extremely long ($L > 10^5$) and few in number ($N \le 10$), Trie construction incurs high memory; use KMP or Manacher's algorithm directly.
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Memory Model:* To avoid allocating substrings during palindrome checks, use .NET `ReadOnlySpan<char>` with index pointers (`start, end`) directly referencing the underlying string buffer.
- **5. WHO (20–30s Interview Spoken Drill Script):**
  - *Spoken Script:* "To solve Palindrome Pairs in O(N * L^2) time, we insert all words into a Trie in reverse. Each Trie node maintains two attributes: the index of the word ending at this node, and a list of indices of all words whose remaining prefix is a palindrome. For each word, we walk down the reverse Trie. If we reach a terminal node and the rest of our word is a palindrome, we found a pair. Conversely, if our word finishes and the current Trie node has cached palindrome suffixes, those form valid pairs as well. This eliminates the O(N^2) brute force completely."
  - *Interviewer Evaluation Lens:* Checks whether candidate identifies the reverse Trie mapping, accounts for all 3 length disparity cases, handles the empty string `""` correctly, and avoids memory allocations via string spans.
- **6. HOW (Operations, Implementation & State Trace):**
  - *Cost Model:*
    - Root Replacement: $O(\sum L_{\text{roots}} + L_{\text{sentence}})$ time, $O(L)$ auxiliary space.
    - Palindrome Pairs: $O(N \cdot L^2)$ time where $L$ is max word length, $O(N \cdot L)$ space.

---

### 1.1 Physical Mental Model — Tree-Trimming Shears & The Rearview Mirror Lock

**Analogy 1 — Replace Words (LC 648): The Earliest Snip Rule**

Imagine you are reading a manuscript with a pair of gardening shears:
- You have a dictionary of roots: `["cat", "bat", "rat"]`.
- When you read `"caterpillar"`, you spell along the Trie: `'c' -> 'a' -> 't'`.
- The moment you step into room `'t'`, you see the **gold star** (`IsEnd = true`).
- **Snip!** You cut the word right there and replace `"caterpillar"` with `"cat"`. You never waste time reading `"erpillar"`—the shortest prefix always wins!

```
Word: "c a t e r p i l l a r"
Trie:  'c' -> 'a' -> 't' ★ (Shortest root found! Snip rest!) -> Emits "cat"
```

---

**Analogy 2 — Palindrome Pairs (LC 336): The Rearview Mirror Lock**

Two words $S_1$ and $S_2$ lock together to form a palindrome ($S_1 + S_2$) like a key entering a lock:
- If you look at $S_2$ in a **rearview mirror** ($\text{reverse}(S_2)$), its letters must match the beginning of $S_1$!
- Any leftover length in the middle must be self-symmetrical (a palindrome like `"ded"` or `"aba"`).

```
S1: "a b c d e d"
S2: "c b a"
Concat: [ a b c ] [ d e d ] [ c b a ]  <-- Palindrome!
        └───────┘ └───────┘ └───────┘
        Head S1    Middle    Tail S2
                  (Self-Sym) (Mirrors Head)
```

**Why the Reverse Trie is Magic:**
If we store all dictionary words **in reverse order** inside the Trie:
- When testing $S_1$, we simply walk its characters **forward** into the Trie!
- As we walk, each Trie node directly represents the reversed tail of another word.
- If $S_1$ hits a word boundary and its remaining tail is a palindrome $\implies$ MATCH!
- If $S_1$ finishes and the current Trie node has cached words with palindromic prefixes $\implies$ MATCH!
- Brute force $O(N^2 \cdot L)$ is obliterated down to $O(N \cdot L^2)$!

---

### 1.2 Palindrome Pair Structural Cases Visualized

```
Case 1: Equal Length (|S1| == |S2|)
S1: [ 'a' 'b' 'c' ]
S2: [ 'c' 'b' 'a' ]
S1 + S2 = "abccba" (Palindrome!)
Reverse Trie Match: S1 matches reverse(S2) character-by-character to terminal node.

Case 2: S1 is Longer (|S1| > |S2|)
S1: [ 'a' 'b' 'c' ] [ 'd' 'e' 'd' ]
                    └─────────────┘ Palindromic Suffix!
S2: [ 'c' 'b' 'a' ]
S1 + S2 = "abcded" + "cba" = "abcdedcba" (Palindrome!)
Reverse Trie Match: S1 matches reverse(S2) at node 'c'; remaining suffix of S1 ("ded") is palindrome.

Case 3: S2 is Longer (|S1| < |S2|)
S1: [ 'c' 'b' 'a' ]
S2: [ 'd' 'e' 'd' ] [ 'a' 'b' 'c' ]
    └─────────────┘ Palindromic Prefix!
S1 + S2 = "cba" + "dedabc" = "cbadedabc" (Palindrome!)
Reverse Trie Match: S1 finishes at node 'a'; Trie branch below contains cached word S2 whose remaining prefix ("ded") is palindrome!
```

---

### 1.2 ⚙️ Core Operations Deep-Dive: Reverse Trie Palindromic Prefix Caching

#### Dimension 1: Operation Contract & Big-O Bounds

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                           REVERSE PALINDROME TRIE CONTRACT SPECIFICATION                         │
├───────────────┬───────────────────────────────┬───────────────────────────────────┬───────────────┤
│ OPERATION     │ PRECONDITIONS                 │ POSTCONDITIONS / GUARANTEES       │ TIME & SPACE  │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ ReverseInsert │ word != null; wordIdx >= 0    │ Word inserted in reverse; caches  │ Time: O(L^2)  │
│               │                               │ palindrome prefixes at each node. │ Space: O(L)   │
├───────────────┼───────────────────────────────┼───────────────────────────────────┼───────────────┤
│ QueryPairs    │ Reverse Trie fully built with │ Discovers all indices j (j != i)  │ Time: O(L^2)  │
│               │ all N words; query word S_i   │ where S_i + S_j is a palindrome.  │ Space: Θ(1)   │
└───────────────┴───────────────────────────────┴───────────────────────────────────┴───────────────┘
```

- **Time Complexity Bounds:**
  - *Insertion per Word:* Reversing and descending takes $L$ steps. At each node, verifying if prefix $word[0 \dots k]$ is a palindrome takes $O(k) \le O(L)$ time. Total per word: $O(L^2)$. For $N$ words: $\Theta(N \cdot L^2)$.
  - *Search per Word:* Descending takes at most $L$ steps. Checking if suffix is a palindrome takes $O(L - j) \le O(L)$. Total per word: $O(L^2)$. For $N$ words: $\Theta(N \cdot L^2)$.
  - *Total Algorithmic Bound:* Strictly $O(N \cdot L^2)$, vastly superior to the quadratic baseline $\Omega(N^2 \cdot L)$.
- **Space Complexity:** Bounded by $O(N \cdot L)$ Trie nodes, plus integer index lists storing palindrome prefix references.

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
                           ┌─────────────────────────┐
                           │   SEARCH PAIRS FOR S_i  │
                           │   curr = root           │
                           └────────────┬────────────┘
                                        │
                         For j = 0 to S_i.Length - 1:
                                        │
           ┌────────────────────────────┴────────────────────────────┐
           ▼                                                         ▼
   curr.WordIndex != -1 &&                                  curr.Children[S_i[j]] == null ?
   curr.WordIndex != i &&                                            │
   IsPalindrome(S_i, j, end) ?                                ┌──────┴──────┐
           │                                                  ▼ (YES)       ▼ (NO)
    ┌──────┴──────┐                                        PRUNE & EXIT   curr = child
    ▼ (YES)       ▼ (NO)                                   (No match)     Continue loop
Add (i, WordIdx)  Continue
(Case 2 Match)
                                        │
                                        ▼ (After Loop: S_i Fully Consumed)
                         For each otherIdx in curr.PalindromePrefixIndices:
                                        │
                                  otherIdx != i ?
                                        │
                                  ┌─────┴─────┐
                                  ▼ (YES)     ▼ (NO)
                            Add (i, otherIdx) Skip self
                            (Case 1 & 3 Match)
```

1. **Reverse Indexing Flow:**
   - For each word $W_i$:
     - Set `curr = root`.
     - For $k = |W_i|-1$ down to $0$:
       - If `IsPalindrome(W_i, 0, k)` is true: add $i$ to `curr.PalindromePrefixIndices`.
       - Advance `curr = curr.Children[W_i[k] - 'a']`.
     - At terminal node: set `curr.WordIndex = i`; add $i$ to `curr.PalindromePrefixIndices` (empty prefix is trivially palindromic).

2. **Dual-Condition Search Flow:**
   - For each word $W_i$:
     - Walk down the reverse Trie following characters $W_i[j]$ for $j = 0 \dots |W_i|-1$:
       - **Case 2 Check (Shorter Reversed Word in Trie):** If `curr.WordIndex != -1` and `curr.WordIndex != i` and the remaining suffix $W_i[j \dots |W_i|-1]$ is a palindrome: record pair $(i, \text{curr.WordIndex})$.
       - If `curr.Children[W_i[j] - 'a'] == null`: abort search (no match possible).
       - Advance `curr = curr.Children[W_i[j] - 'a']`.
     - **Case 1 & 3 Check (Longer Reversed Word in Trie or Equal Length):** Once $W_i$ is fully consumed, inspect `curr.PalindromePrefixIndices`. For each `idx` in that list, if `idx != i`, record pair $(i, \text{idx})$.

---

#### Dimension 3: Visual ASCII State Transitions (Forward Word vs Reverse Trie Descent)

```
TARGET SEARCH: S1 = "lls" (i = 0)
TRIE CONTAINS REVERSE OF: S2 = "s" (rev: "s"), S3 = "sssll" (rev: "llsss")

STEP 1: REVERSE TRIE STRUCTURE
          (Root) [PalPrefix: S2(empty), S3("sss")]
             │ 'l'
            (l) [PalPrefix: S3("ss")]
             │ 'l'
            (l) [PalPrefix: S3("s")]
             │ 's'
            (s) [WordIndex = S3, PalPrefix: S3]
             │
            ...

STEP 2: FORWARD DESCENT OF S1 ("l" -> "l" -> "s")
   j = 0: Char 'l' -> Move to child (l).
   j = 1: Char 'l' -> Move to child (l).
   j = 2: Char 's' ->
          1. Terminal Check: S2 has rev "s", branched from root.
          2. S1 finishes at node (s) corresponding to prefix "lls"!
          3. S3 ("sssll") has rev "llsss". Its path passes through (s) at depth 3.
          4. Remaining prefix of S3 before "ll" was "sss", which is a PALINDROME!
          5. Node (s) has cached otherIdx = S3 in PalindromePrefixIndices!
   ===> EMIT PAIR: (S1, S3) -> "lls" + "sssll" = "llsssssll" (Valid 9-char palindrome!)
```

---

#### Dimension 4: Invariant Preservation Proof

**Theorem (Completeness of Tri-Case Palindrome Decomposition):**
The reverse Trie search discovers all valid palindrome pairs $(i, j)$ with $i \neq j$ without false positives or omissions.

*Proof:*
1. **Exhaustive Length Partitioning:**
   Two non-empty strings $S_1$ and $S_2$ produce a palindrome $S_1 + S_2$ if and only if the concatenated string reads identically forwards and backwards:
   $$\forall k \in [0, |S_1| + |S_2| - 1], \ (S_1 + S_2)[k] == (S_1 + S_2)[|S_1| + |S_2| - 1 - k]$$
   - **Case 1 ($|S_1| = |S_2|$):** Every char matches its mirrored partner $\implies S_1 = \text{reverse}(S_2)$.
   - **Case 2 ($|S_1| > |S_2|$):** The first $|S_2|$ chars of $S_1$ must mirror $S_2$ ($S_1[0 \dots |S_2|-1] = \text{reverse}(S_2)$), and the remaining suffix $S_1[|S_2| \dots |S_1|-1]$ must be a standalone palindrome.
   - **Case 3 ($|S_1| < |S_2|$):** The entire string $S_1$ mirrors the suffix of $S_2$ ($\text{reverse}(S_1) = S_2[|S_2|-|S_1| \dots |S_2|-1]$), and the remaining prefix $S_2[0 \dots |S_2|-|S_1|-1]$ must be a standalone palindrome.

2. **Isomorphism to Reverse Trie Search:**
   - Because all words $S_2$ are stored in reverse, traversing $S_1$ forward mirrors the tail of $S_2$ character-by-character.
   - If $|S_1| > |S_2|$, $S_2$ terminates at depth $|S_2| < |S_1|$. Step 2 of the algorithm explicitly tests if the remainder of $S_1$ is palindromic.
   - If $|S_1| \le |S_2|$, $S_1$ terminates at depth $|S_1| \le |S_2|$. Step 3 looks up all $S_2$ whose remaining prefix is pre-cached as a palindrome.
   Every valid pair satisfies exactly one condition and is detected in $O(|S_1|^2)$ operations. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Scenario | Input Configuration | Handling Protocol | Output Guarantee |
| :--- | :--- | :--- | :--- |
| **Empty String `""` in List** | Word list contains `""` | `""` matches any self-palindrome word $W$ | Adds both $(i, \text{empty})$ and $(\text{empty}, i)$ |
| **Self-Pairing Exclusion** | Single self-palindrome ("racecar") | Guard `otherIdx != i` and `curr.WordIndex != i` | Never produces self-pairing $(i, i)$ |
| **Pair of Identical Palindromes** | Words: `["racecar", "racecar"]` | Distinct indices $i=0, j=1$ | Produces $(0, 1)$ and $(1, 0)$ |
| **Complete Reversal Pairs** | `"abc"` and `"cba"` | Caught under Case 1 when $j = \text{end}$ | Produces $(i, j)$ and $(j, i)$ |
| **Zero Matches** | No words form palindromes | Prunes at first missing child edge | Returns empty result list |

---

---

### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)

#### Synthesis Drill: Trie vs. Balanced BST vs. Hash Table for Prefix Search
- **Hash Table:** Cannot perform prefix queries without testing all $26^L$ combinations.
- **BST:** Prefix search requires finding lower bound and traversing; $O(L \log N)$.
- **Trie:** Prefix search depends strictly on query length $L$, running in $O(L)$ independent of corpus size $N$. Essential for autocomplete, spelling checkers, and Bitwise Max-XOR searches.


## 2. 🎯 GUIDED PRACTICE: Architectural Patterns & Techniques

### Pattern 1: Shortest Root Greedy Early-Exit ([LeetCode 648])

When replacing words in a sentence with their shortest dictionary root:
1. Build a Trie containing all roots.
2. For each token in the sentence, walk down the Trie character by character.
3. **Early Exit Rule:** As soon as `node.IsEnd == true`, return the prefix immediately! Continuing deeper would only find longer, redundant roots.
4. If a character is missing or the walk terminates without hitting `IsEnd`, return the original word untouched.

```csharp
private string FindShortestRoot(TrieNode root, string word)
{
    TrieNode curr = root;
    for (int i = 0; i < word.Length; i++)
    {
        int idx = word[i] - 'a';
        if (curr.Children[idx] == null) return word; // No root matches
        
        curr = curr.Children[idx]!;
        if (curr.IsEnd)
        {
            return word.Substring(0, i + 1); // Shortest root found!
        }
    }
    return word;
}
```

---

### Pattern 2: Reverse Trie Node Structure for Palindrome Pairs

To support $O(N \cdot L^2)$ Palindrome Pair detection, each `TrieNode` must store:
1. `WordIndex`: The index of the word that terminates at this node ($-1$ if no word terminates here).
2. `PalindromeRest`: A list of word indices for all words that pass through this node whose **remaining prefix (from index 0 to current position)** is a palindrome!

```csharp
public sealed class PalindromeTrieNode
{
    public readonly PalindromeTrieNode?[] Children = new PalindromeTrieNode?[26];
    public int WordIndex = -1;
    
    // Caches indices of words whose remaining prefix forms a palindrome
    public readonly List<int> PalindromeRest = new();
}
```

#### Why cache `PalindromeRest` during insertion?
When querying with a shorter word $S_1$, $S_1$ will run out of characters while descending down the branch. Instead of traversing the entire subtree to find matching words, we read `node.PalindromeRest` in **$O(1)$ time**!

---

## 3. 💻 PRODUCTION IMPLEMENTATION: Clean C# Code

Below is the complete, high-performance, industrial-strength C# solution for both capstone problems.

### Part A: Shortest Root Replacer ([LeetCode 648])

```csharp
using System;
using System.Collections.Generic;
using System.Text;

namespace AdvancedDSA.Trees
{
    public sealed class WordReplacer
    {
        private sealed class TrieNode
        {
            public readonly TrieNode?[] Children = new TrieNode?[26];
            public bool IsEnd;
        }

        public string ReplaceWords(IList<string> dictionary, string sentence)
        {
            if (dictionary == null || dictionary.Count == 0 || string.IsNullOrEmpty(sentence))
            {
                return sentence;
            }

            // 1. Build Root Trie
            TrieNode root = new();
            foreach (string word in dictionary)
            {
                TrieNode curr = root;
                foreach (char c in word)
                {
                    int idx = c - 'a';
                    curr.Children[idx] ??= new TrieNode();
                    curr = curr.Children[idx]!;
                }
                curr.IsEnd = true;
            }

            // 2. Process sentence tokens with zero allocation StringBuilder
            string[] tokens = sentence.Split(' ');
            StringBuilder sb = new(sentence.Length);

            for (int t = 0; t < tokens.Length; t++)
            {
                if (t > 0) sb.Append(' ');

                string token = tokens[t];
                TrieNode curr = root;
                int replaceLen = -1;

                for (int i = 0; i < token.Length; i++)
                {
                    int idx = token[i] - 'a';
                    if (idx < 0 || idx >= 26 || curr.Children[idx] == null)
                    {
                        break; // No prefix match
                    }

                    curr = curr.Children[idx]!;
                    if (curr.IsEnd)
                    {
                        replaceLen = i + 1; // Shortest root found!
                        break;
                    }
                }

                if (replaceLen != -1)
                {
                    sb.Append(token, 0, replaceLen);
                }
                else
                {
                    sb.Append(token);
                }
            }

            return sb.ToString();
        }
    }
}
```

---

### Part B: Reverse Trie Palindrome Pair Solver ([LeetCode 336])

```csharp
using System;
using System.Collections.Generic;

namespace AdvancedDSA.Trees
{
    public sealed class PalindromePairFinder
    {
        private sealed class TrieNode
        {
            public readonly TrieNode?[] Children = new TrieNode?[26];
            public int WordIndex = -1;
            public readonly List<int> PalindromeRest = new();
        }

        public IList<IList<int>> PalindromePairs(string[] words)
        {
            List<IList<int>> results = new();
            if (words == null || words.Length < 2) return results;

            TrieNode root = new();

            // 1. Insert all words in REVERSE into the Trie
            for (int i = 0; i < words.Length; i++)
            {
                string word = words[i];
                TrieNode curr = root;

                for (int j = word.Length - 1; j >= 0; j--)
                {
                    // If the remaining prefix word[0..j] is a palindrome, record index i
                    if (IsPalindrome(word, 0, j))
                    {
                        curr.PalindromeRest.Add(i);
                    }

                    int idx = word[j] - 'a';
                    curr.Children[idx] ??= new TrieNode();
                    curr = curr.Children[idx]!;
                }

                curr.WordIndex = i;
                curr.PalindromeRest.Add(i); // Empty remainder is a palindrome!
            }

            // 2. For each word, search forward in the reverse Trie
            for (int i = 0; i < words.Length; i++)
            {
                string word = words[i];
                TrieNode curr = root;

                for (int j = 0; j < word.Length; j++)
                {
                    // Case 2: |word| > |other|
                    // We hit a terminal node, and remaining suffix word[j..end] is a palindrome!
                    if (curr.WordIndex != -1 && curr.WordIndex != i && IsPalindrome(word, j, word.Length - 1))
                    {
                        results.Add(new int[] { i, curr.WordIndex });
                    }

                    int idx = word[j] - 'a';
                    if (curr.Children[idx] == null)
                    {
                        curr = null;
                        break;
                    }
                    curr = curr.Children[idx]!;
                }

                if (curr == null) continue;

                // Case 1 & Case 3: |word| <= |other|
                // Our word finished. All words with palindrome remainders cached at this node match!
                foreach (int otherIdx in curr.PalindromeRest)
                {
                    if (otherIdx != i)
                    {
                        results.Add(new int[] { i, otherIdx });
                    }
                }
            }

            return results;
        }

        /// <summary>
        /// Zero-allocation two-pointer palindrome check.
        /// </summary>
        private static bool IsPalindrome(string s, int left, int right)
        {
            while (left < right)
            {
                if (s[left] != s[right]) return false;
                left++;
                right--;
            }
            return true;
        }
    }
}
```

---

## 4. ⚡ HARDWARE & RUNTIME ARCHITECTURE: Cache, Memory & CLR Deep Dive

### 4.1 Substring Allocations vs `ReadOnlySpan<char>`

In Palindrome Pairs, verifying palindromic slices is in the **critical inner loop**.
A standard junior implementation does:
```csharp
if (IsPalindrome(word.Substring(0, j + 1))) ... // BAD!
```
- `word.Substring()` allocates a new `System.String` on the managed heap every time.
- For $N = 30,000$ and $L = 10$, this creates up to **300,000 heap objects**, causing tens of megabytes of memory churn and triggering GC Gen 0 sweeps.
- **The High-Performance Fix:** Pass index bounds `(string s, int left, int right)` or slice using `ReadOnlySpan<char>`:
  ```csharp
  ReadOnlySpan<char> span = word.AsSpan(left, length);
  ```
  `ReadOnlySpan<char>` is a `ref struct` residing purely on the CPU stack. It performs **zero heap allocations** and maps directly into L1 CPU cache!

---

### 4.2 String Interning in .NET

In dictionary engines processing massive sentences, many tokens repeat frequently (e.g. `"the"`, `"and"`, `"of"`).
- .NET maintains an **Intern Pool** (`string.Intern(str)`).
- When a string is interned, the CLR checks whether an identical character sequence exists in the internal hashtable. If it does, it returns the existing pointer.
- Comparing two interned strings is reduced to a **single pointer equality check (`ReferenceEquals`) in 1 CPU cycle**, avoiding character-by-character comparisons!

---

## 5. 🧩 LEETCODE LAB: Canonical Problems & Step-by-Step Breakdown

### Problem 1: [LeetCode 648] Replace Words

**Difficulty:** Medium | **Frequency:** High (Amazon, Uber)

#### Problem Statement
In English, we have what we call a **root**, which can be followed by some other word to form another longer word. For example, when the root `"an"` is followed by `"other"`, we can form `"another"`.

Given a `dictionary` of roots and a `sentence` containing words separated by spaces, replace all successors in the sentence with the root forming it. If a successor can be replaced by more than one root, replace it with the **shortest** root.

#### Complexity Analysis:
- **Time Complexity:**
  - Building Trie: $O(D \cdot L_{\text{root}})$ where $D$ is the number of dictionary roots.
  - Sentence Processing: $O(S)$ where $S$ is the total number of characters in the sentence.
  - Total Time: $O(D \cdot L + S)$ — optimal linear time.
- **Space Complexity:** $O(D \cdot L \times 26)$ for Trie storage.

---

### Problem 2: [LeetCode 336] Palindrome Pairs

**Difficulty:** Hard | **Frequency:** Top 10 Advanced String Problems (Airbnb, Meta, Google, Apple)

#### Problem Statement
Given a list of unique words, return all pairs of **distinct** indices `(i, j)` in the given list, so that the concatenation of the two words `words[i] + words[j]` is a palindrome.

#### Edge Case Walkthrough: The Empty String `""`
Suppose `words = ["bat", "tab", "cat", ""]`:
1. The empty string `""` has length 0. It is a self-palindrome.
2. For any word $W$ that is itself a palindrome (e.g. `"racecar"`):
   - `"" + "racecar"` is a palindrome! (Pair: `[emptyIdx, racecarIdx]`).
   - `"racecar" + ""` is a palindrome! (Pair: `[racecarIdx, emptyIdx]`).
3. Handled automatically:
   - When inserting `""`, root's `WordIndex = emptyIdx` and `PalindromeRest` includes `emptyIdx`.
   - When querying `"racecar"`, `IsPalindrome("racecar", 0, len-1) == true`, so at root we pair with `emptyIdx`!

#### Complexity Analysis:
- **Time Complexity:**
  - Insertion: For each word of length $L$, we check $L$ prefixes for palindrome properties: $L \times O(L) = O(L^2)$ per word. Total Insert: $O(N \cdot L^2)$.
  - Search: For each word of length $L$, we check $L$ suffixes: $O(L^2)$ per word. Total Search: $O(N \cdot L^2)$.
  - Total Time: $\Theta(N \cdot L^2)$. For $N = 30,000, L = 5 \implies \approx 7.5 \times 10^5$ operations (passes in $\approx 200\text{ ms}$).
- **Space Complexity:** $O(N \cdot L \times 26)$ for Trie nodes and cached index lists.

---

## 6. ⚠️ COMMON PITFALLS & ERROR LOG: Production Bug Audits

### Bug 1: Self-Pairing Bug in Palindrome Pairs
- **Symptom:** Pair `(i, i)` is returned (e.g. `["a"]` returns `[[0, 0]]`).
- **Root Cause:** Forgetting to guard index comparisons:
  ```csharp
  if (curr.WordIndex != -1 && curr.WordIndex != i) ...
  ```
- **Fix:** Always ensure `curr.WordIndex != i` and `otherIdx != i`.

### Bug 2: Missing the Shortest Root Constraint in Replace Words
- **Symptom:** `"cattle"` is replaced by `"catt"` instead of `"cat"`.
- **Root Cause:** Continuing the Trie traversal after hitting an `IsEnd = true` node.
- **Fix:** Terminate immediately on the first `IsEnd == true` node encountered.

### Bug 3: String Allocation Thrashing during Palindrome Verification
- **Symptom:** Memory Limit Exceeded (MLE) or high garbage collection pauses.
- **Root Cause:** Calling `word.Substring(0, j + 1)` inside the palindrome check.
- **Fix:** Use two-pointer index bounds `(string s, int left, int right)` directly over the original string.

---

## 7. 🎯 DAILY CHECKPOINT QUESTIONS: Active Recall & Spoken Defense

### Checkpoint 1: Palindrome Pairs Complexity Derivation
**Question:** Derive why Reverse Trie matching achieves $O(N \cdot L^2)$ time for Palindrome Pairs, compared to $O(N^2 \cdot L)$ for brute force. Under what conditions could brute force theoretically outperform Trie?
<details>
<summary><b>View Architectural Answer</b></summary>

- **Brute Force:** There are $N(N - 1)$ pairs. For each pair, checking whether $S_i + S_j$ is a palindrome takes $O(2L)$ time:
  $$\text{Total Time} = O(N^2 \cdot L)$$
- **Reverse Trie:** We process each word of length $L$ independently against the Trie. Checking if a slice of length $k$ is a palindrome takes $O(k)$ time. Doing this across all slices of length $0 \dots L$ takes $\sum_{k=1}^L O(k) = O(L^2)$ per word.
  $$\text{Total Time} = O(N \cdot L^2)$$
- **When Brute Force Wins:** If $L \gg N$ (e.g. $N = 3$ words of length $L = 1,000,000$), $N^2 \cdot L = 9 \times 10^6$, whereas $N \cdot L^2 = 3 \times 10^{12}$! The Trie approach is optimal when $N \gg L$ (millions of short words), which matches virtually all production dictionaries.
</details>

---

### Checkpoint 2: Architectural Retrospective: When to Use Which Tree?
**Question:** Across Weeks 13 and 14, we mastered Plain BSTs, AVL Trees, Red-Black Trees, Classical Tries, and Bitwise Tries. Summarize the single primary decision criteria for selecting each.
<details>
<summary><b>View Architectural Answer</b></summary>

1. **Plain BST:** Simple educational prototypes; never use in production due to $O(N)$ degeneration.
2. **AVL Tree:** Read-intensive ordered dictionaries where lookup speed is paramount ($H \le 1.44 \log_2 N$).
3. **Red-Black Tree:** Write-intensive ordered collections (.NET `SortedSet`, Linux CFS) where rotation counts must be strictly bounded ($\le 2$ on insert, $\le 3$ on delete).
4. **Classical Trie:** String dictionaries requiring prefix matching, autocomplete, or spatial grid pruning in $O(L)$ time independent of corpus size $N$.
5. **Bitwise Binary Trie:** Pairwise integer XOR optimization, prefix XOR subarrays, and network IP CIDR routing tables in fixed 31/32-step operations.
</details>

---

### Checkpoint 3: Zero-Allocation Palindrome Verification
**Question:** How does using .NET `ReadOnlySpan<char>` or two-pointer bounds prevent garbage collection thrashing in high-frequency string processing?
<details>
<summary><b>View Architectural Answer</b></summary>

A `System.String` in .NET is an immutable reference type stored on the managed garbage-collected heap. Slicing with `s.Substring()` allocates a new heap object, object header, and copied character buffer.
In contrast:
1. Two-pointer indexing operates directly on the immutable character buffer without allocating anything.
2. `ReadOnlySpan<char>` is a `ref struct` that lives exclusively on the CPU stack. Slicing a span merely updates an interior memory pointer and a length integer (16 bytes total on stack). It creates **zero GC pressure**, avoids cache thrashing, and executes within L1 cache registers.
</details>

---

### Daily Mastery Checklist
- [x] Solved [LeetCode 648] Replace Words with greedy early-exit Trie prefix search.
- [x] Mastered all 3 length disparity cases in [LeetCode 336] Palindrome Pairs.
- [x] Implemented Reverse Trie with cached `PalindromeRest` index lists.
- [x] Optimized string slice verification using zero-allocation two-pointer checks.
- [x] Completed the comprehensive Week 14 Architectural Retrospective across all balanced and digital search tree models.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 098 (Week 14)` |
| **Title** | Week 14 — Day 98: Week 14 Timed Synthesis & Advanced Trie Drill |
| **Phase / Week** | Phase 04 Bst And Advanced Trees — Week 14 Self Balancing Trees Avl Red Black |
| **Direct Prerequisite** | [day-097-maximum-xor-pair-array-bitwise-binary-trie](day-097-maximum-xor-pair-array-bitwise-binary-trie.md) |
| **Primary Concrete Artifacts** | `PalindromeTrieNode`, `WordReplacer`, `TrieNode`, `PalindromePairFinder` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `PalindromeTrieNode`, `WordReplacer`, `TrieNode`, `PalindromePairFinder`.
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
| **Baseline Comparison** | Benchmark custom `PalindromeTrieNode`, `WordReplacer`, `TrieNode`, `PalindromePairFinder` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use B-tree / flat node-block fanout (e.g., 16–64 keys per cache-aligned node) or compressed Radix/Patricia Trie to reduce pointer chasing and memory footprint.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
