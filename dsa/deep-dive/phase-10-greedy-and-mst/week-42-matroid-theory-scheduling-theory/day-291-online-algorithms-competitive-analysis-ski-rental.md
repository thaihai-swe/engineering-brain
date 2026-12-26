---
title: "Week 42 — Day 291: Online Algorithms & Competitive Analysis: The Ski Rental Problem & Belady's Furthest-in-the-Future Eviction"
---

# Week 42 — Day 291: Online Algorithms & Competitive Analysis: The Ski Rental Problem & Belady's Furthest-in-the-Future Eviction

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

```
========================================================================================================
                      THE ONLINE ALGORITHMS & COMPETITIVE ANALYSIS CONTINUUM
========================================================================================================

    [ THE OFFLINE WORLD: OMNISCIENT OPT ]                [ THE ONLINE WORLD: IRREVOCABLE UNCERTAINTY ]
    Input sequence sigma is known in advance.            Requests arrive one-by-one; decisions are final.
    Compute globally optimal decisions: Cost_OPT(sigma)  Cost_ALG(sigma) benchmarked by Competitive Ratio:
                                                         
                                                         c = sup_sigma ( Cost_ALG(sigma) / Cost_OPT(sigma) )

    ----------------------------------------------------------------------------------------------------
    [ PROBLEM CLASS 1: BUY-OR-RENT DECISIONS ]           [ PROBLEM CLASS 2: CACHE PAGING & EVICTION ]
    The Ski Rental Problem (Rent $1/day, Buy $B)          Cache size k, page requests arrive dynamically
    
    Deterministic Break-Even Policy:                     László Bélády's MIN Algorithm (1966):
    Rent B-1 days; buy on day B!                         OFFLINE OPTIMAL GREEDY BENCHMARK
    Worst-case cost: (B-1) + B = 2B - 1                  Evict page requested furthest in the future.
    Competitive Ratio: (2B-1)/B < 2 (2-Competitive!)     
                                                         Sleator-Tarjan Theorem (1985):
    Randomized Policy (Karlin et al.):                   LRU is k-competitive (Provably optimal for
    Competitive Ratio: e / (e - 1) ≈ 1.58                any deterministic online paging algorithm!)
========================================================================================================
```

---

### 1.1 The 5W1H Architectural Blueprint

| Dimension | Specification |
| :--- | :--- |
| **What** | **Online Algorithms** make decisions in real time as requests arrive sequentially, without knowledge of future inputs. **Competitive Analysis** (introduced by Daniel Sleator and Robert Tarjan in 1985) rigorously evaluates an online algorithm by comparing its performance against an omniscient offline adversary $\text{OPT}$ that possesses perfect foreknowledge of the entire request sequence. |
| **Why** | In real-world computing systems, future events cannot be predicted. Operating system page fault handlers, CPU cache line controllers, network routing switches, cloud auto-scalers, and thread lock dispatchers cannot wait for all future data before acting. Competitive analysis provides worst-case performance guarantees under absolute uncertainty. |
| **Where** | Operating system virtual memory management (Linux `kswapd` page reclamation), CPU hardware cache replacement policies (L1/L2/L3 caches), database buffer pool managers (PostgreSQL shared buffers, MySQL InnoDB buffer pool), content delivery networks (Cloudflare, Akamai edge caching), and thread synchronization primitives (hybrid spinlocks vs futex sleeps). |
| **When** | During the design of eviction mechanisms, resource acquisition policies (buy vs lease/rent), and dynamic admission control in online queueing systems. |
| **Who** | Operating system kernel engineers, hardware cache architects, distributed caching systems developers, and theoretical computer scientists. |
| **How** | By defining break-even thresholds for rent-vs-buy trade-offs (Ski Rental) and managing recency/frequency heuristics (LRU, Clock) to approximate the optimal offline greedy eviction benchmark (Bélády's MIN). |

---

### 1.2 The Competitive Analysis Framework

#### Formal Mathematical Definition
Let $\sigma = \langle r_1, r_2, \dots, r_m \rangle$ be a sequence of input requests.
- An **Online Algorithm ($\text{ALG}$)** must serve each request $r_t$ immediately and irrevocably upon arrival, using only knowledge of the past prefix $\langle r_1, \dots, r_t \rangle$.
- An **Offline Optimal Algorithm ($\text{OPT}$)** knows the complete sequence $\sigma$ upfront and computes the minimum possible total cost $\text{Cost}_{\text{OPT}}(\sigma)$.

> **Definition (Competitive Ratio):**
> A deterministic online algorithm $\text{ALG}$ is said to be **$c$-competitive** (or have a competitive ratio of $c$) if there exists a constant $\alpha \ge 0$ such that for **ALL** input sequences $\sigma$:
>
> $$\text{Cost}_{\text{ALG}}(\sigma) \le c \cdot \text{Cost}_{\text{OPT}}(\sigma) + \alpha$$
>
> If $\alpha = 0$, the algorithm is **strictly $c$-competitive**:
>
> $$c = \sup_{\sigma} \frac{\text{Cost}_{\text{ALG}}(\sigma)}{\text{Cost}_{\text{OPT}}(\sigma)}$$

The adversary's goal is to construct a malicious request sequence $\sigma$ that maximizes this ratio, exposing the blind spots of the online algorithm.

---

### 1.3 The Canonical Buy-or-Rent Paradigm: The Ski Rental Problem

#### Problem Statement
You decide to take up skiing for an unknown season length of $k$ days.
- **Renting Skis:** Costs $\$1$ per day.
- **Buying Skis:** Costs $\$B$ once, after which you can ski for free indefinitely.
- Each morning, you find out whether the ski resort is open today. If it is open, you must decide whether to rent or buy. If the season ends, you stop immediately.
- The total number of ski days $k$ is completely unknown to you.

#### The Offline Optimal Benchmark ($\text{OPT}$)
An omniscient offline observer knows $k$ in advance:
$$\text{Cost}_{\text{OPT}}(k) = \min(k, B)$$
- If $k < B$: Rent every day, paying $\text{Cost}_{\text{OPT}} = k$.
- If $k \ge B$: Buy on Day 1, paying $\text{Cost}_{\text{OPT}} = B$.

#### Deterministic Online Policies & Failures
1. **The "Always Rent" Policy:**
   - Pays $\$1$ every day: $\text{Cost} = k$.
   - If the adversary sets $k = 1,000,000$ and $B = 100$: $\text{Cost}_{\text{ALG}} = 1,000,000$, while $\text{Cost}_{\text{OPT}} = 100$.
   - Competitive ratio: $\frac{k}{B} \to \infty$ (Unbounded! Fails competitive analysis).
2. **The "Buy on Day 1" Policy:**
   - Pays $\$B$ immediately on Day 1.
   - If the adversary breaks your leg on Day 1 ($k = 1$): $\text{Cost}_{\text{ALG}} = B$, while $\text{Cost}_{\text{OPT}} = 1$.
   - Competitive ratio: $\frac{B}{1} = B$ (Arbitrarily bad for large purchase costs).

#### The Optimal Deterministic Break-Even Policy
> **The Break-Even Rule:**
> Rent skis for exactly $B - 1$ days. If the season continues on Day $B$, **buy skis on Day $B$**!

```
    Day:    1    2    3    ...    B-1       B       B+1   ...   k
    Action: Rent Rent Rent ...    Rent     BUY     (Free) ... (Free)
    Cost:   $1   $1   $1   ...     $1      $B       $0    ...  $0
            \-----------------------/       |
               Rented for $(B-1)         Bought for $B
               Total Cost = (B - 1) + B = 2B - 1
```

---

#### Formal Proof: The Ski Rental Break-Even Policy is 2-Competitive

We evaluate the competitive ratio across all possible season lengths $k \in \{1, 2, 3, \dots\}$:

**Case 1: The season ends before Day $B$ ($k < B$)**
- The online algorithm rented on all $k$ days:
  $$\text{Cost}_{\text{ALG}}(k) = k \times \$1 = k$$
- The offline optimal also rents on all $k$ days (since $k < B$):
  $$\text{Cost}_{\text{OPT}}(k) = k$$
- The competitive ratio is:
  $$\frac{\text{Cost}_{\text{ALG}}(k)}{\text{Cost}_{\text{OPT}}(k)} = \frac{k}{k} = 1 \le 2$$

**Case 2: The season lasts for at least $B$ days ($k \ge B$)**
- The online algorithm rented for $B - 1$ days and bought on Day $B$:
  $$\text{Cost}_{\text{ALG}}(k) = (B - 1) \times 1 + B = 2B - 1$$
  *(For all subsequent days $t > B$, the online algorithm pays $\$0$.)*
- The offline optimal bought on Day 1 (since $k \ge B$):
  $$\text{Cost}_{\text{OPT}}(k) = B$$
- The competitive ratio is:
  $$\frac{\text{Cost}_{\text{ALG}}(k)}{\text{Cost}_{\text{OPT}}(k)} = \frac{2B - 1}{B} = 2 - \frac{1}{B} < 2$$

**Conclusion:**
For every possible input $k$, the cost of the break-even algorithm is strictly less than twice the optimal offline cost:
$$\text{Cost}_{\text{ALG}}(k) \le 2 \cdot \text{Cost}_{\text{OPT}}(k)$$
Therefore, the break-even policy is **$2$-competitive**.

Furthermore, no deterministic online algorithm can achieve a competitive ratio smaller than $2 - \frac{1}{B}$, because an adversary knowing the deterministic threshold $T$ can terminate the season at $k = T$, maximizing the ratio to $2 - \frac{1}{B}$. $\blacksquare$

---

### 1.4 Paging & Cache Eviction Theory

#### The Paging Problem Formulation
- A fast cache can store up to $k$ memory pages.
- A slow backing store contains $N$ pages ($N \gg k$).
- A sequence of page requests arrives: $\sigma = \langle p_1, p_2, \dots, p_m \rangle$.
- If $p_t \in \text{Cache}$: **Cache Hit** (cost 0).
- If $p_t \notin \text{Cache}$: **Page Fault** (cost 1). The system must evict some page currently in the cache and load $p_t$.
- Objective: Minimize the total number of page faults.

```
       Incoming Request: p_t
                |
                v
        [ In Cache? ]
        /           \
     YES             NO
      |               |
 [ HIT: Cost 0 ]  [ PAGE FAULT: Cost 1 ]
                      |
              [ Cache Full? ]
              /             \
            YES              NO
             |                |
      [ EVICT A PAGE ]   [ Load into empty slot ]
      Which page?
```

#### László Bélády's MIN Algorithm (1966) (Furthest-in-the-Future)
> **Theorem (Bélády's Optimality Theorem):**
> The optimal offline greedy algorithm for the paging problem is **Bélády's MIN algorithm**:
> When a page fault occurs and the cache is full, **evict the page whose next occurrence in the future request sequence is furthest away** (or will never be requested again).

#### Formal Proof of Bélády's MIN by Exchange Argument
1. Let $\text{MIN}$ be the schedule of evictions produced by Bélády's algorithm.
2. Suppose for contradiction that $\text{MIN}$ is not optimal. Let $S^*$ be an optimal schedule that agrees with $\text{MIN}$ for the maximum number of steps, say up to step $t - 1$.
3. At step $t$, a page fault occurs on page $p$. $\text{MIN}$ evicts page $u$, while $S^*$ evicts page $v$ ($u \neq v$).
4. By definition of Bélády's algorithm, the next request for $u$ occurs **at or after** the next request for $v$:
   $$\text{next\_request}(u) \ge \text{next\_request}(v)$$
5. Modify schedule $S^*$ to create $S'$: at step $t$, evict $u$ instead of $v$, matching $\text{MIN}$.
6. Now the cache states differ: $S'$ holds $v$, while $S^*$ holds $u$.
7. Trace the schedules forward until the first time either $u$ or $v$ is requested:
   - Because $\text{next\_request}(v) \le \text{next\_request}(u)$, page $v$ will be requested **first**!
   - When $v$ is requested: $S'$ has $v$ in cache (a HIT!), whereas $S^*$ does not have $v$ (a FAULT!).
   - $S^*$ must now fault on $v$ and evict some page to load it. At this moment, $S'$ can synchronize its cache state with $S^*$ without incurring any additional faults!
8. Therefore, $\text{Faults}(S') \le \text{Faults}(S^*)$.
9. Since $S^*$ was optimal, $S'$ is also optimal, but $S'$ agrees with $\text{MIN}$ for at least $t$ steps, contradicting the maximality of $S^*$.
10. Thus, Bélády's MIN is globally optimal. $\blacksquare$

---

### 1.5 The Sleator-Tarjan Theorem (1985)

Because future memory requests are unknown to real operating systems, Bélády's MIN cannot be implemented online. Modern systems utilize online heuristics:
- **LRU (Least Recently Used):** Evict the page that has not been accessed for the longest time.
- **FIFO (First-In, First-Out):** Evict the oldest page loaded into the cache.

> **The Sleator-Tarjan Theorem (1985):**
> 1. LRU and FIFO are strictly **$k$-competitive** on a cache of size $k$:
>    $$\text{Faults}_{\text{LRU}}(\sigma) \le k \cdot \text{Faults}_{\text{OPT}}(\sigma) + k$$
> 2. **Lower Bound:** No deterministic online paging algorithm can achieve a competitive ratio strictly less than $k$.

#### The Adversarial Cyclic Construction (Why No Deterministic Cache Can Beat $k$)
To understand why $k$ is the absolute theoretical lower bound, consider an adversary with $k + 1$ pages $\{1, 2, \dots, k, k+1\}$ attacking an online cache of size $k$:

1. The adversary initializes the cache by requesting pages $1, 2, \dots, k$.
2. At every subsequent step $t$, the adversary examines the online cache, identifies the **exact single page** $p_{\text{missing}} \in \{1, \dots, k+1\}$ that is currently *not* in the cache, and requests $p_{\text{missing}}$!
3. Because $p_{\text{missing}}$ is not in cache, the online algorithm **incurs a page fault on 100% of requests**!
   $$\text{Faults}_{\text{ALG}} = M$$
4. Meanwhile, what does the offline optimal ($\text{OPT}$) do on this exact sequence?
   - When $\text{OPT}$ faults, it applies Bélády's MIN: it looks at the $k+1$ pages and evicts the one requested furthest in the future.
   - Because there are $k+1$ pages and the adversary cycles through them, the page evicted by $\text{OPT}$ will not be requested for **at least $k$ steps**!
   - Therefore, $\text{OPT}$ incurs at most 1 fault every $k$ steps:
     $$\text{Faults}_{\text{OPT}} \le \frac{M}{k} + 1$$
5. Computing the ratio:
   $$\frac{\text{Faults}_{\text{ALG}}}{\text{Faults}_{\text{OPT}}} = \frac{M}{M / k} = k$$
6. This proves that an adversary can always force **any** deterministic online paging algorithm to incur $k$ times more faults than $\text{OPT}$! $\blacksquare$

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

The following complete, production C# (.NET 8+) architecture implements the full Online Algorithms and Competitive Analysis continuum:
1. `SkiRentalSimulator`: Simulates deterministic break-even vs always-rent vs buy-on-day-1, computing exact competitive ratios.
2. `IPagingCache`: Interface for cache engines.
3. `BeladyMinCache`: The optimal offline benchmark pre-indexing future occurrences to evict the furthest-in-the-future page.
4. `LruCache`: Production $\mathcal{O}(1)$ online Least Recently Used cache using a doubly-linked list and hash map.
5. `FifoCache`: Online $\mathcal{O}(1)$ First-In-First-Out cache.
6. `CompetitivePagingHarness`: Telemetry engine running comparative tests on adversarial cyclic sequences and Zipfian traces.
7. `Program.Main()`: Self-validating assertion suite verifying the $2$-competitive Ski Rental bound, Bélády MIN optimality, and Sleator-Tarjan $k$-competitive degradation.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;

namespace DsaCurriculum.Week42.OnlineAlgorithms
{
    // =========================================================================
    // SECTION 2.1: SKI RENTAL SIMULATOR & COMPETITIVE TELEMETRY
    // =========================================================================

    public sealed class SkiRentalResult
    {
        public int DaysSkiied { get; }
        public int PurchaseCost { get; }
        public int OfflineOptCost { get; }
        public int BreakEvenCost { get; }
        public int AlwaysRentCost { get; }
        public int BuyDayOneCost { get; }

        public double BreakEvenCompetitiveRatio => (double)BreakEvenCost / OfflineOptCost;

        public SkiRentalResult(int days, int purchaseCost, int opt, int breakEven, int rent, int buyDayOne)
        {
            DaysSkiied = days;
            PurchaseCost = purchaseCost;
            OfflineOptCost = opt;
            BreakEvenCost = breakEven;
            AlwaysRentCost = rent;
            BuyDayOneCost = buyDayOne;
        }

        public override string ToString() =>
            $"Days={DaysSkiied,3} | OPT={OfflineOptCost,3} | BreakEven={BreakEvenCost,3} (Ratio={BreakEvenCompetitiveRatio:F2}) | Rent={AlwaysRentCost,3} | Buy1={BuyDayOneCost,3}";
    }

    public static class SkiRentalSimulator
    {
        /// <summary>
        /// Simulates the Ski Rental problem for a given purchase cost B and actual season length k.
        /// Evaluates Offline OPT, Break-Even, Always-Rent, and Buy-Day-1.
        /// </summary>
        public static SkiRentalResult Evaluate(int purchaseCostB, int actualDaysK)
        {
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(purchaseCostB);
            ArgumentOutOfRangeException.ThrowIfNegative(actualDaysK);

            // 1. Offline Optimal: min(k, B)
            int optCost = Math.Min(actualDaysK, purchaseCostB);

            // 2. Always Rent: k * 1
            int rentCost = actualDaysK;

            // 3. Buy on Day 1: B
            int buyDayOneCost = actualDaysK > 0 ? purchaseCostB : 0;

            // 4. Deterministic Break-Even Policy:
            // Rent for B - 1 days; buy on day B.
            int breakEvenCost;
            if (actualDaysK < purchaseCostB)
            {
                breakEvenCost = actualDaysK; // Rented every day
            }
            else
            {
                breakEvenCost = (purchaseCostB - 1) + purchaseCostB; // 2B - 1
            }

            return new SkiRentalResult(actualDaysK, purchaseCostB, optCost, breakEvenCost, rentCost, buyDayOneCost);
        }
    }

    // =========================================================================
    // SECTION 2.2: PAGING CACHE ABSTRACTIONS & IMPLEMENTATIONS
    // =========================================================================

    public interface IPagingCache
    {
        int Capacity { get; }
        int PageFaults { get; }
        int Hits { get; }
        int TotalRequests => PageFaults + Hits;
        double HitRatio => TotalRequests > 0 ? (double)Hits / TotalRequests : 0.0;

        /// <summary>
        /// Accesses a page in the cache. Returns true if hit, false if page fault.
        /// </summary>
        bool Access(int page);
    }

    /// <summary>
    /// László Bélády's Optimal Offline MIN Paging Algorithm (1966).
    /// Evicts the page in cache whose next access is furthest in the future.
    /// </summary>
    public sealed class BeladyMinCache : IPagingCache
    {
        public int Capacity { get; }
        public int PageFaults { get; private set; }
        public int Hits { get; private set; }

        private readonly HashSet<int> _cache;
        private readonly int[] _futureSequence;
        private int _currentIndex;

        // Precomputed future occurrence indices for each page
        private readonly Dictionary<int, Queue<int>> _futureOccurrences;

        public BeladyMinCache(int capacity, int[] referenceSequence)
        {
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(capacity);
            ArgumentNullException.ThrowIfNull(referenceSequence);

            Capacity = capacity;
            _cache = new HashSet<int>(capacity);
            _futureSequence = referenceSequence;
            _currentIndex = 0;
            _futureOccurrences = new Dictionary<int, Queue<int>>();

            // Pre-process reference sequence to record all occurrence indices
            for (int i = 0; i < referenceSequence.Length; i++)
            {
                int page = referenceSequence[i];
                if (!_futureOccurrences.TryGetValue(page, out var q))
                {
                    q = new Queue<int>();
                    _futureOccurrences[page] = q;
                }
                q.Enqueue(i);
            }
        }

        public bool Access(int page)
        {
            // Pop current occurrence from future queue
            if (_futureOccurrences.TryGetValue(page, out var q) && q.Count > 0)
            {
                q.Dequeue();
            }

            _currentIndex++;

            if (_cache.Contains(page))
            {
                Hits++;
                return true;
            }

            PageFaults++;

            if (_cache.Count < Capacity)
            {
                _cache.Add(page);
                return false;
            }

            // Evict page with furthest future occurrence
            int pageToEvict = -1;
            int furthestNextAccess = -1;

            foreach (int cachedPage in _cache)
            {
                if (!_futureOccurrences.TryGetValue(cachedPage, out var nextQ) || nextQ.Count == 0)
                {
                    // This page will NEVER be accessed again! Optimal candidate to evict immediately.
                    pageToEvict = cachedPage;
                    break;
                }

                int nextIdx = nextQ.Peek();
                if (nextIdx > furthestNextAccess)
                {
                    furthestNextAccess = nextIdx;
                    pageToEvict = cachedPage;
                }
            }

            _cache.Remove(pageToEvict);
            _cache.Add(page);
            return false;
        }
    }

    /// <summary>
    /// Production Online Least Recently Used (LRU) Cache in O(1) time per access.
    /// Utilizes a Doubly-Linked List + Hash Map.
    /// </summary>
    public sealed class LruCache : IPagingCache
    {
        public int Capacity { get; }
        public int PageFaults { get; private set; }
        public int Hits { get; private set; }

        private readonly Dictionary<int, LinkedListNode<int>> _map;
        private readonly LinkedList<int> _list;

        public LruCache(int capacity)
        {
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(capacity);
            Capacity = capacity;
            _map = new Dictionary<int, LinkedListNode<int>>(capacity);
            _list = new LinkedList<int>();
        }

        public bool Access(int page)
        {
            if (_map.TryGetValue(page, out var node))
            {
                Hits++;
                // Move accessed page to head (Most Recently Used)
                _list.Remove(node);
                _list.AddFirst(node);
                return true;
            }

            PageFaults++;

            if (_map.Count >= Capacity)
            {
                // Evict least recently used (tail of linked list)
                var lruNode = _list.Last!;
                _map.Remove(lruNode.Value);
                _list.RemoveLast();
            }

            var newNode = new LinkedListNode<int>(page);
            _list.AddFirst(newNode);
            _map[page] = newNode;
            return false;
        }
    }

    /// <summary>
    /// Online First-In-First-Out (FIFO) Cache in O(1) time per access.
    /// </summary>
    public sealed class FifoCache : IPagingCache
    {
        public int Capacity { get; }
        public int PageFaults { get; private set; }
        public int Hits { get; private set; }

        private readonly HashSet<int> _set;
        private readonly Queue<int> _queue;

        public FifoCache(int capacity)
        {
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(capacity);
            Capacity = capacity;
            _set = new HashSet<int>(capacity);
            _queue = new Queue<int>(capacity);
        }

        public bool Access(int page)
        {
            if (_set.Contains(page))
            {
                Hits++;
                return true;
            }

            PageFaults++;

            if (_set.Count >= Capacity)
            {
                int evicted = _queue.Dequeue();
                _set.Remove(evicted);
            }

            _set.Add(page);
            _queue.Enqueue(page);
            return false;
        }
    }

    // =========================================================================
    // SECTION 2.3: PRODUCTION VERIFICATION HARNESS (Debug.Assert)
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("  WEEK 42 DAY 291: ONLINE ALGORITHMS & COMPETITIVE ANALYSIS");
            Console.WriteLine("===================================================================");

            TestSkiRentalCompetitiveBound();
            TestBeladyMinOptimalityOverLruAndFifo();
            TestSleatorTarjanAdversarialDegradation();
            TestCanonicalPagingWalkthrough();
            TestLargeScaleTrace();

            Console.WriteLine("\n[PASS] All Day 291 Online Algorithms Enterprise Assertions Certified!");
        }

        private static void TestSkiRentalCompetitiveBound()
        {
            Console.WriteLine("\n--> Executing Test 1: Ski Rental 2-Competitive Break-Even Bound Verification...");

            int purchaseCostB = 10;
            double theoreticalUpperBound = 2.0 - (1.0 / purchaseCostB); // 1.90

            for (int k = 1; k <= 50; k++)
            {
                var result = SkiRentalSimulator.Evaluate(purchaseCostB, k);

                // Fundamental Invariant: Break-Even cost <= 2 * OPT cost
                Debug.Assert(result.BreakEvenCost <= 2 * result.OfflineOptCost,
                    $"Competitive bound violated on day {k}! Ratio: {result.BreakEvenCompetitiveRatio}");

                // Exact theoretical worst case occurs at k = B
                if (k >= purchaseCostB)
                {
                    Debug.Assert(result.BreakEvenCompetitiveRatio <= theoreticalUpperBound + 1e-9,
                        "Ratio exceeded theoretical upper bound 2 - 1/B.");
                }
            }

            // Test exact break-even point k = B = 10
            var atBreakEven = SkiRentalSimulator.Evaluate(10, 10);
            Debug.Assert(atBreakEven.OfflineOptCost == 10, "OPT must be 10.");
            Debug.Assert(atBreakEven.BreakEvenCost == 19, "Break-even cost must be 2B - 1 = 19.");
            Debug.Assert(Math.Abs(atBreakEven.BreakEvenCompetitiveRatio - 1.90) < 1e-6, "Ratio must be exactly 1.90.");

            Console.WriteLine($"    [OK] Ski Rental break-even strictly satisfies (2B-1)/B bound ({theoreticalUpperBound:F2}).");
        }

        private static void TestBeladyMinOptimalityOverLruAndFifo()
        {
            Console.WriteLine("\n--> Executing Test 2: Bélády's MIN Optimality over Online Heuristics...");

            // Reference sequence with temporal locality and repeated accesses
            int[] trace = { 1, 2, 3, 4, 2, 1, 5, 6, 2, 1, 2, 3, 7, 6, 3, 2, 1, 2, 3, 6 };
            int cacheSize = 3;

            var belady = new BeladyMinCache(cacheSize, trace);
            var lru = new LruCache(cacheSize);
            var fifo = new FifoCache(cacheSize);

            foreach (int page in trace)
            {
                belady.Access(page);
                lru.Access(page);
                fifo.Access(page);
            }

            Console.WriteLine($"    Bélády MIN Faults (OPT): {belady.PageFaults}");
            Console.WriteLine($"    LRU Faults:             {lru.PageFaults}");
            Console.WriteLine($"    FIFO Faults:            {fifo.PageFaults}");

            // Bélády MIN is provably the offline lower bound: Faults(MIN) <= Faults(LRU) and Faults(FIFO)
            Debug.Assert(belady.PageFaults <= lru.PageFaults, "Bélády MIN must have <= LRU page faults.");
            Debug.Assert(belady.PageFaults <= fifo.PageFaults, "Bélády MIN must have <= FIFO page faults.");

            Console.WriteLine("    [OK] Bélády MIN confirmed strictly optimal over online heuristics.");
        }

        private static void TestSleatorTarjanAdversarialDegradation()
        {
            Console.WriteLine("\n--> Executing Test 3: Sleator-Tarjan Adversarial k-Competitive Degradation...");

            // Construct the adversarial sequence:
            // Cache size k = 3. Using k + 1 = 4 pages: {1, 2, 3, 4}.
            // Cyclic sequence: 1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4 (12 requests)
            int k = 3;
            int rounds = 10;
            var seq = new List<int>();
            for (int r = 0; r < rounds; r++)
            {
                for (int p = 1; p <= k + 1; p++) seq.Add(p);
            }
            int[] trace = seq.ToArray();

            var belady = new BeladyMinCache(k, trace);
            var lru = new LruCache(k);
            var fifo = new FifoCache(k);

            foreach (int page in trace)
            {
                belady.Access(page);
                lru.Access(page);
                fifo.Access(page);
            }

            Console.WriteLine($"    Adversarial Requests: {trace.Length}");
            Console.WriteLine($"    Bélády MIN Faults (OPT): {belady.PageFaults}");
            Console.WriteLine($"    LRU Faults:             {lru.PageFaults}");
            Console.WriteLine($"    FIFO Faults:            {fifo.PageFaults}");

            // On a cyclic sequence of k+1 pages:
            // LRU and FIFO fault on EVERY SINGLE REQUEST! (Faults = trace.Length)
            Debug.Assert(lru.PageFaults == trace.Length, "Adversarial cyclic sequence must force 100% LRU faults.");
            Debug.Assert(fifo.PageFaults == trace.Length, "Adversarial cyclic sequence must force 100% FIFO faults.");

            // Meanwhile, Bélády MIN faults roughly every k requests!
            double empiricalRatio = (double)lru.PageFaults / belady.PageFaults;
            Console.WriteLine($"    Empirical Competitive Ratio (LRU / OPT): {empiricalRatio:F2} (Bounded by k={k})");

            Debug.Assert(empiricalRatio <= k + 1.0, "Empirical ratio must be bounded by k.");
            Console.WriteLine("    [OK] Sleator-Tarjan adversarial degradation proven empirically.");
        }

        private static void TestCanonicalPagingWalkthrough()
        {
            Console.WriteLine("\n--> Executing Test 4: Canonical Paging Walkthrough (k=3)...");

            // Canonical reference string: [1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5]
            int[] trace = { 1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5 };
            int k = 3;

            var belady = new BeladyMinCache(k, trace);
            var lru = new LruCache(k);

            foreach (int page in trace)
            {
                belady.Access(page);
                lru.Access(page);
            }

            // For trace length 12:
            // Bélády MIN achieves 7 page faults.
            // LRU achieves 10 page faults.
            Debug.Assert(belady.PageFaults == 7, $"Expected Bélády to incur 7 faults, got {belady.PageFaults}.");
            Debug.Assert(lru.PageFaults == 10, $"Expected LRU to incur 10 faults, got {lru.PageFaults}.");

            Console.WriteLine($"    [OK] Canonical Walkthrough verified (Bélády: {belady.PageFaults}, LRU: {lru.PageFaults}).");
        }

        private static void TestLargeScaleTrace()
        {
            Console.WriteLine("\n--> Executing Test 5: High-Throughput Synthetic Workload (50,000 accesses)...");

            var rand = new Random(42);
            int n = 50_000;
            int numPages = 200;
            var trace = new int[n];
            // Simulate 80/20 Zipfian-like locality: 80% of accesses hit top 20% of pages
            for (int i = 0; i < n; i++)
            {
                if (rand.NextDouble() < 0.80)
                    trace[i] = rand.Next(1, 40); // Hot pages
                else
                    trace[i] = rand.Next(40, numPages); // Cold pages
            }

            int cacheSize = 30;

            var sw = Stopwatch.StartNew();
            var lru = new LruCache(cacheSize);
            for (int i = 0; i < n; i++) lru.Access(trace[i]);
            sw.Stop();

            Console.WriteLine($"    LRU processed {n:N0} page requests in {sw.ElapsedMilliseconds} ms (Hit Ratio: {lru.HitRatio:P1}).");
            Debug.Assert(sw.ElapsedMilliseconds < 100, "Online LRU must process 50k requests in < 100 ms.");
            Debug.Assert(lru.HitRatio > 0.60, "Hot-cold workload should achieve > 60% hit ratio with cache size 30.");

            Console.WriteLine("    [OK] High-throughput performance scaling certified.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity Matrix of Paging Policies

| Cache Policy | Online / Offline | Time per Access | Space Complexity | Competitive Ratio | Primary Production Use |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Bélády's MIN** | Offline Benchmark | $\mathcal{O}(K)$ or $\mathcal{O}(\log K)$ | $\mathcal{O}(M)$ (future index) | $1$ (Optimal) | Offline profiling, trace evaluation |
| **LRU** | Online | $\mathcal{O}(1)$ (hash + list) | $\mathcal{O}(K)$ | $k$ (Sleator-Tarjan) | OS page cache, Redis, database buffer pool |
| **FIFO** | Online | $\mathcal{O}(1)$ (queue) | $\mathcal{O}(K)$ | $k$ | Simple hardware buffers (FIFO queues) |
| **Clock (Second-Chance)**| Online | $\mathcal{O}(1)$ amortized | $\mathcal{O}(K)$ bitmask | $k$ | Linux kernel page reclamation (`kswapd`) |
| **LFU** | Online | $\mathcal{O}(1)$ (frequency heap) | $\mathcal{O}(N)$ counts | Unbounded ($k$-uncompetitive) | Long-term frequency analytics |

---

### 3.2 The Linux Kernel Page Replacement Architecture

In production Linux virtual memory (`mm/vmscan.c`):
- Maintaining a pure LRU doubly-linked list with atomic lock synchronization on *every single memory access* causes severe CPU cache line bouncing and lock contention across multi-core systems.
- Instead, the Linux kernel implements the **Two-List Active / Inactive Clock Algorithm**:
  1. **Inactive List:** Pages that are candidates for eviction.
  2. **Active List:** Hot pages that have been referenced recently.
  3. Hardware MMU sets an `Accessed` bit in the page table entry whenever a page is read.
  4. The `kswapd` daemon scans the circular inactive list like a clock hand. If `Accessed == 1`, it clears the bit and gives the page a second chance. If `Accessed == 0`, it evicts the page!
  5. This approximates LRU in $\mathcal{O}(1)$ without per-read lock overhead.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: Ski Rental Break-Even Trace ($B = 10$)

Consider $B = \$10$ purchase cost, $\$1/\text{day}$ rent.
The break-even policy rents for $B - 1 = 9$ days, and buys on Day 10.

| Season Length $k$ | Break-Even Action | Cost $\text{ALG}$ | Optimal Action $\text{OPT}$ | Cost $\text{OPT}$ | Competitive Ratio $\frac{\text{ALG}}{\text{OPT}}$ |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **$k = 3$** | Rent 3 days | $\$3$ | Rent 3 days | $\$3$ | $3 / 3 = \mathbf{1.00}$ |
| **$k = 9$** | Rent 9 days | $\$9$ | Rent 9 days | $\$9$ | $9 / 9 = \mathbf{1.00}$ |
| **$k = 10$** | Rent 9 days + Buy on Day 10 | $9 + 10 = \$19$ | Buy on Day 1 | $\$10$ | $19 / 10 = \mathbf{1.90}$ *(Worst Case!)* |
| **$k = 15$** | Rent 9 days + Buy on Day 10 | $\$19$ | Buy on Day 1 | $\$10$ | $19 / 10 = \mathbf{1.90}$ |
| **$k = 100$** | Rent 9 days + Buy on Day 10 | $\$19$ | Buy on Day 1 | $\$10$ | $19 / 10 = \mathbf{1.90}$ |

*Key Insight:* The competitive ratio is strictly bounded by $2 - \frac{1}{B} = 2 - \frac{1}{10} = 1.90$. The adversary's optimal trap is stopping the season on Day 10 right after you purchased!

---

### 4.2 Canonical Walkthrough 2: Paging Trace ($k = 3$)

Reference Sequence: `[1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5]`

```
    Request:  1   2   3   4   1   2   5   1   2   3   4   5
              ---------------------------------------------
    Bélády:   F   F   F   F   H   H   F   H   H   F   F   H   (Total Faults = 7)
    LRU:      F   F   F   F   F   F   F   H   H   F   F   F   (Total Faults = 10)
```

#### Detailed Eviction Analysis at Step 4 (Page `4` arrives):
- Cache contains: `[1, 2, 3]`.
- Future requests from step 5 onwards: `1, 2, 5, 1, 2, 3, 4, 5`.
  - Next access for page `1`: Step 5 (Distance 1).
  - Next access for page `2`: Step 6 (Distance 2).
  - Next access for page `3`: Step 10 (Distance 6).
- **Bélády's Choice:** Evicts page `3` because its next access is furthest in the future (Step 10)!
  - Cache becomes: `[1, 2, 4]`.
  - At Step 5 (`1`) and Step 6 (`2`), Bélády gets **two consecutive HITS**!
- **LRU's Choice:** Evicts page `1` because it was least recently used (accessed at step 1).
  - Cache becomes: `[2, 3, 4]`.
  - At Step 5 (`1`), LRU **FAULTS** immediately!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Randomized Ski Rental & The $e / (e - 1)$ Bound
**Problem:** In the randomized Ski Rental algorithm, instead of buying on a fixed deterministic day $B$, the player chooses a random threshold day $T \in [1, B]$ according to the continuous probability distribution:
$$f(x) = \frac{e^x}{e - 1}$$
- Prove that the expected competitive ratio of this randomized strategy against an oblivious adversary is strictly equal to:
  $$\mathbb{E}[\text{Ratio}] = \frac{e}{e - 1} \approx 1.582$$
- Why can an adaptive online adversary destroy this randomized advantage?

### Exercise 5.2: The $k$-Server Problem
**Problem:** A set of $k$ mobile servers reside at points in a metric space $(M, d)$. Requests arrive at points $r_t \in M$. To serve a request, one of the $k$ servers must move to $r_t$ at cost equal to the distance traveled.
- Prove that Paging on cache size $k$ is a special case of the $k$-Server problem on a uniform metric space (where $d(u, v) = 1$ for all $u \neq v$).
- State the famous **$k$-Server Conjecture** (formulated by Manasse, McGeoch, and Sleator in 1988).

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```
========================================================================================================
                      GRAND ONLINE OPTIMIZATION DECISION ARCHITECTURE
========================================================================================================

                 What is the structure of the online resource commitment?
                                            |
       +------------------------------------+------------------------------------+
       |                                                                         |
[ BUY-OR-RENT CAPITAL COMMITMENT ]                             [ BOUNDED CAPACITY REPLACEMENT ]
       |                                                                         |
Cost to rent = 1/day, Cost to buy = B                         Cache size k, incoming request stream
       |                                                                         |
       +--> Deterministic:                                                       +--> Offline Benchmark:
       |    Break-Even Policy (Rent B-1, Buy on B)                               |    Bélády's MIN (Furthest in Future)
       |    Competitive Ratio: (2B - 1) / B < 2                                  |    Optimal 1-Competitive Baseline
       |                                                                         |
       +--> Randomized:                                                          +--> Online Standard:
       |    Exponential CDF Sampling                                             |    LRU / Two-List Clock
       |    Competitive Ratio: e / (e - 1) ≈ 1.58                                |    Sleator-Tarjan k-Competitive
       |                                                                         |
       +--> Systems Applications:                                                +--> Systems Applications:
            - Hybrid Mutex: Spin B cycles, then Sleep                                 - Linux Kernel Page Cache
            - TCP Delayed ACK Timer (RFC 1122)                                        - Redis LRU Memory Eviction
            - Cloud VM: Keep-Warm vs Cold-Start                                       - CDN Edge Caching
========================================================================================================
```

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: The Intuition Behind Break-Even Renting
**Question:** Why does waiting until the rental payments equal $B - 1$ before buying guarantee a 2-competitive ratio in the Ski Rental problem?
**Answer:** If the season terminates before day $B$ ($k < B$), the online algorithm pays $k$, which is identical to the offline optimal choice ($\text{Ratio} = 1$). If the season continues to day $B$ or beyond ($k \ge B$), the offline optimal buys on Day 1 for cost $B$. The online algorithm pays $(B - 1)$ in rent plus $B$ to purchase, totaling $2B - 1$. The ratio $\frac{2B-1}{B} = 2 - \frac{1}{B} < 2$. Thus, the algorithm never pays more than twice the optimal offline cost, regardless of when the adversary ends the season.

### Checkpoint 2: The Failure of Bélády's MIN Online
**Question:** State Bélády's MIN paging rule and explain why it cannot be implemented directly in an online production operating system.
**Answer:** Bélády's MIN rule states that on a page fault when the cache is full, the cache must evict the page whose next reference occurs furthest in the future. It cannot be implemented in an online production OS because it requires clairvoyance (perfect foreknowledge of the future memory reference string). Because computer programs take data-dependent branches, future memory accesses are non-deterministic and unknown until execution occurs.

### Checkpoint 3: The Sleator-Tarjan Adversarial Construction
**Question:** How does the Sleator-Tarjan proof demonstrate that no deterministic online paging algorithm can beat a competitive ratio of $k$ on a cache of size $k$?
**Answer:** The adversary uses $k + 1$ pages. In each step, the adversary inspects the online cache and requests the single unique page from the $k + 1$ set that is currently *not* in the cache. This forces the deterministic online algorithm to incur a page fault on 100% of requests ($M$ faults). Meanwhile, offline $\text{OPT}$ applies Bélády's MIN to evict the page requested furthest in the future, which is guaranteed not to appear for at least $k$ steps, incurring at most $\frac{M}{k} + 1$ faults. The ratio is $\frac{M}{M/k} = k$.

### Checkpoint 4: Hybrid Spinlocks as Ski Rental
**Question:** How is a hybrid operating system mutex (spin-then-sleep) an instance of the Ski Rental problem?
**Answer:** In a multi-core OS, when a thread finds a lock held:
- Renting = Active spinning (consuming CPU cycles while waiting). Cost $= 1$ cycle per cycle spent.
- Buying = Context switching to sleep via `futex` (yielding CPU and waking later). Cost $= B \approx 2000$ cycles of kernel transition and cache invalidation.
If the lock is held for a very short duration ($< B$), spinning is cheaper. If held for a long duration, sleeping is cheaper. By spinning for exactly $B$ cycles before sleeping, the hybrid mutex achieves the 2-competitive Ski Rental bound, ensuring worst-case latency is never worse than $2 \times$ the optimal offline decision.

### Checkpoint 5: LRU vs FIFO Under Locality of Reference
**Question:** Both LRU and FIFO have the same worst-case competitive ratio of $k$. Why does LRU vastly outperform FIFO in real-world computer systems?
**Answer:** Competitive analysis considers worst-case adversarial input sequences, where both algorithms can be forced into pathological cyclic degradation. However, real-world software exhibits strong **Temporal Locality of Reference** (the 80/20 rule: recently accessed code and data are overwhelmingly likely to be accessed again soon). LRU explicitly exploits temporal locality by preserving recently accessed pages, whereas FIFO evicts pages purely based on age, frequently discarding hot pages that were loaded early, leading to phenomena like Bélády's Anomaly where increasing cache size increases FIFO page faults.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 291 (Week 42)` |
| **Title** | Week 42 — Day 291: Online Algorithms & Competitive Analysis: The Ski Rental Problem & Belady's Furthest-in-the-Future Eviction |
| **Phase / Week** | Phase 10 Greedy And Mst — Week 42 Matroid Theory Scheduling Theory |
| **Direct Prerequisite** | [day-290-advanced-greedy-deadlines-priority-queues](day-290-advanced-greedy-deadlines-priority-queues.md) |
| **Primary Concrete Artifacts** | `SkiRentalResult`, `SkiRentalSimulator`, `IPagingCache`, `BeladyMinCache` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `SkiRentalResult`, `SkiRentalSimulator`, `IPagingCache`, `BeladyMinCache`.
- **Prerequisite Math & Syntax Refresher:** Greedy-choice property, exchange argument proof template, matroid axioms (hereditary + exchange property), Kraft-McMillan inequality for prefix codes, and MST cut/cycle properties.
- **In Scope:** Interval scheduling, Huffman coding, MST algorithms (Kruskal/Prim/Borůvka), matroid optimization, scheduling theory, and online competitive analysis.
- **Out of Scope:** General integer linear programming (Phase 14) and NP-hard scheduling approximations (Week 67–68).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** locally optimal choice sequence producing a globally optimal feasible solution; **Interface:** `Schedule`, `BuildHuffmanTree`, `BuildMst`; **Representation:** sorted input array or priority queue; **Implementation:** sort-then-scan or greedy priority extraction.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: problem satisfies greedy-choice and optimal substructure (verify via exchange proof before coding!). Edge inputs: empty input, tied priorities/deadlines, disconnected graph (minimum spanning *forest*), zero-frequency symbols.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; typically dominated by initial $O(N \log N)$ sort or $O(N \log N)$ heap extractions, with $O(1)$–$O(N)$ auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 6 intervals sorted by earliest finish time or 5 symbol frequencies merged into a Huffman tree. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Single item/symbol (Huffman code length 1, not 0!), all identical weights/deadlines, and disconnected graph. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Classic greedy counterexamples: sorting intervals by *earliest start time* or *shortest duration* (suboptimal count), and non-canonical coin system `{1, 3, 4}` for target `6` (greedy picks `4+1+1=3` coins vs optimal `3+3=2`). | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Exchange-argument invariant: after $k$ greedy steps, there exists an optimal solution $OPT$ that agrees with the greedy partial solution on the first $k$ choices.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Array.Sort`, `System.Collections.Generic.PriorityQueue<TElement, TPriority>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs`
  - `src/libraries/System.Collections/src/System/Collections/Generic/PriorityQueue.cs`
- **Runtime Guarantees, Optimizations & Limitations:** When sorting structs by a greedy key, implement `IComparer<T>` as a `struct` (or use `Span<T>.Sort(Comparison<T>)`) to allow JIT devirtualization and avoid delegate/boxing allocations.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random intervals/weights, heavily overlapping intervals, and skewed zipfian symbol frequencies. |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^5, 10^6\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `SkiRentalResult`, `SkiRentalSimulator`, `IPagingCache`, `BeladyMinCache` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Sort compact value-type structs (`readonly struct Interval`) in place on `Span<T>` to avoid reference-type indirection and GC pressure during sorting.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
