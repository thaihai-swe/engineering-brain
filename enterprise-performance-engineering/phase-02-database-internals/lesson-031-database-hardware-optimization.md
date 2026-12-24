# **Lesson 31 — Database CPU & Hardware Optimization**

**Phase 02 — Advanced Database Internals Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Attribute             | Details                                                                  |
| --------------------- | ------------------------------------------------------------------------ |
| Lesson                | 31 of 104                                                                |
| Phase progress        | 11 of 12 lessons                                                         |
| Difficulty            | Advanced / Principal Engineer                                            |
| Database engines      | SQL Server, PostgreSQL, MySQL InnoDB                                     |
| Implementation        | MiniDB v0.10 → v0.11                                                     |
| Programming languages | Python, C, SQL                                                           |
| Engineering focus     | Hardware-aware database architecture                                     |
| Prerequisites         | Storage, indexing, buffer pool, execution, optimizer, MVCC, locking, WAL |

In Lessons 21–30, we studied how a relational database engine implements its major functional subsystems.

Today, we investigate how those subsystems interact with the physical hardware.

Two algorithms can have identical computational complexity, process the same number of rows and produce identical execution plans, yet exhibit dramatically different execution times.

Understanding why requires knowledge of CPU microarchitecture, memory hierarchy, cache locality, branch prediction, instruction-level parallelism, SIMD and NUMA.

**The central principle of this lesson is that modern database performance is determined not only by how much work an algorithm performs, but also by how efficiently that work maps onto hardware.**

# **1. Fundamental theory — Hardware-aware database engineering**

## **1.1 Database execution from SQL to silicon**

Today's focus is the relationship between database operators and the underlying hardware.

Consider this query:

```
SELECT SUM(amount_units)
FROM transactions
WHERE status = 1;
```

At the relational level, it contains three operations:

```
Scan
  → Filter
  → Aggregate
```

At the CPU level, it may require millions of:

```
Load status
Compare status
Evaluate conditional branch
Load amount
Add amount to accumulator
Advance memory address
Repeat
```

The physical efficiency of these operations depends on:

- How the rows are represented in memory.
- Whether the required data resides in CPU caches.
- Whether memory access is sequential or random.
- Whether conditional branches are predictable.
- Whether multiple instructions can execute simultaneously.
- Whether SIMD instructions can process multiple values together.
- Whether memory is attached to the local NUMA node.

## **1.2 Hardware latency hierarchy**

The following values are illustrative orders of magnitude for contemporary server hardware, not specifications for a particular processor.

### **Approximate hardware access latency**

L1 cache

**1 ns**

L2 cache

**4 ns**

L3 cache

**15 ns**

Local DRAM

**90 ns**

Remote NUMA DRAM

**160 ns**

NVMe random read

**80 µs**

HDD random read

**8 ms**

Logarithmic scale. Actual latency depends on architecture, access pattern, contention and storage configuration.

A database that avoids physical disk reads can still be slow because of inefficient DRAM access.

A database that fits entirely in DRAM can still be slow because of CPU cache misses.

A database that fits entirely in CPU cache can still be slow because of branch mispredictions, dependencies or synchronization.

## **1.3 Algorithmic complexity is not sufficient**

Consider two O(N) scans:

```
# Sequential accessfor i in range(n):    total += values[i]
```

```
# Random accessfor i in shuffled_indexes:    total += values[i]
```

Both process N elements.

However, the sequential scan can benefit from:

- Cache-line reuse.
- Hardware prefetching.
- Multiple outstanding memory requests.
- Vectorization.
- Predictable address generation.

The random scan may experience substantially more cache misses, TLB misses and memory stalls.

Big-O notation describes growth in abstract operations. It does not describe the cost of each operation on actual hardware.

# **2. CPU microarchitecture and mathematical foundations**

## **2.1 Modern CPU execution pipeline**

A simplified processor pipeline contains:

Conceptual out-of-order CPU pipeline. Exact stages vary across Intel, AMD and ARM processors.

## **2.2 CPU cycles, frequency and execution time**

Let:

- \\(I\\) = retired instruction count.
- \\(CPI\\) = average cycles per instruction.
- \\(f\\) = effective CPU frequency in cycles per second.

Then:

\\[ T\_{\text{CPU}}=\frac{I\times CPI}{f} \\]

Alternatively:

\\[ IPC=\frac{I}{C} \\]

\\[ CPI=\frac{1}{IPC} \\]

For a query executing 3 billion instructions at 3 GHz:

| Average IPC | CPU execution time |
| ----------- | ------------------ |
| 0.5         | 2 seconds          |
| 1           | 1 second           |
| 2           | 0.5 seconds        |
| 4           | 0.25 seconds       |

The instruction count is identical, but the execution time differs by up to eight times.

### **CPU execution-time calculator**

Retired instructions**3.0 billion**

Effective CPU frequency**3.0 GHz**

Instructions per cycle**1.5**

CPU execution time

# **0.667 s**

Cycles per instruction

# **0.667**

Single-core model using constant effective frequency and average IPC. Excludes off-CPU waiting.

## **2.3 Superscalar execution**

Modern processors can issue or execute multiple independent operations during a cycle.

For example:

```
ADD R1, R2
ADD R3, R4
LOAD R5, [A]
LOAD R6, [B]
```

These operations may overlap because they do not necessarily depend on each other's results.

This is called instruction-level parallelism, or ILP.

It differs from thread-level parallelism.

| Parallelism | Unit of concurrent work                    |
| ----------- | ------------------------------------------ |
| ILP         | Independent machine instructions           |
| SIMD        | Multiple data elements per instruction     |
| SMT         | Multiple hardware thread contexts per core |
| Multicore   | Multiple physical CPU cores                |
| Distributed | Multiple machines                          |

## **2.4 Dependency chains**

Consider:

```
sum += a[i];
```

Every addition depends on the previous value of `sum`.

```
sum0 → sum1 → sum2 → sum3 → sum4
```

A compiler or programmer may use multiple independent accumulators where arithmetic semantics permit:

```
uint64_t s0 = 0;
uint64_t s1 = 0;
uint64_t s2 = 0;
uint64_t s3 = 0;

size_t i = 0;

for (; i + 3 < n; i += 4) {
    s0 += a[i];
    s1 += a[i + 1];
    s2 += a[i + 2];
    s3 += a[i + 3];
}

uint64_t sum = s0 + s1 + s2 + s3;

for (; i < n; ++i) {
    sum += a[i];
}
```

### **Dependency chain versus independent accumulators**

For floating-point aggregates, reassociation can change rounding behavior. For financial calculations, overflow and exact numeric semantics must be preserved.

## **2.5 Out-of-order execution**

Out-of-order processors can execute ready instructions before earlier stalled instructions, while preserving architectural correctness.

Suppose an instruction waits for a DRAM load:

```
I1: Load account balance from DRAM
I2: Add two independent registers
I3: Compare independent values
I4: Use result of I1
```

The CPU may execute I2 and I3 while I1 is outstanding.

I4 must still wait for I1.

This ability is limited by resources such as the reorder buffer, load/store queues, execution ports and available independent work.

## **2.6 Latency versus throughput**

An operation can have a latency of four cycles but a throughput of one operation per cycle.

That means:

- A dependent chain may complete one operation every four cycles.
- Independent operations may sustain one operation every cycle.

Database algorithms should expose independent work where possible.

This explains why batched hash probes, vectorized filters and independent aggregate states can outperform traditional row-at-a-time execution.

# **3. Branch prediction and branchless execution**

## **3.1 Why database filters involve branches**

Consider a row-oriented filter:

```
for (size_t i = 0; i < n; ++i) {
    if (status[i] == 1) {
        sum += amount[i];
    }
}
```

At the machine-code level, a compiler might implement the conditional using a branch, a conditional move, a mask or SIMD instructions.

When a conditional branch is used, the processor predicts which instruction path will execute next.

Correct prediction allows the pipeline to continue efficiently.

Incorrect prediction requires speculative work to be discarded and instruction fetching to resume along the correct path.

## **3.2 Predictable versus unpredictable data**

### **Predicate selectivity and data ordering**

Sorted data — 50% selectivity

0

0

0

0

0

0

0

0

1

1

1

1

1

1

1

1

Random-looking data — 50% selectivity

0

1

1

0

1

0

0

1

0

1

0

1

1

0

0

1

Highly selective predicate

0

0

0

0

0

0

0

1

0

0

0

0

0

0

0

0

1 = predicate passes; 0 = predicate fails. Equal selectivity does not imply equal branch predictability.

Modern predictors learn sophisticated patterns, so even alternating values can become predictable.

Random independent outcomes near 50% selectivity are generally more challenging.

## **3.3 Branch misprediction cost**

A simplified model:

\\[ C\_{\text{branch penalty}} = N\_{\text{branches}}\times p\_{\text{miss}}\times P \\]

Where:

- \\(N\_{\text{branches}}\\) is the number of executed branches.
- \\(p\_{\text{miss}}\\) is the misprediction rate.
- \\(P\\) is the effective penalty in cycles.

For 100 million conditional branches and an assumed 15-cycle penalty:

| Misprediction rate | Additional modeled cycles | At 3 GHz |
| ------------------ | ------------------------- | -------- |
| 1%                 | 15 million                | 5 ms     |
| 5%                 | 75 million                | 25 ms    |
| 20%                | 300 million               | 100 ms   |
| 50%                | 750 million               | 250 ms   |

This is an additive approximation. Real processors can overlap some work, and penalties vary.

## **3.4 Two-bit saturating branch predictor**

A classical teaching model uses four states.

A simple implementation:

```
class TwoBitPredictor:    def __init__(self):        self.state = 1        self.branches = 0        self.misses = 0    def observe(self, taken: bool):        prediction = self.state >= 2        self.branches += 1        self.misses += prediction != taken        if taken:            self.state = min(3, self.state + 1)        else:            self.state = max(0, self.state - 1)    @property    def miss_rate(self):        return self.misses / max(1, self.branches)
```

This is a pedagogical model, not a simulation of a modern Intel, AMD or Apple branch predictor.

## **3.5 Branchless algorithms**

Instead of explicitly branching:

```
if (status[i] == 1) {
    sum += amount[i];
}
```

A branchless expression can use a mask:

```
uint64_t mask = 0 - (uint64_t)(status[i] == 1);

sum += ((uint64_t)amount[i]) & mask;
```

The mask becomes either:

```
00000000...00000000
```

or:

```
11111111...11111111
```

This can avoid an unpredictable conditional branch.

However, branchless code is not universally faster.

| Situation                           | Potentially preferable |
| ----------------------------------- | ---------------------- |
| Highly predictable branch           | Branch-based           |
| Expensive work rarely required      | Branch-based           |
| Unpredictable inexpensive predicate | Branchless             |
| Dense numeric filtering             | SIMD masking           |
| Complex variable-length operation   | Depends on workload    |

Branchless execution may perform work that a correctly predicted branch would have skipped.

Also, writing a branchless expression in C does not guarantee branchless machine code. The compiler determines the final instructions.

# **4. CPU caches and memory hierarchy**

## **4.1 Cache architecture**

CPU caches retain recently accessed memory closer to the execution core.

Illustrative topology. Actual cache sharing, inclusion policies and cache levels vary by processor.

Typical architectural characteristics:

| Level               | Illustrative capacity          | Scope                         |
| ------------------- | ------------------------------ | ----------------------------- |
| Registers           | Tens to hundreds of registers  | Execution core                |
| L1 instruction/data | Tens of KiB                    | Usually per core              |
| L2                  | Hundreds of KiB to several MiB | Core or core cluster          |
| L3 / LLC            | Several to hundreds of MiB     | Shared domain                 |
| DRAM                | GiB to TiB                     | Memory controller / NUMA node |

## **4.2 Cache lines**

Processors normally transfer memory between cache levels in cache-line units rather than individual application fields.

Many contemporary x86 processors use 64-byte cache lines. Other architectures may use different sizes.

Assume a 64-byte line and 8-byte integer values:

\\[ \frac{64}{8}=8 \\]

One cache-line fill can make eight adjacent integers available.

One 64-byte cache line containing eight 64-bit integers

V0

8 B

V1

8 B

V2

8 B

V3

8 B

V4

8 B

V5

8 B

V6

8 B

V7

8 B

Offset 0Offset 63

A sequential scan can use every value in that line.

A random lookup might use only one value before the line is evicted.

## **4.3 Spatial and temporal locality**

**Spatial locality:** accessing memory near a recently accessed address.

Examples include scanning a data page, traversing a contiguous array and reading a column vector.

**Temporal locality:** accessing the same memory again within a relatively short interval.

Examples include repeatedly visiting a B-tree root, accessing a frequently used hash bucket or updating a hot account.

Database design should exploit both.

## **4.4 Cache mapping and associativity**

Consider a cache with:

```
Capacity:       32 KiB
Cache line:     64 bytes
Associativity:  8 ways
```

The number of cache lines:

\\[ L=\frac{32768}{64}=512 \\]

The number of sets:

\\[ S=\frac{512}{8}=64 \\]

For a simplified conventional mapping:

\\[ \text{set}= \left\lfloor\frac{\text{address}}{64}\right\rfloor\bmod64 \\]

Each set can hold eight lines.

Addresses separated by 4096 bytes map to the same set under this simplified mapping.

This can cause conflict misses even when the total working set is smaller than the nominal cache capacity.

Actual processor indexing, hashing and replacement policies can be more complex.

## **4.5 The four categories of cache misses**

| Miss type  | Cause                           | Database example          |
| ---------- | ------------------------------- | ------------------------- |
| Compulsory | First access                    | Initial scan              |
| Capacity   | Working set exceeds cache       | Large hash join           |
| Conflict   | Competing cache-set mappings    | Unfavorable access stride |
| Coherence  | Another core invalidates a line | Shared counter updates    |

A database buffer-pool hit is not equivalent to a CPU-cache hit.

A SQL Server logical read, PostgreSQL shared-buffer hit or InnoDB buffer-pool hit can still involve many DRAM accesses.

## **4.6 Average memory access time — AMAT**

A hierarchical approximation is:

\\[ AMAT=t_1+m_1(t_2+m_2(t_3+m_3t_m)) \\]

Where the miss rates are conditional on reaching the corresponding level, and the times are incremental access costs.

Example:

```
L1 access: 1 ns
L1 miss rate: 10%

Additional L2 access: 4 ns
L2 conditional miss rate: 20%

Additional L3 access: 15 ns
L3 conditional miss rate: 30%

Additional DRAM access: 90 ns
```

\\[ AMAT=1+0.1(4+0.2(15+0.3(90))) \\]

\\[ AMAT=2.24\text{ ns} \\]

This model is particularly useful for understanding dependent memory accesses. It does not fully model overlapping cache misses or memory-level parallelism.

## **4.7 Cache misses per thousand instructions**

A common normalized hardware metric is MPKI:

\\[ MPKI=\frac{\text{cache misses}}{\text{retired instructions}}\times1000 \\]

Suppose:

```
Retired instructions: 2 billion
Last-level cache misses: 20 million
```

\\[ MPKI=10 \\]

MPKI can be more useful than a raw cache-miss count when comparing algorithms with different instruction counts.

Always identify the cache level and hardware event being measured.

# **5. Memory bandwidth, latency, TLB and huge pages**

## **5.1 Latency-bound versus bandwidth-bound workloads**

A dependent pointer traversal is often latency-bound.

```
index = next[index];
```

The next address cannot be determined until the previous load completes.

A sequential scan is more likely to become bandwidth-bound because the processor can issue many memory requests concurrently.

| Workload                      | Typical limiting resource   |
| ----------------------------- | --------------------------- |
| Random B-tree traversal       | Memory latency              |
| Large sequential column scan  | Memory bandwidth            |
| Hash table with random probes | Latency and bandwidth       |
| Complex expression evaluation | CPU execution throughput    |
| Shared atomic counter         | Coherence and serialization |
| Durable payment commit        | WAL persistence latency     |

These are starting hypotheses, not universal classifications.

## **5.2 Memory-level parallelism**

Suppose DRAM latency is 100 ns and each memory request transfers 64 bytes.

With only one outstanding request:

\\[ BW=\frac{64}{100\times10^{-9}} =640\text{ MB/s} \\]

With 16 independent outstanding requests:

\\[ BW\_{\text{ideal}}=16\times640 =10.24\text{ GB/s} \\]

The actual result is limited by memory channels, controller capacity, queue depth and access patterns.

This is why independent hash probes or batched index lookups can outperform a serial pointer chase.

## **5.3 Bandwidth-bound scan time**

\\[ T\_{\min}=\frac{D}{BW} \\]

For a 32 GiB scan:

| Effective bandwidth | Idealized scan time |
| ------------------- | ------------------- |
| 10 GiB/s            | 3.2 s               |
| 25 GiB/s            | 1.28 s              |
| 50 GiB/s            | 0.64 s              |
| 100 GiB/s           | 0.32 s              |

Adding more cores cannot indefinitely accelerate a scan once shared memory bandwidth is saturated.

## **5.4 Virtual memory translation**

Applications operate on virtual addresses.

The processor must translate them into physical addresses.

\#chatgpt-mermaid-\_r_65u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_65u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_65u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_65u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_65u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_65u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_65u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_65u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_65u\_ p{margin:0;}#chatgpt-mermaid-\_r_65u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_65u\_ .label text,#chatgpt-mermaid-\_r_65u\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ .node rect,#chatgpt-mermaid-\_r_65u\_ .node circle,#chatgpt-mermaid-\_r_65u\_ .node ellipse,#chatgpt-mermaid-\_r_65u\_ .node polygon,#chatgpt-mermaid-\_r_65u\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .rough-node .label text,#chatgpt-mermaid-\_r_65u\_ .node .label text,#chatgpt-mermaid-\_r_65u\_ .image-shape .label,#chatgpt-mermaid-\_r_65u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_65u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .rough-node .label,#chatgpt-mermaid-\_r_65u\_ .node .label,#chatgpt-mermaid-\_r_65u\_ .image-shape .label,#chatgpt-mermaid-\_r_65u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_65u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_65u\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65u\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65u\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_65u\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_65u\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_65u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_65u\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_65u\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_65u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_65u\_ .icon-shape,#chatgpt-mermaid-\_r_65u\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_65u\_ .icon-shape p,#chatgpt-mermaid-\_r_65u\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_65u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_65u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_65u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_65u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_65u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_65u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_65u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_65u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_65u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .node rect,#chatgpt-mermaid-\_r_65u\_ .node circle,#chatgpt-mermaid-\_r_65u\_ .node ellipse,#chatgpt-mermaid-\_r_65u\_ .node polygon,#chatgpt-mermaid-\_r_65u\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_65u\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_65u\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_65u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Virtual addressTLB hit?Physical addressPage table walkValid mapping?Populate TLBPage fault or accessexceptionCache or DRAM accessYesNoYesNo

The Translation Lookaside Buffer, or TLB, caches address translations.

A TLB miss does not necessarily imply a page fault or disk I/O. The required mapping may already exist in memory.

## **5.5 TLB reach**

\\[ \text{TLB reach}= \text{number of entries}\times\text{page size} \\]

For an illustrative 512-entry TLB:

| Page size | Nominal translation coverage |
| --------- | ---------------------------- |
| 4 KiB     | 2 MiB                        |
| 16 KiB    | 8 MiB                        |
| 2 MiB     | 1 GiB                        |
| 1 GiB     | 512 GiB                      |

Actual processors have separate translation structures and entry capacities for different page sizes.

Huge pages can reduce TLB pressure for large database memory allocations.

## **5.6 Database pages are not operating-system pages**

| Structure            | Typical example                 |
| -------------------- | ------------------------------- |
| CPU cache line       | 64 bytes on many x86 CPUs       |
| OS base page         | 4 KiB on many Linux/x86 systems |
| SQL Server data page | 8 KiB                           |
| PostgreSQL data page | 8 KiB by default                |
| InnoDB data page     | 16 KiB by default               |
| Linux huge page      | Commonly 2 MiB on x86           |

These units serve different purposes.

An InnoDB 16 KiB database page does not imply that the operating system uses 16 KiB virtual memory pages.

## **5.7 Huge-page trade-offs**

| Benefit                                       | Potential cost                         |
| --------------------------------------------- | -------------------------------------- |
| Fewer TLB misses                              | Memory allocation constraints          |
| Larger translation coverage                   | Internal fragmentation                 |
| Reduced page-table overhead                   | Operational complexity                 |
| Potentially improved large-buffer performance | Memory compaction or allocation delays |

Explicit huge pages and transparent huge pages are different mechanisms.

Do not enable or disable either universally across all database products. Follow the guidance for the exact database version, operating system and workload.

## **5.8 Memory alignment**

A naturally aligned 64-bit value typically starts at an address divisible by eight.

```
#include <stdint.h>

uint64_t values[1024];
```

Alignment can affect:

- SIMD load/store behavior.
- Cache-line crossing.
- Atomic-operation requirements.
- Compiler vectorization.
- False sharing.

Modern x86 processors can handle many unaligned accesses efficiently, but crossing cache-line or page boundaries can increase cost. Other architectures have different rules.

# **6. NUMA architecture and cache coherence**

## **6.1 Uniform versus non-uniform memory access**

In a Uniform Memory Access architecture, memory access characteristics are approximately uniform across processors.

In a Non-Uniform Memory Access architecture, or NUMA, a processor can access memory attached to another NUMA node, but that access may have higher latency and lower effective bandwidth.

### **Two-node NUMA server**

Remote memory access crosses an interconnect. NUMA nodes do not necessarily correspond one-to-one with physical CPU sockets.

## **6.2 NUMA latency model**

Let:

- \\(p_r\\) = proportion of remote DRAM accesses.
- \\(L_l\\) = local memory latency.
- \\(L_r\\) = remote memory latency.

Then:

\\[ L\_{\text{average}}=(1-p_r)L_l+p_rL_r \\]

### **NUMA memory-latency calculator**

Remote memory accesses**40%**

Local memory latency**90 ns**

Remote memory latency**160 ns**

Average DRAM latency

# **118.0 ns**

Increase over local-only access

# **31.1%**

Illustrative latency model; excludes caching, interconnect contention and overlapping requests.

## **6.3 First-touch memory allocation**

On Linux under common default NUMA policies, physical memory is often allocated on the node of the CPU that first faults the page into memory.

This creates an important initialization issue.

```
Thread on NUMA node 0 initializes 100 GiB.
    ↓
Most physical pages may be allocated on node 0.
    ↓
Workers on node 1 process the same allocation.
    ↓
Remote memory traffic increases.
```

Parallel initialization, explicit memory policies or interleaving can change placement.

However, memory placement should be coordinated with thread scheduling and the database engine's own NUMA architecture.

## **6.4 NUMA-aware database design**

A NUMA-aware database may partition:

| Component            | Possible partitioning strategy             |
| -------------------- | ------------------------------------------ |
| Worker schedulers    | Per NUMA node                              |
| Memory allocators    | Node-local arenas                          |
| Buffer pools         | Node-local partitions                      |
| Lock tables          | Hash partitions                            |
| Hash joins           | Worker-local or node-local partitions      |
| Aggregate states     | Local partial aggregation                  |
| Transaction counters | Local counters with periodic consolidation |

The objective is to reduce remote memory traffic and shared-cache-line contention.

## **6.5 Cache coherence**

Multiple CPU cores can cache copies of the same physical memory.

If one core modifies a cache line, the system must ensure other cores do not continue using stale copies in violation of the architecture's coherence guarantees.

A classical teaching protocol is MESI.

| State         | Meaning                                        |
| ------------- | ---------------------------------------------- |
| M — Modified  | Exclusive dirty copy                           |
| E — Exclusive | Exclusive clean copy                           |
| S — Shared    | Clean copy potentially present in other caches |
| I — Invalid   | Copy cannot be used                            |

Modern processors may implement variants such as MESIF or MOESI.

## **6.6 MESI example**

### **Two cores modifying a shared cache line**

1\. Core 0 reads the line

Core 0

### **E**

Core 1

### **I**

2\. Core 1 reads the same line

Core 0

### **S**

Core 1

### **S**

3\. Core 0 writes

Core 0

### **M**

Core 1

### **I**

4\. Core 1 requests write ownership

Core 0

### **I**

Core 1

### **M**

Simplified MESI state transitions for one line. Real coherence protocols include additional states and transient conditions.

Cache coherence is distinct from memory consistency.

Coherence governs the ordering and visibility of operations on a particular memory location. Memory consistency defines broader ordering guarantees across memory operations.

## **6.7 False sharing**

Suppose two database workers maintain separate counters.

```
struct Counters {
    _Atomic uint64_t worker0;
    _Atomic uint64_t worker1;
};
```

Logically, they are independent variables.

Physically, they may reside in the same cache line.

### **False sharing versus isolated counters**

Before — both counters share one cache line

W0

W1

Other bytes

Repeated ownership transfers

After — counters occupy separate cache lines

W0

Padding

W1

Padding

Separate lines reduce false sharing, assuming the actual hardware cache-line size and alignment match the layout.

A possible C11 implementation for a 64-byte-line machine:

```
#include <stdatomic.h>
#include <stdint.h>

typedef struct {
    _Alignas(64) _Atomic uint64_t value;
} PaddedCounter;

_Static_assert(
    sizeof(PaddedCounter) >= 64,
    "Counter separation is insufficient"
);
```

False sharing is particularly relevant to database statistics, lock partitions, scheduler queues, transaction counters and parallel aggregate states.

Padding is not free: it increases memory consumption and can reduce cache capacity for other data.

# **7. SIMD, vectorized execution and data layout**

## **7.1 Scalar versus SIMD processing**

SIMD means Single Instruction, Multiple Data.

A scalar instruction operates on one value at a time.

A SIMD instruction can operate on several packed values.

### **Scalar and 256-bit SIMD addition**

Scalar — one 64-bit addition

10

\+

1

\=

11

SIMD — four 64-bit additions in one vector operation

10

20

30

40

\+

1

2

3

4

\=

11

22

33

44

## **7.2 SIMD instruction families**

| Instruction family   | Nominal vector width     | Platform           |
| -------------------- | ------------------------ | ------------------ |
| SSE2                 | 128 bits                 | x86                |
| AVX2                 | 256 bits                 | x86                |
| AVX-512              | 512 bits                 | Supported x86 CPUs |
| NEON / Advanced SIMD | 128 bits                 | ARM                |
| SVE / SVE2           | Implementation-dependent | Supported ARM CPUs |

The number of lanes is:

\\[ L=\frac{\text{vector width}}{\text{element width}} \\]

| Vector width | 32-bit lanes | 64-bit lanes |
| ------------ | ------------ | ------------ |
| 128 bits     | 4            | 2            |
| 256 bits     | 8            | 4            |
| 512 bits     | 16           | 8            |

SIMD speedup is not necessarily equal to the number of lanes.

Loads, stores, shuffles, reductions, masks, dependencies, memory bandwidth and processor frequency all affect performance.

## **7.3 Database operators suitable for SIMD**

| Operator            | Potential SIMD application        |
| ------------------- | --------------------------------- |
| Filter              | Compare multiple values           |
| Projection          | Evaluate arithmetic expressions   |
| Aggregate           | Partial sums, minima and maxima   |
| Hashing             | Compute several hashes            |
| Dictionary decoding | Decode packed identifiers         |
| Compression         | Encode/decode blocks              |
| Bitmap operations   | Combine predicate masks           |
| Sorting             | Compare and exchange small groups |
| Join                | Batched key comparison            |

Variable-length strings, complex collations, pointer-heavy structures and irregular control flow can make vectorization more difficult.

## **7.4 Vectorized execution is not synonymous with SIMD**

From Lesson 25, we already know the distinction between tuple-at-a-time and batch execution.

```
Row execution:

next()
  → next()
  → next()
```

```
Vectorized execution:

next_batch(1024)
  → filter batch
  → aggregate batch
```

Batch execution can improve performance even without explicit SIMD by reducing:

- Function-call overhead.
- Interpreter dispatch.
- Repeated operator setup.
- Branches.
- Metadata access.
- Materialization overhead.

SIMD is a hardware execution technique. Vectorized query execution is an execution-engine architecture.

A vectorized database can use both scalar and SIMD kernels.

## **7.5 Array of Structures versus Structure of Arrays**

Consider a banking transaction with eight 64-bit fields.

```
typedef struct {
    int64_t transaction_id;
    int64_t account_id;
    int64_t amount_units;
    int64_t status;
    int64_t timestamp;
    int64_t merchant_id;
    int64_t currency_id;
    int64_t channel_id;
} Transaction;
```

The structure occupies 64 bytes on a conventional layout.

### **Array of Structures — AoS**

```
Transaction transactions[N];
```

### **Structure of Arrays — SoA**

```
typedef struct {
    int64_t *transaction_id;
    int64_t *account_id;
    int64_t *amount_units;
    int64_t *status;
    int64_t *timestamp;
    int64_t *merchant_id;
    int64_t *currency_id;
    int64_t *channel_id;
} Transactions;
```

### **Row-oriented and column-oriented memory layouts**

AoS — fields belonging to the same row are adjacent

R0

ID

Acct

Amt

St

Time

Mer

Cur

Ch

R1

ID

Acct

Amt

St

Time

Mer

Cur

Ch

R2

ID

Acct

Amt

St

Time

Mer

Cur

Ch

SoA — values belonging to the same column are adjacent

ID

R0

R1

R2

R3

R4

R5

Acct

R0

R1

R2

R3

R4

R5

Amt

R0

R1

R2

R3

R4

R5

St

R0

R1

R2

R3

R4

R5

Time

R0

R1

R2

R3

R4

R5

Mer

R0

R1

R2

R3

R4

R5

Cur

R0

R1

R2

R3

R4

R5

Ch

R0

R1

R2

R3

R4

R5

Highlighted fields are the only ones required by a filtered SUM(amount) query.

## **7.6 Cache-line utilization mathematics**

Suppose we process 100 million 64-byte rows and require only an 8-byte amount and an 8-byte status.

AoS logical memory footprint:

\\[ D\_{\text{AoS}}=100000000\times64=6.4\text{ GB} \\]

SoA required columns:

\\[ D\_{\text{SoA}}=100000000\times16=1.6\text{ GB} \\]

Idealized data-volume reduction:

\\[ \frac{6.4}{1.6}=4 \\]

If status is encoded using one byte:

\\[ D\_{\text{SoA compact}}=100000000\times9=0.9\text{ GB} \\]

The theoretical reduction becomes approximately 7.11 times.

This is a logical layout calculation. Actual DRAM traffic depends on caching, predicate selectivity, prefetching and memory access behavior.

## **7.7 Interactive layout calculator**

### **Memory-layout scan cost model**

Rows**100 million**

Full row width**64 bytes**

Required column bytes per row**9 bytes**

Effective memory bandwidth**40 GB/s**

**AoS**

6.40 GB · 160.0 ms

**SoA**

0.90 GB · 22.5 ms

Idealized traffic reduction

# **7.11×**

Assumes a complete scan, no compression, no cache reuse and identical effective bandwidth.

## **7.8 Late materialization**

A column-oriented engine can evaluate predicates before fetching all requested columns.

```
Read status column
    ↓
Build selection vector
    ↓
Read amounts for selected positions
    ↓
Aggregate
```

A selection vector might contain:

```
[0, 3, 7, 12, 19]
```

Only selected rows need further processing.

This can reduce memory traffic, but sparse selection vectors may introduce irregular gather accesses.

At high selectivity, processing dense contiguous vectors may be faster than constructing and following sparse selections.

## **7.9 Financial arithmetic correctness**

Hardware optimization must preserve SQL and financial semantics.

Important cases include:

| Case                       | Requirement                                   |
| -------------------------- | --------------------------------------------- |
| NULL amounts               | Exclude from ordinary SUM                     |
| Empty or all-NULL input    | SUM returns NULL                              |
| Signed amounts             | Preserve debits and credits                   |
| Decimal arithmetic         | Preserve defined scale and precision          |
| Overflow                   | Detect or use a sufficiently wide accumulator |
| Floating-point aggregation | Account for rounding and reassociation        |
| Concurrent modifications   | Respect transaction visibility                |

A faster kernel returning an incorrect financial total is not an optimization.

# **8. Hardware-aware data structures and query operators**

## **8.1 Hash table locality**

A chained hash table may require several pointer dereferences.

```
Bucket array
    ↓
Entry object
    ↓
Next entry
    ↓
Next entry
```

Each pointer can lead to an unrelated cache line.

An open-addressed hash table stores entries in a more compact arrangement.

### **Chained versus open-addressed hash table**

Compact layouts can improve locality, but performance also depends on load factor, collision strategy and key representation.

## **8.2 Hash table load factor**

\\[ \alpha=\frac{\text{occupied slots}}{\text{total slots}} \\]

For classical linear probing under standard simplifying assumptions:

\\[ E[\text{successful probes}] \approx\frac12\left(1+\frac1{1-\alpha}\right) \\]

\\[ E[\text{unsuccessful probes}] \approx\frac12\left(1+\frac1{(1-\alpha)^2}\right) \\]

Successful lookupUnsuccessful lookup

01530456025%50%60%70%80%90%

The formulas are theoretical expectations, not measurements of Python dictionaries or production database hash tables.

At high load factors, probe lengths can grow sharply.

A lower load factor uses more memory but may reduce CPU work and random accesses.

## **8.3 Cache-conscious B-trees**

Traditional B+ trees are designed primarily to reduce expensive page accesses.

In-memory search structures must also consider cache-line access.

For an idealized tree with fan-out \\(F\\):

\\[ H\approx\lceil\log_F N\rceil \\]

For one billion indexed keys:

| Fan-out | Approximate idealized height |
| ------- | ---------------------------- |
| 2       | 30                           |
| 16      | 8                            |
| 64      | 5                            |
| 256     | 4                            |

A higher fan-out reduces dependent pointer traversals, but each node requires more key comparisons.

Inside a node, possible search methods include:

| Method                   | Characteristics                                      |
| ------------------------ | ---------------------------------------------------- |
| Linear search            | Sequential and potentially vectorizable              |
| Binary search            | Fewer comparisons but irregular access               |
| Branchless binary search | Reduced unpredictable branching                      |
| SIMD comparison          | Compare several packed keys                          |
| Interpolation search     | Distribution-sensitive                               |
| Eytzinger layout         | Can support cache-friendly traversal and prefetching |

The best method depends on node width, key width, cache hierarchy and distribution.

## **8.4 Hash join partitioning**

Suppose a hash join builds a 256 MiB hash table, but the usable last-level cache capacity is much smaller.

Random probe accesses may frequently reach DRAM.

A partitioned hash join can divide the input by hash bits:

\#chatgpt-mermaid-\_r_6ds\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6ds\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ds\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ds\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6ds\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6ds\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6ds\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6ds\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6ds\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6ds\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ds\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ds\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6ds\_ p{margin:0;}#chatgpt-mermaid-\_r_6ds\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6ds\_ .label text,#chatgpt-mermaid-\_r_6ds\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ .node rect,#chatgpt-mermaid-\_r_6ds\_ .node circle,#chatgpt-mermaid-\_r_6ds\_ .node ellipse,#chatgpt-mermaid-\_r_6ds\_ .node polygon,#chatgpt-mermaid-\_r_6ds\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ .rough-node .label text,#chatgpt-mermaid-\_r_6ds\_ .node .label text,#chatgpt-mermaid-\_r_6ds\_ .image-shape .label,#chatgpt-mermaid-\_r_6ds\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6ds\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ .rough-node .label,#chatgpt-mermaid-\_r_6ds\_ .node .label,#chatgpt-mermaid-\_r_6ds\_ .image-shape .label,#chatgpt-mermaid-\_r_6ds\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6ds\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6ds\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ds\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ds\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6ds\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6ds\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ds\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ds\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6ds\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6ds\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ds\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6ds\_ .icon-shape,#chatgpt-mermaid-\_r_6ds\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6ds\_ .icon-shape p,#chatgpt-mermaid-\_r_6ds\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6ds\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6ds\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ds\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6ds\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6ds\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6ds\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6ds\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6ds\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6ds\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ds\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6ds\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ds\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6ds\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6ds\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6ds\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6ds\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ .node rect,#chatgpt-mermaid-\_r_6ds\_ .node circle,#chatgpt-mermaid-\_r_6ds\_ .node ellipse,#chatgpt-mermaid-\_r_6ds\_ .node polygon,#chatgpt-mermaid-\_r_6ds\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6ds\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6ds\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6ds\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6ds\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ds\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Build relationRadix partitionProbe relationRadix partitionBuild partition 0Build partition 1Probe partition 0Probe partition 1Local hash join 0Local hash join 1Result

If the target hash-table footprint per partition is 4 MiB:

\\[ P\geq\left\lceil\frac{256}{4}\right\rceil=64 \\]

A power-of-two partition count of 64 is an initial candidate.

However, partitioning adds memory traffic and processing overhead.

Skew can cause individual partitions to exceed the target size.

A cache-aware join optimizer must balance partitioning cost against improved probe locality.

## **8.5 Sorting**

Sorting algorithms have different hardware behavior even when their asymptotic complexity is similar.

| Algorithm        | Hardware characteristics                               |
| ---------------- | ------------------------------------------------------ |
| Quicksort        | Good locality in many cases; data-dependent branches   |
| Merge sort       | Sequential merge access; additional storage            |
| Radix sort       | Predictable passes; bandwidth-intensive                |
| Heap sort        | Irregular accesses and weaker locality                 |
| Sorting networks | Fixed comparison pattern; useful for small SIMD blocks |

For fixed-width integer keys, radix sort can be attractive because it avoids general comparison-based ordering.

For \\(w\\)-bit keys processed \\(b\\) bits per pass:

\\[ P=\left\lceil\frac wb\right\rceil \\]

For 64-bit keys and 8-bit digits:

\\[ P=8 \\]

Each pass reads and writes substantial data. Increasing radix width reduces passes but increases histogram size and potential cache pressure.

## **8.6 Hardware prefetching**

Sequential scans often benefit from automatic hardware prefetchers.

Software prefetching can request data before it is needed:

```
__builtin_prefetch(address, 0, 1);
```

This is a compiler-specific interface.

An approximate prefetch distance is:

\\[ D\_{\text{iterations}} \approx \frac{\text{memory latency in cycles}} {\text{cycles of useful work per iteration}} \\]

For 300 cycles of latency and 12 cycles of useful work:

\\[ D\approx25\text{ iterations} \\]

Too little distance may not hide latency. Too much may evict useful data, consume bandwidth or exceed available outstanding requests.

Prefetching is a tuning technique, not a correctness mechanism.

# **9. Atomic operations, spinlocks and CPU scheduling**

## **9.1 Atomic read-modify-write**

Consider a shared transaction counter:

```
counter++;
```

Conceptually, this contains three operations:

```
Read counter
Add one
Write counter
```

Without synchronization, two workers can read the same original value and overwrite each other's increments.

A C11 atomic counter:

```
#include <stdatomic.h>
#include <stdint.h>

_Atomic uint64_t counter = 0;

void record_transaction(void) {
    atomic_fetch_add_explicit(
        &counter,
        1,
        memory_order_relaxed
    );
}
```

`memory_order_relaxed` provides atomicity for this counter without establishing additional ordering guarantees for unrelated memory.

It does not eliminate cache-coherence traffic.

## **9.2 Compare-and-swap**

Compare-and-swap, or CAS, conditionally replaces a value if it matches an expected value.

Conceptually:

```
CAS(address, expected, replacement)

If current value == expected:
    Write replacement
    Return success
Otherwise:
    Return failure
```

A CAS-based increment:

```
uint64_t old = atomic_load_explicit(
    &counter,
    memory_order_relaxed
);

while (!atomic_compare_exchange_weak_explicit(
    &counter,
    &old,
    old + 1,
    memory_order_relaxed,
    memory_order_relaxed
)) {
    // On failure, old receives the observed value.
}
```

Under contention, many workers may repeatedly fail their CAS attempts.

The operation is lock-free only where the underlying atomic implementation and algorithm provide that guarantee. Lock-free does not mean contention-free.

## **9.3 Spinlocks versus blocking locks**

A spinlock repeatedly checks whether a short-lived critical section has become available.

A blocking mutex can suspend the waiting thread and let the scheduler execute other work.

| Characteristic                | Spinlock                  | Blocking mutex       |
| ----------------------------- | ------------------------- | -------------------- |
| Waiting behavior              | Busy-wait                 | May sleep            |
| Context-switch overhead       | Usually avoided initially | Possible             |
| CPU consumption while waiting | High                      | Usually lower        |
| Suitable critical section     | Very short                | Potentially longer   |
| Oversubscribed CPU            | Often problematic         | Generally preferable |
| Long storage operation        | Inappropriate             | More appropriate     |

Many production synchronization primitives use hybrid approaches: spin briefly, then block.

## **9.4 Test-and-test-and-set**

A basic test-and-set spinlock repeatedly attempts a modifying atomic operation.

That can create excessive coherence traffic.

A test-and-test-and-set approach first reads the lock and only attempts to acquire it when it appears available.

```
#include <stdatomic.h>
#include <stdbool.h>

typedef struct {
    atomic_bool held;
} SpinLock;

void acquire(SpinLock *lock) {

    for (;;) {

        while (atomic_load_explicit(
            &lock->held,
            memory_order_relaxed
        )) {
            // Architecture-specific pause or backoff.
        }

        bool expected = false;

        if (atomic_compare_exchange_weak_explicit(
            &lock->held,
            &expected,
            true,
            memory_order_acquire,
            memory_order_relaxed
        )) {
            return;
        }
    }
}

void release(SpinLock *lock) {

    atomic_store_explicit(
        &lock->held,
        false,
        memory_order_release
    );
}
```

This is educational code. It lacks fairness, bounded waiting, architecture-specific backoff and robust handling of oversubscription.

Use established synchronization libraries in production.

## **9.5 Shared counter versus per-worker counters**

Suppose 32 database workers each process 100,000 rows.

Updating one global atomic counter for every row requires:

\\[ 32\times100000=3,200,000 \\]

Shared atomic operations.

If each worker maintains a private count and merges once:

\\[ 32 \\]

Shared merge operations may be sufficient.

This is a reduction in shared synchronization frequency by a factor of 100,000, not necessarily an equivalent runtime speedup.

The same principle applies to parallel aggregation:

\#chatgpt-mermaid-\_r_6fj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6fj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6fj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6fj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6fj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6fj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6fj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6fj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6fj\_ p{margin:0;}#chatgpt-mermaid-\_r_6fj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6fj\_ .label text,#chatgpt-mermaid-\_r_6fj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .node rect,#chatgpt-mermaid-\_r_6fj\_ .node circle,#chatgpt-mermaid-\_r_6fj\_ .node ellipse,#chatgpt-mermaid-\_r_6fj\_ .node polygon,#chatgpt-mermaid-\_r_6fj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .rough-node .label text,#chatgpt-mermaid-\_r_6fj\_ .node .label text,#chatgpt-mermaid-\_r_6fj\_ .image-shape .label,#chatgpt-mermaid-\_r_6fj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6fj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .rough-node .label,#chatgpt-mermaid-\_r_6fj\_ .node .label,#chatgpt-mermaid-\_r_6fj\_ .image-shape .label,#chatgpt-mermaid-\_r_6fj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6fj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6fj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6fj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6fj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6fj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6fj\_ .icon-shape,#chatgpt-mermaid-\_r_6fj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6fj\_ .icon-shape p,#chatgpt-mermaid-\_r_6fj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6fj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6fj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6fj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6fj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6fj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6fj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6fj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6fj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .node rect,#chatgpt-mermaid-\_r_6fj\_ .node circle,#chatgpt-mermaid-\_r_6fj\_ .node ellipse,#chatgpt-mermaid-\_r_6fj\_ .node polygon,#chatgpt-mermaid-\_r_6fj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6fj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6fj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6fj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Input partitionsWorker 0Worker 1Worker 2Worker 3Local aggregateLocal aggregateLocal aggregateLocal aggregateFinal merge

## **9.6 CPU scheduling**

A database worker can be in several conceptual states:

| State    | Meaning                        |
| -------- | ------------------------------ |
| Running  | Executing on a CPU             |
| Runnable | Ready but waiting for CPU time |
| Blocked  | Waiting for a resource         |
| Sleeping | Temporarily inactive           |

A transaction may experience high latency even when it consumes relatively little CPU time.

\\[ T\_{\text{elapsed}} \approx T\_{\text{on CPU}}+ T\_{\text{runnable}}+ T\_{\text{blocked}} \\]

For parallel queries, summed worker CPU time can exceed wall-clock elapsed time.

For example, eight workers each consuming one second of CPU may complete in approximately one second of elapsed time, subject to synchronization and scheduling.

## **9.7 Simultaneous multithreading**

SMT exposes multiple logical CPUs per physical core.

Those hardware threads may share execution resources, cache capacity and memory bandwidth.

Therefore:

```
32 physical cores + SMT
    ≠
64 independent physical cores
```

SMT can improve utilization when one thread stalls, but it can also introduce resource competition.

Database degree of parallelism should be tuned using measured throughput and tail latency, not simply the logical CPU count.

## **9.8 CPU quotas and container throttling**

A container may see many logical CPUs while having a much smaller effective CPU quota.

For example:

```
Visible logical CPUs: 32
CPU quota: equivalent of 4 cores
```

A database that launches 32 active CPU-intensive workers can experience throttling and excessive scheduling contention.

On Linux cgroup v2, relevant files include:

```
cat /sys/fs/cgroup/cpu.max
cat /sys/fs/cgroup/cpu.stat
cat /sys/fs/cgroup/cpuset.cpus.effective
```

Investigate `nr_throttled` and `throttled_usec` where available.

CPU saturation, CPU quota throttling and lock contention are different problems.

# **10. Performance mathematics — Amdahl, Roofline and scaling**

## **10.1 Amdahl's Law**

Suppose a proportion \\(p\\) of a workload can be parallelized over \\(N\\) processors.

\\[ S(N)=\frac1{(1-p)+\frac pN} \\]

If 95% of execution is parallelizable:

| Workers  | Idealized speedup |
| -------- | ----------------- |
| 1        | 1.00×             |
| 2        | 1.90×             |
| 4        | 3.48×             |
| 8        | 5.93×             |
| 16       | 9.14×             |
| 32       | 12.55×            |
| 64       | 15.42×            |
| Infinite | 20×               |

Even with unlimited processors, the serial 5% limits speedup to 20 times.

### **Interactive Amdahl's Law model**

Parallelizable work**95%**

Workers**16**

Speedup

# **9.14×**

Parallel efficiency

# **57.1%**

Maximum speedup

# **20.0×**

Idealized fixed-workload scaling. Excludes memory bandwidth saturation, communication, skew and synchronization overhead.

## **10.2 Amdahl's Law applied to query optimization**

Suppose a query takes ten seconds:

| Component         | Time |
| ----------------- | ---- |
| Scan              | 2 s  |
| Hash join         | 5 s  |
| Sort              | 2 s  |
| Final aggregation | 1 s  |

If the hash join becomes ten times faster:

\\[ T\_{\text{new}}=2+0.5+2+1=5.5\text{ s} \\]

Overall speedup:

\\[ S=\frac{10}{5.5}=1.82 \\]

A tenfold improvement in one operator produces only a 1.82-fold query improvement.

Optimize the dominant end-to-end bottleneck, not merely the operator with the most impressive microbenchmark.

## **10.3 Roofline model**

The Roofline model relates achievable computation throughput to arithmetic intensity and memory bandwidth.

\\[ P\_{\text{achievable}} \leq \min(P\_{\text{peak}},BW\times AI) \\]

Where:

- \\(P\_{\text{peak}}\\) is peak computation throughput.
- \\(BW\\) is sustainable memory bandwidth.
- \\(AI\\) is arithmetic intensity, measured in operations per byte transferred.

The classical model uses floating-point operations. For database kernels, a similar model can be constructed using a clearly defined integer or application operation.

Suppose:

```
Peak computation: 500 GFLOP/s
Memory bandwidth: 100 GB/s
```

The ridge point is:

\\[ AI\_{\text{ridge}}=\frac{500}{100}=5 \\]

Below five FLOPs per byte, the modeled kernel is memory-bandwidth-bound.

Above that point, it becomes compute-bound.

### **Interactive Roofline model**

Arithmetic intensity**1.00 FLOP/B**

Peak computation**500 GFLOP/s**

Memory bandwidth**100 GB/s**

Modeled throughput ceiling

# **100.0 GFLOP/s**

Limiting resource

## **Memory bandwidth**

Linear-axis teaching model. Real Roofline studies commonly use logarithmic axes and measured hardware ceilings.

## **10.4 Roofline applied to a database aggregate**

Consider an uncompressed column of 64-bit integers.

A simple sum performs approximately one addition per eight input bytes.

\\[ AI\approx\frac18=0.125 \\]

At 100 GB/s:

\\[ P\_{\text{memory}}\approx12.5 \\]

Billion additions per second.

If the processor can execute substantially more additions than that, further improving addition throughput may have little effect on a large DRAM-resident scan.

Reducing bytes transferred or improving locality becomes more valuable.

## **10.5 Beyond Amdahl — Universal Scalability Law**

A useful empirical scaling model incorporates both contention and coherence overhead:

\\[ C(N)=\frac{N}{1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

- \\(\alpha\\) represents contention-related scaling loss.
- \\(\beta\\) represents pairwise coordination or coherence-related scaling loss.

For illustration, let:

\\[ \alpha=0.02,\quad\beta=0.001 \\]

Ideal linear scalingUSL model

0204060801481624324864

The model predicts that increasing concurrency beyond a certain point can reduce throughput.

This is particularly relevant to shared transaction counters, lock managers, log insertion structures and highly contended index pages.

The Universal Scalability Law will be investigated in greater mathematical detail in Phase 08.

# **11. SQL Server, PostgreSQL and MySQL hardware internals**

## **11.1 SQL Server — SQLOS and hardware topology**

SQL Server incorporates an internal operating-system abstraction and resource-management layer commonly referred to as SQLOS.

Its responsibilities include scheduling, worker management, memory management and synchronization.

\#chatgpt-mermaid-\_r_6h4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6h4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6h4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6h4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6h4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6h4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6h4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6h4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6h4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6h4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6h4\_ p{margin:0;}#chatgpt-mermaid-\_r_6h4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6h4\_ .label text,#chatgpt-mermaid-\_r_6h4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ .node rect,#chatgpt-mermaid-\_r_6h4\_ .node circle,#chatgpt-mermaid-\_r_6h4\_ .node ellipse,#chatgpt-mermaid-\_r_6h4\_ .node polygon,#chatgpt-mermaid-\_r_6h4\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ .rough-node .label text,#chatgpt-mermaid-\_r_6h4\_ .node .label text,#chatgpt-mermaid-\_r_6h4\_ .image-shape .label,#chatgpt-mermaid-\_r_6h4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6h4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ .rough-node .label,#chatgpt-mermaid-\_r_6h4\_ .node .label,#chatgpt-mermaid-\_r_6h4\_ .image-shape .label,#chatgpt-mermaid-\_r_6h4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6h4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6h4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6h4\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6h4\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6h4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6h4\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6h4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6h4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6h4\_ .icon-shape,#chatgpt-mermaid-\_r_6h4\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6h4\_ .icon-shape p,#chatgpt-mermaid-\_r_6h4\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6h4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6h4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6h4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6h4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6h4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6h4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6h4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6h4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6h4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6h4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6h4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6h4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6h4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6h4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ .node rect,#chatgpt-mermaid-\_r_6h4\_ .node circle,#chatgpt-mermaid-\_r_6h4\_ .node ellipse,#chatgpt-mermaid-\_r_6h4\_ .node polygon,#chatgpt-mermaid-\_r_6h4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6h4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6h4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6h4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6h4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server requestTaskWorkerSQLOS schedulerOperating system threadLogical CPUPhysical CPU coreCache and NUMA memory

A parallel SQL Server query can create multiple tasks and workers, subject to execution-plan requirements and resource availability.

SQLOS cooperative scheduling does not eliminate the operating system's own thread scheduling.

### **Inspect CPU and NUMA topology**

```
SELECT
    cpu_count,
    scheduler_count,
    hyperthread_ratio,
    socket_count,
    cores_per_socket,
    numa_node_count,
    physical_memory_kb
FROM sys.dm_os_sys_info;
```

Inspect SQL Server's internal nodes:

```
SELECT
    node_id,
    node_state_desc,
    memory_node_id,
    online_scheduler_count,
    active_worker_count,
    avg_load_balance
FROM sys.dm_os_nodes
ORDER BY node_id;
```

SQL Server soft-NUMA nodes can represent subdivisions of hardware NUMA topology.

Do not assume every SQL Server node is a distinct physical memory domain.

### **Inspect runnable tasks**

```
SELECT
    scheduler_id,
    cpu_id,
    parent_node_id,
    status,
    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count,
    work_queue_count,
    pending_disk_io_count
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE'
ORDER BY scheduler_id;
```

Persistently elevated runnable queues can indicate CPU pressure or scheduling imbalance.

A single instantaneous observation is insufficient.

## **11.2 SQL Server — Batch mode execution**

SQL Server supports both row mode and batch mode processing.

Batch mode is associated with columnstore execution and, for eligible queries and configurations, batch mode on rowstore.

```
Row mode:

Index Scan
    → Filter
    → Hash Match
    → Aggregate

Batch mode:

Scan batch
    → Evaluate predicate vectors
    → Process hash probes
    → Aggregate batch
```

Potential benefits include:

- Reduced per-row dispatch overhead.
- Improved data locality.
- More efficient expression evaluation.
- Hardware-vectorized kernels where supported.
- Better processing efficiency for analytical workloads.

Inspect the actual execution plan for:

```
Actual Execution Mode: Row
```

or:

```
Actual Execution Mode: Batch
```

The presence of batch mode does not prove that every operator uses SIMD.

## **11.3 SQL Server — Columnstore and hardware efficiency**

Columnstore storage can reduce memory and storage traffic through:

| Technique           | Hardware benefit                     |
| ------------------- | ------------------------------------ |
| Column projection   | Read fewer attributes                |
| Compression         | Reduce transferred bytes             |
| Dictionary encoding | Compact repeated values              |
| Segment elimination | Skip unnecessary rowgroups           |
| Batch mode          | Reduce processing overhead           |
| Aggregate pushdown  | Avoid materializing unnecessary rows |

Consider:

```
SELECT
    currency_id,
    SUM(amount_units)
FROM dbo.transactions
WHERE status = 1
GROUP BY currency_id;
```

A columnstore plan may access only the required columns and process compressed or decoded batches.

The actual choice depends on the optimizer, rowgroup characteristics, predicate selectivity and supported operators.

## **11.4 SQL Server — CPU-related wait statistics**

```
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms,
    wait_time_ms - signal_wait_time_ms
        AS resource_wait_ms
FROM sys.dm_os_wait_stats
WHERE wait_type IN (
    'SOS_SCHEDULER_YIELD',
    'THREADPOOL',
    'CXPACKET',
    'CXCONSUMER',
    'CXSYNC_PORT',
    'CXSYNC_CONSUMER',
    'PAGELATCH_EX',
    'WRITELOG'
)
ORDER BY wait_time_ms DESC;
```

| Wait                              | Investigation direction                   |
| --------------------------------- | ----------------------------------------- |
| `SOS_SCHEDULER_YIELD`             | CPU-intensive work and scheduler pressure |
| `THREADPOOL`                      | Worker exhaustion                         |
| `CXPACKET` / `CXCONSUMER`         | Parallel execution coordination           |
| `CXSYNC_PORT` / `CXSYNC_CONSUMER` | Applicable exchange synchronization       |
| `PAGELATCH_EX`                    | In-memory page latch contention           |
| `WRITELOG`                        | Log persistence                           |

These waits are diagnostic signals, not direct hardware performance counters.

For example, `SOS_SCHEDULER_YIELD` does not directly measure branch mispredictions or cache misses.

## **11.5 SQL Server — Spinlock statistics**

```
SELECT
    name,
    collisions,
    spins,
    spins_per_collision,
    sleep_time,
    backoffs
FROM sys.dm_os_spinlock_stats
WHERE collisions > 0
ORDER BY spins DESC;
```

Collect interval deltas and correlate them with CPU usage, throughput and request latency.

Large lifetime spin counts alone are not sufficient evidence of a current bottleneck.

SQL Server's source code is proprietary. Its internal instruction sequences and exact synchronization implementations cannot be established from these DMVs alone.

## **11.6 PostgreSQL — Process-oriented execution architecture**

PostgreSQL uses a process-oriented architecture for conventional client backends.

\#chatgpt-mermaid-\_r_6il\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6il\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6il\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6il\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6il\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6il\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6il\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6il\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6il\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6il\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6il\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6il\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6il\_ p{margin:0;}#chatgpt-mermaid-\_r_6il\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6il\_ .label text,#chatgpt-mermaid-\_r_6il\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ .node rect,#chatgpt-mermaid-\_r_6il\_ .node circle,#chatgpt-mermaid-\_r_6il\_ .node ellipse,#chatgpt-mermaid-\_r_6il\_ .node polygon,#chatgpt-mermaid-\_r_6il\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ .rough-node .label text,#chatgpt-mermaid-\_r_6il\_ .node .label text,#chatgpt-mermaid-\_r_6il\_ .image-shape .label,#chatgpt-mermaid-\_r_6il\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6il\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ .rough-node .label,#chatgpt-mermaid-\_r_6il\_ .node .label,#chatgpt-mermaid-\_r_6il\_ .image-shape .label,#chatgpt-mermaid-\_r_6il\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6il\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6il\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6il\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6il\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6il\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6il\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6il\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6il\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6il\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6il\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6il\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6il\_ .icon-shape,#chatgpt-mermaid-\_r_6il\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6il\_ .icon-shape p,#chatgpt-mermaid-\_r_6il\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6il\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6il\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6il\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6il\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6il\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6il\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6il\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6il\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6il\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6il\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6il\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6il\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6il\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6il\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6il\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6il\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ .node rect,#chatgpt-mermaid-\_r_6il\_ .node circle,#chatgpt-mermaid-\_r_6il\_ .node ellipse,#chatgpt-mermaid-\_r_6il\_ .node polygon,#chatgpt-mermaid-\_r_6il\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6il\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6il\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6il\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6il\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6il\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PostmasterBackend process 1Backend process 2Parallel workerBackground processesShared memoryShared buffersLock and transactionstructuresWAL buffers

Individual backends can execute on different CPU cores, with shared-memory structures providing coordination.

The operating system controls process scheduling and memory placement subject to configured policies.

## **11.7 PostgreSQL — Executor architecture**

The conventional PostgreSQL executor is primarily tuple-oriented.

A query can invoke executor functions repeatedly as rows move through plan nodes.

Relevant source areas include:

| Source file                             | Investigation                |
| --------------------------------------- | ---------------------------- |
| `src/backend/executor/execProcnode.c`   | Plan-node execution dispatch |
| `src/backend/executor/execExprInterp.c` | Expression interpreter       |
| `src/backend/executor/nodeSeqscan.c`    | Sequential scan              |
| `src/backend/executor/nodeHash.c`       | Hash-table construction      |
| `src/backend/executor/nodeHashjoin.c`   | Hash join                    |
| `src/backend/executor/nodeAgg.c`        | Aggregation                  |
| `src/backend/utils/sort/tuplesort.c`    | Sorting                      |
| `src/backend/storage/lmgr/lwlock.c`     | Lightweight locks            |
| `src/backend/storage/buffer/bufmgr.c`   | Shared-buffer management     |

PostgreSQL can use optimized low-level operations and SIMD-capable routines without implementing a general-purpose columnar batch executor in its core.

Extensions can introduce different execution architectures.

## **11.8 PostgreSQL — JIT compilation**

PostgreSQL can use LLVM-based JIT compilation when the installed build and runtime configuration support it.

JIT can reduce expression interpretation overhead and optimize selected execution tasks.

```
SHOW jit;
SHOW jit_above_cost;
SHOW jit_inline_above_cost;
SHOW jit_optimize_above_cost;
```

Conceptually:

```
SQL expression
    ↓
Executor expression representation
    ↓
LLVM intermediate representation
    ↓
Native machine code
```

JIT introduces compilation overhead.

| Workload                                   | Potential JIT suitability       |
| ------------------------------------------ | ------------------------------- |
| Short primary-key lookup                   | Usually low                     |
| Long-running complex expression evaluation | Potentially high                |
| Large analytical aggregate                 | Potentially beneficial          |
| Storage-bound scan                         | May provide limited improvement |

Compare:

```
SET jit = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT SUM(amount_units * 2 + 1)
FROM transactions;
```

Then:

```
SET jit = on;
SET jit_above_cost = 0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT SUM(amount_units * 2 + 1)
FROM transactions;
```

Forcing a zero threshold is a laboratory experiment, not a general production recommendation.

Inspect JIT generation, optimization, emission and total compilation times when reported.

## **11.9 PostgreSQL — Parallel execution**

```
SHOW max_worker_processes;
SHOW max_parallel_workers;
SHOW max_parallel_workers_per_gather;
SHOW parallel_setup_cost;
SHOW parallel_tuple_cost;
```

An illustrative plan:

```
Finalize Aggregate
  -> Gather
       Workers Planned: 4
       Workers Launched: 4
       -> Partial Aggregate
            -> Parallel Seq Scan
```

Each worker can compute a local aggregate before final consolidation.

Potential scaling constraints include:

- Shared memory bandwidth.
- Parallel startup overhead.
- Data skew.
- Gather-node bottlenecks.
- Worker availability.
- NUMA placement.
- Shared-memory synchronization.

## **11.10 PostgreSQL — Huge pages**

```
SHOW shared_buffers;
SHOW huge_pages;
SHOW huge_page_size;
```

PostgreSQL supports explicit huge-page use for applicable shared-memory allocations on supported platforms.

This can reduce TLB pressure for large shared-memory regions.

It does not imply that every allocation in every backend uses huge pages.

Operating-system configuration and startup behavior must be considered together.

## **11.11 PostgreSQL — Wait events**

```
SELECT
    pid,
    backend_type,
    state,
    wait_event_type,
    wait_event,
    query
FROM pg_stat_activity
WHERE state = 'active';
```

An active backend with no reported wait event may be executing, runnable or performing work that is not represented by a wait event.

It does not conclusively prove that the backend is consuming CPU at that instant.

Correlate with OS process metrics and hardware counters.

## **11.12 MySQL InnoDB — CPU and memory architecture**

MySQL commonly uses server threads to execute client requests, with InnoDB providing storage-engine functionality.

\#chatgpt-mermaid-\_r_6k2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6k2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6k2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6k2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6k2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6k2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6k2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6k2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6k2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6k2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6k2\_ p{margin:0;}#chatgpt-mermaid-\_r_6k2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6k2\_ .label text,#chatgpt-mermaid-\_r_6k2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ .node rect,#chatgpt-mermaid-\_r_6k2\_ .node circle,#chatgpt-mermaid-\_r_6k2\_ .node ellipse,#chatgpt-mermaid-\_r_6k2\_ .node polygon,#chatgpt-mermaid-\_r_6k2\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ .rough-node .label text,#chatgpt-mermaid-\_r_6k2\_ .node .label text,#chatgpt-mermaid-\_r_6k2\_ .image-shape .label,#chatgpt-mermaid-\_r_6k2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6k2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ .rough-node .label,#chatgpt-mermaid-\_r_6k2\_ .node .label,#chatgpt-mermaid-\_r_6k2\_ .image-shape .label,#chatgpt-mermaid-\_r_6k2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6k2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6k2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6k2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6k2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6k2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6k2\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6k2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6k2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6k2\_ .icon-shape,#chatgpt-mermaid-\_r_6k2\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6k2\_ .icon-shape p,#chatgpt-mermaid-\_r_6k2\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6k2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6k2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6k2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6k2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6k2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6k2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6k2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6k2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6k2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6k2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6k2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6k2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6k2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6k2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ .node rect,#chatgpt-mermaid-\_r_6k2\_ .node circle,#chatgpt-mermaid-\_r_6k2\_ .node ellipse,#chatgpt-mermaid-\_r_6k2\_ .node polygon,#chatgpt-mermaid-\_r_6k2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6k2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6k2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6k2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6k2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client connectionMySQL server executionIterator executorStorage engine handlerInnoDB B-treeBuffer poolCPU cache and DRAMLock and latch structures

Conventional MySQL 8.4 execution should not be assumed to provide the same general parallel analytical execution or columnar batch architecture as SQL Server.

Specialized products, plugins and storage engines may differ.

## **11.13 InnoDB buffer-pool locality**

```
SHOW VARIABLES LIKE 'innodb_buffer_pool_size';

SHOW VARIABLES LIKE 'innodb_buffer_pool_instances';
```

Buffer-pool partitioning can reduce contention in applicable configurations.

However, multiple buffer-pool instances do not automatically guarantee optimal NUMA-local allocation.

Investigate memory placement and CPU topology separately.

## **11.14 InnoDB adaptive hash index**

InnoDB can maintain an adaptive hash index for certain frequently accessed B-tree search patterns.

Potential benefits:

```
Repeated B-tree traversal
    ↓
Adaptive hash lookup
    ↓
Potentially fewer search operations
```

Potential costs include memory consumption, maintenance overhead and synchronization contention.

Inspect:

```
SHOW VARIABLES LIKE 'innodb_adaptive_hash_index';

SHOW ENGINE INNODB STATUS;
```

Do not assume enabling the adaptive hash index improves every workload.

Measure its effect under the actual concurrency and access distribution.

## **11.15 MySQL — Hardware-sensitive execution operators**

MySQL's iterator executor and InnoDB storage access paths can exhibit different CPU behavior.

| Operator or access path | Hardware concern                          |
| ----------------------- | ----------------------------------------- |
| Clustered index lookup  | Dependent pointer/page traversal          |
| Secondary index lookup  | Additional clustered-record lookup        |
| Full scan               | Memory bandwidth and row decoding         |
| Hash join               | Hash-table locality                       |
| Filesort                | Comparisons and memory movement           |
| Temporary table         | Allocation, copying and possible spilling |
| Expression evaluation   | Branching and instruction overhead        |

Inspect:

```
EXPLAIN ANALYZE
SELECT SUM(t.amount_units)
FROM transactions AS t
JOIN accounts AS a
    ON a.account_id = t.account_id
WHERE a.status = 1;
```

MySQL's execution timing does not directly expose CPU cache misses or branch mispredictions.

Those require OS-level or hardware-level profiling.

## **11.16 MySQL — Source-code investigation**

| Source area                           | Investigation        |
| ------------------------------------- | -------------------- |
| `sql/iterators/`                      | Iterator execution   |
| `sql/iterators/hash_join_iterator.cc` | Hash join            |
| `sql/filesort.cc`                     | Sorting              |
| `storage/innobase/btr/btr0cur.cc`     | B-tree traversal     |
| `storage/innobase/btr/btr0sea.cc`     | Adaptive hash search |
| `storage/innobase/buf/buf0buf.cc`     | Buffer pool          |
| `storage/innobase/row/row0sel.cc`     | Row access           |
| `storage/innobase/sync/`              | Synchronization      |
| `storage/innobase/lock/lock0lock.cc`  | Logical lock manager |

Use the source tag corresponding to the actual server version.

```
git clone --depth 1 \
  --branch mysql-8.4.0 \
  https://github.com/mysql/mysql-server.git

cd mysql-server

rg -n 'HashJoinIterator|Read\\(' sql/iterators

rg -n 'prefetch|atomic|spin' \
  storage/innobase
```

The source paths are investigation starting points, not a claim that the current release uses a particular instruction sequence.

## **11.17 Cross-engine comparison**

| Capability                      | SQL Server                           | PostgreSQL                        | MySQL InnoDB                         |
| ------------------------------- | ------------------------------------ | --------------------------------- | ------------------------------------ |
| Conventional execution          | Row and batch                        | Primarily tuple-oriented          | Iterator-oriented                    |
| General core parallel query     | Supported                            | Supported for eligible plans      | More limited in conventional server  |
| Native columnstore              | Supported                            | Not a general core storage format | Not standard InnoDB                  |
| General expression JIT          | Different engine-specific facilities | LLVM-based JIT                    | No equivalent general core LLVM JIT  |
| NUMA awareness                  | SQLOS topology and memory management | OS policies and shared memory     | OS policies and engine configuration |
| Explicit huge-page support      | Platform/configuration dependent     | Supported on applicable platforms | Platform/configuration dependent     |
| CPU synchronization diagnostics | DMVs                                 | Wait events and OS profiling      | Performance Schema                   |
| Hardware counters               | External tools                       | External tools                    | External tools                       |
| Source-code visibility          | Proprietary                          | Open source                       | Open source                          |

# **12. Hardware observability and execution-plan forensics**

## **12.1 Four layers of performance evidence**

No single layer provides a complete explanation.

An execution plan can identify a costly hash join. Hardware counters can indicate that its cost is associated with memory stalls. Application metrics establish whether the problem matters to the service-level objective.

## **12.2 Hardware performance monitoring units**

Modern processors contain Performance Monitoring Units, or PMUs.

They can count or sample events such as:

| Event                | Diagnostic use                |
| -------------------- | ----------------------------- |
| CPU cycles           | Execution cost                |
| Retired instructions | Instruction workload          |
| Branch instructions  | Control-flow workload         |
| Branch misses        | Prediction inefficiency       |
| Cache references     | Cache activity                |
| Cache misses         | Potential locality problems   |
| TLB misses           | Address translation pressure  |
| Context switches     | Scheduling activity           |
| CPU migrations       | Potential locality disruption |

Exact event semantics differ by processor model.

Generic `cache-misses` events do not necessarily represent the same cache level or event definition across architectures.

## **12.3 Linux perf stat**

Inspect available events:

```
perf list
```

Run a native benchmark:

```
perf stat -r 5 \
  -e cycles,instructions,branches,branch-misses \
  ./bench_native
```

Inspect memory-related events where supported:

```
perf stat \
  -e cache-references,cache-misses \
  -e dTLB-loads,dTLB-load-misses \
  ./bench_native
```

For a running database process:

```
perf stat \
  -p "$PID" \
  -e cycles,instructions,branches,branch-misses \
  -- sleep 30
```

A single PID may not cover parallel workers or other database processes. Choose process, thread, cgroup or system-wide scope deliberately.

PMU access can be restricted by kernel settings, containers, virtualization or permissions.

## **12.4 Interpreting perf results**

Suppose a controlled experiment produces these illustrative counters:

| Counter       | Algorithm A | Algorithm B |
| ------------- | ----------- | ----------- |
| Cycles        | 6 billion   | 3 billion   |
| Instructions  | 3 billion   | 3.6 billion |
| Branches      | 500 million | 400 million |
| Branch misses | 50 million  | 4 million   |
| LLC misses    | 20 million  | 5 million   |

Derived metrics:

| Metric           | Algorithm A | Algorithm B |
| ---------------- | ----------- | ----------- |
| IPC              | 0.50        | 1.20        |
| CPI              | 2.00        | 0.83        |
| Branch miss rate | 10%         | 1%          |
| LLC MPKI         | 6.67        | 1.39        |

Algorithm B executes 20% more instructions but uses 50% fewer cycles.

This is a fundamental hardware optimization insight: **fewer instructions do not always mean faster execution.**

## **12.5 Linux perf record and report**

Collect sampled CPU profiles:

```
perf record \
  -F 99 \
  -g \
  -- ./bench_native
```

Inspect:

```
perf report
```

For a running database:

```
perf record \
  -F 99 \
  -g \
  -p "$PID" \
  -- sleep 30
```

Symbol availability, stack unwinding, frame pointers and JIT-generated code affect profile quality.

Sampling overhead must be evaluated before production use.

## **12.6 Flame graphs**

A flame graph represents aggregated sampled call stacks.

### **Illustrative database CPU flame graph**

Width represents sampled CPU presence, not chronological execution time. This is a schematic, not a captured profile.

To generate a real flame graph with the FlameGraph scripts:

```
perf script > out.perf

stackcollapse-perf.pl out.perf > out.folded

flamegraph.pl out.folded > cpu.svg
```

An on-CPU flame graph does not show the full duration of off-CPU lock, storage or network waits.

Use off-CPU profiling or appropriate tracing when blocked time dominates.

## **12.7 NUMA diagnostics**

On Linux:

```
lscpu

numactl --hardware

numastat

numastat -p "$PID"
```

Inspect process memory mappings:

```
cat /proc/"$PID"/numa_maps
```

Inspect scheduling and process activity:

```
pidstat -u -w -r -p "$PID" 1
```

NUMA allocation statistics show where memory is allocated, not necessarily the exact proportion of local versus remote accesses.

Architecture-specific PMU events may provide additional evidence.

## **12.8 Cache-line contention profiling**

On supported systems:

```
perf c2c record -- ./your_benchmark

perf c2c report
```

Cache-to-cache analysis can help identify shared cache lines associated with coherence traffic.

Availability depends on processor, kernel and event support.

Potential database targets include:

- Frequently updated statistics counters.
- Shared lock-table buckets.
- Hot latch structures.
- Parallel exchange queues.
- Global allocation metadata.

## **12.9 macOS hardware profiling**

For your macOS environment, Linux `perf` is not a native equivalent.

Useful starting commands include:

```
sysctl -n hw.model
sysctl -n hw.ncpu
sysctl -n hw.physicalcpu
sysctl -n hw.logicalcpu
sysctl -n hw.memsize
sysctl -n hw.cachelinesize
```

Some keys vary by architecture and macOS version.

Additional tools:

```
vm_stat

top -l 1

sample PID 10
```

Apple Instruments provides Time Profiler and hardware-related profiling facilities on supported systems.

List available Instruments templates:

```
xcrun xctrace list templates
```

On Apple Silicon, performance and efficiency cores can have different characteristics. Avoid interpreting logical CPU count as homogeneous compute capacity.

A Linux container or VM on macOS may not expose the host's complete PMU or NUMA topology.

## **12.10 Execution plan correlation matrix**

| Execution-plan observation    | Hardware hypothesis                  | Evidence to collect             |
| ----------------------------- | ------------------------------------ | ------------------------------- |
| Large sequential scan         | Memory bandwidth saturation          | Bandwidth counters, CPU scaling |
| Millions of index lookups     | Dependent memory accesses            | LLC misses, IPC, lookup count   |
| Hash join CPU-heavy           | Random hash probes                   | MPKI, branch misses, profile    |
| Sort CPU-heavy                | Comparison and memory movement       | CPU profile, cache counters     |
| High parallelism, low speedup | Shared bandwidth or synchronization  | Worker skew, scaling curve      |
| High CPU with low throughput  | Spin contention                      | Spin statistics, CPU profile    |
| High elapsed time, low CPU    | Blocking or scheduling               | Wait events, off-CPU tracing    |
| Same plan, different runtime  | Cache, NUMA, frequency or contention | Controlled repeated experiments |

The goal is to establish a chain of evidence, not infer a hardware bottleneck solely from an execution-plan operator.

# **13. Engineering project — MiniDB v0.11**

**MiniDB v0.11 — Hardware-Aware Execution**

Python · C11 · MVCC · Persistent WAL · Packed numeric processing

Download MiniDB v0.11 source code, benchmarks and tests

**29 automated tests passed**

26 inherited regression tests and 3 new hardware-execution tests. Native C benchmark compiled and executed successfully.

I extended the actual MiniDB v0.10 source package rather than creating an unrelated hardware demonstration.

The new version introduces a packed numeric aggregate that operates on transaction-visible rows while retaining the existing MVCC, locking and WAL behavior.

## **13.1 Architecture**

\#chatgpt-mermaid-\_r_6nk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6nk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6nk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6nk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6nk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6nk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6nk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6nk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6nk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6nk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6nk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6nk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6nk\_ p{margin:0;}#chatgpt-mermaid-\_r_6nk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6nk\_ .label text,#chatgpt-mermaid-\_r_6nk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ .node rect,#chatgpt-mermaid-\_r_6nk\_ .node circle,#chatgpt-mermaid-\_r_6nk\_ .node ellipse,#chatgpt-mermaid-\_r_6nk\_ .node polygon,#chatgpt-mermaid-\_r_6nk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ .rough-node .label text,#chatgpt-mermaid-\_r_6nk\_ .node .label text,#chatgpt-mermaid-\_r_6nk\_ .image-shape .label,#chatgpt-mermaid-\_r_6nk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6nk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ .rough-node .label,#chatgpt-mermaid-\_r_6nk\_ .node .label,#chatgpt-mermaid-\_r_6nk\_ .image-shape .label,#chatgpt-mermaid-\_r_6nk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6nk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6nk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6nk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6nk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6nk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6nk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6nk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6nk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6nk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6nk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6nk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6nk\_ .icon-shape,#chatgpt-mermaid-\_r_6nk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6nk\_ .icon-shape p,#chatgpt-mermaid-\_r_6nk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6nk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6nk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6nk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6nk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6nk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6nk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6nk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6nk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6nk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6nk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6nk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6nk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6nk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6nk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6nk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6nk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ .node rect,#chatgpt-mermaid-\_r_6nk\_ .node circle,#chatgpt-mermaid-\_r_6nk\_ .node ellipse,#chatgpt-mermaid-\_r_6nk\_ .node polygon,#chatgpt-mermaid-\_r_6nk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6nk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6nk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6nk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6nk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6nk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction contextHardwareDatabase v0.11DurableDatabase v0.10MVCC visibility and logicallockingVisible row materializationPacked numeric columnsStatus vectorAmount vectorValidity vectorFiltered aggregate kernelExact integer result

The native C benchmark is a separate experimental component.

It is not yet called by the database execution path.

## **13.2 Package structure**

```
minidb_v11/
├── README.md
├── optimizer_v06.py
├── statistics_v07.py
├── transactions_v08.py
├── locks_v09.py
├── wal_v10.py
├── hardware_v11.py
├── bench_python.py
├── bench_native.c
├── test_transactions_v08.py
├── test_locks_v09.py
├── test_wal_v10.py
└── test_hardware_v11.py
```

No persistent WAL format changes were introduced.

## **13.3 Packed numeric representation**

Traditional Python rows use dictionaries containing references to Python objects.

```
rows = [    {"status": 1, "amount_units": 10000},    {"status": 0, "amount_units": 20000},    {"status": 1, "amount_units": None},]
```

The packed representation separates fields:

```
from array import arrayflags = array("b", [1, 0, 1])amounts = array("q", [10000, 20000, 0])valid = bytearray([1, 1, 0])
```

The validity vector distinguishes a real zero from SQL NULL.

### **MiniDB packed batch representation**

Status

1 B/value

1

0

1

Amount

8 B/value on tested platform

10000

20000

0

Validity

1 B/value

1

1

0

Raw column payload is approximately 10 bytes per row on the tested platform, excluding container overhead and original row materialization.

## **13.4 Implementation — hardware_v11.py**

```
from array import arrayfrom wal_v10 import DurableDatabaseI64_MIN = -(1 << 63)I64_MAX = (1 << 63) - 1def pack(rows, status, amount):    flags = array("b")    values = array("q")    valid = bytearray()    for row in rows:        s = row.get(status)        a = row.get(amount)        if s is not None and (            type(s) is not int            or s not in (0, 1)        ):            raise ValueError(                "status must be 0, 1 or NULL"            )        if a is not None and (            type(a) is not int            or not I64_MIN <= a <= I64_MAX        ):            raise ValueError(                "amount must be signed int64 or NULL"            )
```

Design choices:

| Property          | Implementation                           |
| ----------------- | ---------------------------------------- |
| Status encoding   | Signed byte                              |
| Status NULL       | -1                                       |
| Amount encoding   | Signed 64-bit integer on tested platform |
| Amount NULL       | Separate validity byte                   |
| Input validation  | Reject invalid numeric values            |
| Missing fields    | Treated as NULL                          |
| Persistent format | Unchanged                                |

A production SQL binder would distinguish an unknown column from a NULL column value. MiniDB's schema-less row representation does not yet enforce that distinction.

## **13.5 Filtered aggregate kernel**

```
def aggregate(batch):    flags, values, valid = batch    count = 0    total = 0    for s, a, v in zip(        flags,        values,        valid    ):        if s == 1 and v:            total += a            count += 1    return (        count,        total if count else None    )
```

The function corresponds conceptually to:

```
SELECT
    COUNT(amount_units),
    SUM(amount_units)
FROM transactions
WHERE status = 1;
```

Python's arbitrary-precision integer accumulator avoids signed 64-bit sum overflow.

This is an important distinction: individual amounts are restricted to signed 64-bit integers, but the aggregate result can exceed that range.

## **13.6 MVCC integration**

```
class HardwareDatabase(DurableDatabase):    def filtered_sum(        self,        tx,        table,        status="status",        amount="amount_units"    ):        rows = self.scan(tx, table)        batch = pack(            rows,            status,            amount        )        return aggregate(batch)
```

The inherited `scan()` obtains visible rows under the transaction manager's synchronization mechanism and returns copied row data.

Consequently, the aggregate respects:

- Snapshot visibility.
- Read-your-own-writes.
- Committed version boundaries.
- Transaction rollback.
- Recovery of durable commits.

The implementation deliberately avoids introducing a shared mutable column cache that could become inconsistent with MVCC visibility.

## **13.7 Banking example**

```
from tempfile import TemporaryDirectoryfrom hardware_v11 import HardwareDatabasewith TemporaryDirectory() as directory:    with HardwareDatabase(directory) as db:        db.create_table("transactions")        tx = db.begin()        records = [            {"status": 1, "amount_units": 100000},            {"status": 1, "amount_units": -30000},            {"status": 0, "amount_units": 50000},            {"status": 1, "amount_units": None},        ]        for key, row in enumerate(records, 1):            db.write(                tx,                "transactions",                key,                row            )        db.commit(tx)        tx = db.begin()        count, total = db.filtered_sum(            tx,            "transactions"
```

If monetary units use a scale of four decimal places:

\\[ 70000 / 10000 = 7.0000 \\]

The database does not enforce that currency scale automatically. It is part of the application's numeric contract.

## **13.8 Native C benchmark**

The supplied native benchmark compares three approaches:

```
typedef struct {
    uint64_t amount;
    uint64_t status;
    uint64_t unused[6];
} Row;
```

### **Kernel A — Array of Structures**

```
for (size_t i = 0; i < n; ++i) {

    if (rows[i].status) {

        total += rows[i].amount;
    }
}
```

### **Kernel B — Structure of Arrays**

```
for (size_t i = 0; i < n; ++i) {

    if (status[i]) {

        total += amount[i];
    }
}
```

### **Kernel C — Packed arrays with masking**

```
for (size_t i = 0; i < n; ++i) {

    total += amount[i] &
        (0 - (uint64_t)status[i]);
}
```

The native benchmark uses binary status values and nonnegative synthetic amounts.

Unsigned arithmetic is intentional for the experiment. This kernel is not a complete signed financial SUM implementation.

Compile and run:

```
cc -O3 -march=native \
  bench_native.c \
  -o bench_native

./bench_native
```

`-march=native` allows the compiler to target the current CPU. The resulting binary may not run on older processors.

## **13.9 Actual native benchmark results**

I compiled and executed the benchmark in the available Linux environment.

| Environment              | Observed configuration        |
| ------------------------ | ----------------------------- |
| CPU model reported by OS | AMD EPYC 9V74                 |
| Architecture             | x86-64                        |
| Compiler                 | GCC 14.2.0                    |
| Compiler options         | `-O3 -march=native`           |
| Rows                     | 2,000,000                     |
| Repetitions              | 5 per kernel                  |
| Predicate                | Pseudorandom binary status    |
| Result                   | Identical sum for all kernels |

### **Measured native scan times**

Best observed time across five repetitions — lower is better

AoS conditional**9.327 ms**

SoA conditional**1.917 ms**

SoA masking**1.261 ms**

Best-time SoA improvement

# **4.87×**

Best-time masking improvement

# **7.40×**

Observed microbenchmark results from one execution environment. Not production database performance or an isolated measurement of SIMD benefits.

### **All observed repetitions**

| Repetition | AoS           | SoA          | SoA masking  |
| ---------- | ------------- | ------------ | ------------ |
| 1          | 9.327 ms      | 2.105 ms     | 3.855 ms     |
| 2          | 10.997 ms     | 4.535 ms     | 1.849 ms     |
| 3          | 9.982 ms      | 1.917 ms     | 1.818 ms     |
| 4          | 18.742 ms     | 4.610 ms     | 1.918 ms     |
| 5          | 18.277 ms     | 4.467 ms     | 1.261 ms     |
| **Median** | **10.997 ms** | **4.467 ms** | **1.849 ms** |

Best

Median

0 ms3 ms6 ms9 ms12 msAoSSoAMasking

All three kernels returned:

```
4992600888
```

The experiment shows substantial improvement for the compact layout on this workload.

However, there are several confounding factors:

- The compiler may transform conditional expressions into branchless or SIMD instructions.
- The kernels execute in a fixed order.
- Cache warming and host scheduling can affect results.
- No hardware counters were collected.
- AoS and SoA differ in both memory layout and total working-set size.

Therefore, the measured speedup cannot be attributed exclusively to branch prediction or SIMD.

## **13.10 Actual Python benchmark results**

I also executed the supplied Python benchmark using 300,000 synthetic rows.

### **Measured Python execution times**

Dictionary aggregation**24.64 ms**

Packed aggregation only**29.69 ms**

Packing cost**95.92 ms**

Pack + aggregate**125.61 ms**

Single observed timing per operation. Both aggregate implementations produced identical results.

Result:

```
Count: 150063
Sum:   750256071
```

This is an especially valuable result.

The packed Python implementation was **slower**, not faster.

Why?

Python still performs interpreted iteration, integer boxing, condition evaluation and arbitrary-precision arithmetic. The conversion from dictionaries into packed arrays introduces additional work.

A compact data layout alone does not guarantee faster execution when the interpreter remains the dominant bottleneck.

The native C experiment demonstrates the potential benefit of compact layouts. The Python experiment demonstrates why the entire execution architecture matters.

## **13.11 Conversion break-even analysis**

Suppose:

- \\(T_p\\) = one-time packing cost.
- \\(T_r\\) = row-oriented scan cost.
- \\(T_c\\) = packed-column scan cost.
- \\(K\\) = number of repeated scans.

Packing becomes beneficial when:

\\[ T_p+KT_c\<KT_r \\]

Therefore:

\\[ K>\frac{T_p}{T_r-T_c} \\]

This requires:

\\[ T_r>T_c \\]

In our observed Python experiment:

\\[ T_r=24.64,\quad T_c=29.69 \\]

Since the packed scan itself is slower, there is no positive break-even point under those measured costs.

If a future native packed kernel reduces scan time to 5 ms, using the observed packing cost only as an illustrative input:

\\[ K>\frac{95.92}{24.64-5} \\]

\\[ K>4.88 \\]

Approximately five repeated scans would be needed to amortize packing.

This is one reason production analytical engines try to retain compact columnar representations rather than reconstruct them for every query.

## **13.12 Automated correctness tests**

The new tests cover:

| Test                               | Verified behavior                                                   |
| ---------------------------------- | ------------------------------------------------------------------- |
| Exact arithmetic and NULL handling | Large sums remain exact; all-NULL result is NULL                    |
| Input validation                   | Invalid boolean amount rejected                                     |
| Snapshot and recovery integration  | Historical visibility, private writes, rollback and durable restart |

The exact arithmetic test includes:

```
rows = [    {"status": 1, "amount_units": 2**63 - 1},    {"status": 1, "amount_units": 2**63 - 1},]
```

Expected result:

```
(2, 2**64 - 2)
```

The result exceeds the signed 64-bit range, but remains correct using Python's integer accumulator.

Actual test-suite output:

```
Ran 29 tests in 4.826s

OK
```

The archive was also checked for ZIP integrity.

## **13.13 Run MiniDB v0.11**

```
unzip minidb_v11.zip -d minidb_v11

cd minidb_v11

python3 -m unittest discover -v

python3 bench_python.py

cc -O3 -march=native \
  bench_native.c \
  -o bench_native

./bench_native
```

The inherited WAL implementation requires POSIX file locking, so macOS and Linux are the intended environments.

## **13.14 Implementation status and limitations**

| Capability                          | Status                   |
| ----------------------------------- | ------------------------ |
| Persistent WAL and crash recovery   | Retained                 |
| MVCC snapshot visibility            | Retained                 |
| Logical locks                       | Retained                 |
| Packed numeric columns              | Implemented              |
| NULL-aware filtered aggregate       | Implemented              |
| Exact integer accumulation          | Implemented              |
| Native AoS/SoA benchmark            | Implemented and executed |
| Branchless-expression benchmark     | Implemented and executed |
| Integrated native execution kernel  | Pending                  |
| Explicit SIMD intrinsics            | Laboratory below         |
| Persistent columnar storage         | Pending                  |
| Bounded streaming batch conversion  | Pending                  |
| Hardware-aware optimizer cost model | Theory only              |
| NUMA-local allocation               | Theory only              |
| Hardware PMU measurements           | Not performed            |

The current implementation materializes all visible rows before packing. It is not a bounded-memory vectorized engine.

It also inherits the earlier separation between the transaction/WAL subsystem and persistent page-storage subsystem.

The main engineering decision was to preserve correctness and the existing recovery architecture while introducing an experimental hardware-oriented execution representation.

# **14. Practical engineering laboratories**

These laboratories extend the executed MiniDB experiments. Unless explicitly identified as measured results in Section 13, the following experiments are provided for you to execute locally.

## **Laboratory 01 — Discover hardware topology**

On Linux:

```
lscpu

lscpu -e

lscpu --caches

numactl --hardware

free -h
```

On macOS:

```
sysctl -a | grep -E \
  'hw\.(cache|cpu|physicalcpu|logicalcpu|memsize)'
```

Record:

| Hardware attribute        | Record locally |
| ------------------------- | -------------- |
| CPU architecture          |                |
| Physical cores            |                |
| Logical CPUs              |                |
| L1 cache capacity         |                |
| L2 cache capacity         |                |
| Last-level cache capacity |                |
| Cache-line size           |                |
| NUMA nodes                |                |
| Physical memory           |                |
| SIMD instruction support  |                |
| OS base page size         |                |

Use this hardware inventory to choose appropriate benchmark working-set sizes.

## **Laboratory 02 — Cache hierarchy using pointer chasing**

Sequential scans can hide memory latency through prefetching and memory-level parallelism.

To investigate dependent memory latency, construct a randomized linked cycle inside an array.

```
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

static double now(void) {

    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return t.tv_sec + t.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {

    if (argc != 2) {
        return 1;
    }

    size_t bytes = strtoull(argv[1], NULL, 10);
    size_t n = bytes / sizeof(uint32_t);

    if (n < 2 || n > UINT32_MAX) {
        return 1;
    }

    uint32_t *next = malloc(n * sizeof(*next));
    uint32_t *order = malloc(n * sizeof(*order));

    if (!next || !order) {
        free(next);
        free(order);
        return 1;
    }

    for (size_t i = 0; i < n; ++i) {
        order[i] = (uint32_t)i;
    }

    srand(42);

    for (size_t i = n - 1; i > 0; --i) {

        size_t j = (size_t)rand() % (i + 1);

        uint32_t tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
    }

    for (size_t i = 0; i < n; ++i) {

        next[order[i]] =
            order[(i + 1) % n];
    }

    uint32_t index = order[0];

    free(order);

    // Warm up the traversal.
    for (size_t i = 0; i < n; ++i) {
        index = next[index];
    }

    const uint64_t iterations = 20000000;

    double start = now();

    for (uint64_t i = 0; i < iterations; ++i) {
        index = next[index];
    }

    double elapsed = now() - start;

    printf(
        "bytes=%zu ns/load=%.2f final=%u\n",
        n * sizeof(uint32_t),
        elapsed * 1e9 / iterations,
        index
    );

    free(next);
}
```

Save as `pointer_chase.c`.

```
cc -O3 pointer_chase.c -o pointer_chase
```

Run different working sets:

```
for size in \
  4096 \
  16384 \
  32768 \
  65536 \
  262144 \
  1048576 \
  4194304 \
  16777216 \
  67108864 \
  268435456
do
  ./pointer_chase "$size"
done
```

Expected pattern:

0 ns30 ns60 ns90 ns120 ns4 KiB16 KiB32 KiB64 KiB256 KiB1 MiB4 MiB16 MiB64 MiB256 MiB

The chart is synthetic. Your measured transitions depend on cache capacity, associativity, TLB behavior and memory architecture.

This laboratory helps explain why large in-memory hash tables and B-tree traversals can become latency-bound.

## **Laboratory 03 — Branch prediction experiment**

Modify `bench_native.c` to generate three status distributions.

Sorted:

```
status[i] = i >= n / 2;
```

Alternating:

```
status[i] = i & 1;
```

Pseudorandom:

```
status[i] = next() & 1;
```

All three can have approximately 50% selectivity, but different predictability.

Compile a normal optimized version:

```
cc -O3 -march=native \
  bench_native.c -o bench_native
```

For GCC, an additional experiment can disable vectorization and common if-conversion passes:

```
gcc -O3 \
  -fno-tree-vectorize \
  -fno-if-conversion \
  -fno-if-conversion2 \
  bench_native.c \
  -o bench_scalar
```

These flags do not guarantee that every source conditional becomes a machine branch.

Inspect the assembly:

```
objdump -d bench_scalar
```

Collect:

```
perf stat \
  -e cycles,instructions,branches,branch-misses \
  ./bench_scalar
```

Compare branch miss rate, IPC and elapsed time.

## **Laboratory 04 — Explicit SIMD using AVX2**

This laboratory targets x86 processors supporting AVX2.

```
#include <immintrin.h>
#include <stdint.h>
#include <stddef.h>

uint64_t sum_avx2(
    const uint64_t *values,
    size_t n
) {

    __m256i acc = _mm256_setzero_si256();

    size_t i = 0;

    for (; i + 3 < n; i += 4) {

        __m256i v = _mm256_loadu_si256(
            (const __m256i *)(values + i)
        );

        acc = _mm256_add_epi64(acc, v);
    }

    uint64_t lanes[4];

    _mm256_storeu_si256(
        (__m256i *)lanes,
        acc
    );

    uint64_t result =
        lanes[0] + lanes[1] +
        lanes[2] + lanes[3];

    for (; i < n; ++i) {
        result += values[i];
    }

    return result;
}
```

Compile the kernel:

```
cc -O3 -mavx2 -c simd_sum.c
```

Inspect assembly:

```
objdump -d simd_sum.o
```

Look for packed integer operations such as `vpaddq`.

The kernel implements unsigned modular arithmetic. A production SQL aggregate must implement its required overflow and NULL semantics.

Do not execute AVX2 code on unsupported processors. On Apple Silicon, use ARM NEON intrinsics or compiler auto-vectorization instead.

## **Laboratory 05 — False sharing**

Create `false_sharing.c`:

```
#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

typedef struct {
    _Alignas(64) _Atomic uint64_t value;
} Padded;

_Alignas(64) static _Atomic uint64_t compact[2];

static Padded padded[2];

typedef struct {
    _Atomic uint64_t *counter;
    uint64_t iterations;
} Work;

static void *run(void *arg) {

    Work *w = arg;

    for (uint64_t i = 0; i < w->iterations; ++i) {

        atomic_fetch_add_explicit(
            w->counter,
            1,
            memory_order_relaxed
        );
    }

    return NULL;
}

static double now(void) {

    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return t.tv_sec + t.tv_nsec * 1e-9;
}

static void benchmark(int separated) {

    pthread_t threads[2];

    Work work[2];

    for (int i = 0; i < 2; ++i) {

        work[i].counter = separated
            ? &padded[i].value
            : &compact[i];

        atomic_store(work[i].counter, 0);

        work[i].iterations = 10000000;
    }

    double start = now();

    for (int i = 0; i < 2; ++i) {

        if (pthread_create(
            &threads[i],
            NULL,
            run,
            &work[i]
        ) != 0) {
            return;
        }
    }

    for (int i = 0; i < 2; ++i) {
        pthread_join(threads[i], NULL);
    }

    printf(
        "%s: %.3f seconds\n",
        separated ? "padded" : "compact",
        now() - start
    );
}

int main(void) {

    benchmark(0);
    benchmark(1);

    return 0;
}
```

Compile:

```
cc -O3 -std=c11 -pthread \
  false_sharing.c \
  -o false_sharing

./false_sharing
```

On a supported Linux system:

```
perf c2c record -- ./false_sharing

perf c2c report
```

The experiment assumes 64-byte cache lines. Adapt alignment to the actual hardware.

For rigorous measurements, pin workers to distinct physical cores, randomize experiment order and repeat multiple times.

## **Laboratory 06 — NUMA local versus remote memory**

Requires a Linux machine exposing at least two suitable NUMA nodes.

First inspect:

```
numactl --hardware
```

Local CPU and memory:

```
numactl \
  --cpunodebind=0 \
  --membind=0 \
  ./pointer_chase 268435456
```

CPU on node 0, memory on node 1:

```
numactl \
  --cpunodebind=0 \
  --membind=1 \
  ./pointer_chase 268435456
```

Compare:

| Measurement            | Local   | Remote  |
| ---------------------- | ------- | ------- |
| Dependent load latency | Measure | Measure |
| Cycles                 | Measure | Measure |
| IPC                    | Measure | Measure |
| LLC misses             | Measure | Measure |

Do not run this experiment on a single-node machine or assume that a VM exposes the host's actual NUMA topology.

## **Laboratory 07 — SQL Server row mode versus batch mode**

Use a disposable database with a representative analytical transaction table.

```
CREATE TABLE dbo.hardware_transactions (
    transaction_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,
    amount_units BIGINT NOT NULL,
    status TINYINT NOT NULL,
    currency_id INT NOT NULL,
    padding CHAR(100) NULL
);
```

Generate synthetic rows:

```
WITH numbers AS (
    SELECT TOP (1000000)
        ROW_NUMBER() OVER (
            ORDER BY (SELECT NULL)
        ) AS n
    FROM sys.all_objects AS a
    CROSS JOIN sys.all_objects AS b
)
INSERT INTO dbo.hardware_transactions
SELECT
    n,
    n % 100000,
    n % 1000000,
    n % 2,
    n % 10,
    REPLICATE('x', 100)
FROM numbers;
```

Capture the rowstore query:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    currency_id,
    SUM(CAST(amount_units AS DECIMAL(38,0)))
FROM dbo.hardware_transactions
WHERE status = 1
GROUP BY currency_id
OPTION (MAXDOP 1);
```

Create a nonclustered columnstore index:

```
CREATE NONCLUSTERED COLUMNSTORE INDEX
    ncci_hardware_transactions
ON dbo.hardware_transactions (
    amount_units,
    status,
    currency_id
);
```

Repeat the query and inspect the actual plan.

Compare:

| Metric                | Rowstore baseline | Columnstore candidate |
| --------------------- | ----------------- | --------------------- |
| Actual execution mode | Inspect           | Inspect               |
| CPU time              | Measure           | Measure               |
| Elapsed time          | Measure           | Measure               |
| Logical reads         | Measure           | Measure               |
| Rows processed        | Measure           | Measure               |
| Memory grant          | Inspect           | Inspect               |

The optimizer may choose batch mode even for the original rowstore query on supported configurations. Verify the actual plan rather than assuming the execution mode.

## **Laboratory 08 — SQL Server parallel scaling**

Run the analytical query with:

```
OPTION (MAXDOP 1);
```

Then repeat with `MAXDOP` values 2, 4, 8 and higher only where appropriate.

Calculate:

\\[ S(N)=\frac{T_1}{T_N} \\]

\\[ E(N)=\frac{S(N)}N \\]

Record actual worker behavior and wait-statistics deltas.

Investigate where scaling stops improving and whether memory bandwidth, synchronization or another resource becomes dominant.

## **Laboratory 09 — PostgreSQL JIT and parallelism**

Create:

```
CREATE TABLE hardware_transactions AS
SELECT
    id AS transaction_id,
    id % 100000 AS account_id,
    id % 1000000 AS amount_units,
    id % 2 AS status,
    id % 10 AS currency_id
FROM generate_series(
    1::bigint,
    5000000::bigint
) AS g(id);

ANALYZE hardware_transactions;
```

Run a serial, non-JIT baseline:

```
SET max_parallel_workers_per_gather = 0;
SET jit = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    currency_id,
    SUM(amount_units * 3 + 7)
FROM hardware_transactions
WHERE status = 1
GROUP BY currency_id;
```

Enable JIT:

```
SET jit = on;
SET jit_above_cost = 0;
```

Repeat.

Then test parallel execution:

```
SET max_parallel_workers_per_gather = 4;
```

Record:

| Configuration     | Execution time | JIT time | Workers launched |
| ----------------- | -------------- | -------- | ---------------- |
| Serial, JIT off   | Measure        | —        | 0                |
| Serial, JIT on    | Measure        | Measure  | 0                |
| Parallel, JIT off | Measure        | —        | Inspect          |
| Parallel, JIT on  | Measure        | Measure  | Inspect          |

The optimizer is not required to choose a parallel plan merely because parallel workers are permitted.

## **Laboratory 10 — MySQL index locality and covering access**

Create:

```
CREATE TABLE hardware_transactions (
    transaction_id BIGINT PRIMARY KEY,
    account_id BIGINT NOT NULL,
    amount_units BIGINT NOT NULL,
    status TINYINT NOT NULL,
    currency_id INT NOT NULL,
    padding CHAR(100),
    INDEX ix_account (account_id)
) ENGINE=InnoDB;
```

Populate the table with a large synthetic dataset using your existing data-generation tooling.

Run:

```
EXPLAIN ANALYZE
SELECT SUM(amount_units)
FROM hardware_transactions
WHERE account_id BETWEEN 1000 AND 20000;
```

Create a covering index:

```
CREATE INDEX ix_account_amount
ON hardware_transactions (
    account_id,
    amount_units
);
```

Repeat the query.

Investigate whether avoiding clustered-record lookups reduces:

- Execution time.
- Logical page accesses.
- Random memory access.
- CPU cycles per returned row.
- Cache misses.

A covering index can improve read locality but increases storage consumption, index maintenance and WAL/redo generation.

This connects Lesson 31 directly with Lessons 23 and 30.

## **Laboratory 11 — MiniDB correctness and performance**

Run:

```
python3 -m unittest discover -v

python3 bench_python.py

cc -O3 -march=native \
  bench_native.c -o bench_native

./bench_native
```

Then modify the benchmarks to test:

| Variable               | Candidate values                       |
| ---------------------- | -------------------------------------- |
| Row count              | 10K, 100K, 1M, 2M                      |
| Predicate selectivity  | 1%, 10%, 50%, 90%, 100%                |
| Row width              | 16, 32, 64, 128 bytes                  |
| Data order             | Sorted, random, clustered              |
| Compiler optimization  | `-O0`, `-O2`, `-O3`                    |
| Architecture targeting | Generic versus native                  |
| Representation         | Dictionary, packed array, native array |

Preserve identical input data and result checks across comparable kernels.

The additional standalone C laboratories are not included in the ZIP package; their source is provided in this lesson.

# **15. Enterprise banking hardware optimization**

## **15.1 Case study — Payment processing CPU saturation**

Suppose a payment platform processes 20,000 transactions per second.

Each transaction consumes an average of 0.8 milliseconds of CPU time.

The required CPU service capacity is:

\\[ C=\lambda T\_{\text{CPU}} \\]

\\[ C=20000\times0.0008=16 \\]

Approximately 16 fully utilized CPU-core equivalents.

If the operational utilization target is 65%:

\\[ C\_{\text{provisioned}}= \frac{16}{0.65} \approx24.62 \\]

At least 25 equivalent cores under this simplified model.

This does not account for SMT efficiency, heterogeneous cores, workload bursts, failover capacity or background database activity.

### **Banking workload CPU capacity calculator**

Transaction throughput**20,000 TPS**

CPU service time per transaction**0.80 ms**

Target CPU utilization**65%**

Required CPU service capacity

# **16.0**

Core equivalents

Modeled provisioned capacity

# **25**

Equivalent cores

If hardware-aware execution reduces CPU service time from 0.8 ms to 0.5 ms:

\\[ C\_{\text{new}}=20000\times0.0005=10 \\]

At 65% utilization:

\\[ \left\lceil\frac{10}{0.65}\right\rceil=16 \\]

The modeled provisioned requirement decreases from 25 to 16 core equivalents.

That is a potential capacity reduction of 36%, assuming the workload remains CPU-bound and other requirements remain unchanged.

## **15.2 Case study — End-of-day settlement**

Suppose an end-of-day settlement process scans 500 million transaction rows.

Full row width:

```
128 bytes
```

Required fields:

```
Account ID: 8 bytes
Amount:     8 bytes
Status:     1 byte
Currency:   2 bytes
```

Total required column width:

```
19 bytes
```

Full-row footprint:

\\[ 500000000\times128=64\text{ GB} \\]

Required-column footprint:

\\[ 500000000\times19=9.5\text{ GB} \\]

### **Settlement scan — theoretical memory footprint**

**Full rows**64 GB

**Required columns**9.5 GB

Footprint reduction

# **85.2%**

Data-volume ratio

# **6.74×**

Illustrative uncompressed layout calculation, not a measured settlement runtime.

This workload is a strong candidate for columnar storage, batch execution and local partial aggregation.

However, converting the entire operational database to columnar storage may harm point lookups and high-frequency transactional updates.

A hybrid operational and analytical architecture can be more appropriate.

## **15.3 Case study — Fraud detection hash join**

A fraud detection query joins recent payments against a large set of merchant and customer risk attributes.

Potential bottlenecks:

| Symptom                    | Possible cause                   |
| -------------------------- | -------------------------------- |
| High LLC MPKI              | Large random-access hash table   |
| Low IPC                    | Dependent memory accesses        |
| High branch miss rate      | Irregular probe chains           |
| Poor worker scaling        | Memory bandwidth saturation      |
| High remote memory traffic | NUMA-unaware allocation          |
| Uneven worker completion   | Skewed merchant or customer keys |

Candidate improvements include:

- Filter build-side rows before constructing the hash table.
- Project only necessary join keys and payloads.
- Partition the hash table when locality benefits justify the extra passes.
- Use compact key representations.
- Process probes in batches.
- Investigate skew and worker distribution.
- Avoid unnecessary object allocation.

These improvements can be more valuable than simply increasing query parallelism.

## **15.4 Case study — Hot account contention**

A popular settlement account receives concurrent updates from thousands of payments.

The bottleneck might occur at several layers:

\#chatgpt-mermaid-\_r_73u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_73u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_73u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_73u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_73u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_73u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_73u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_73u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_73u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_73u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_73u\_ p{margin:0;}#chatgpt-mermaid-\_r_73u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_73u\_ .label text,#chatgpt-mermaid-\_r_73u\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ .node rect,#chatgpt-mermaid-\_r_73u\_ .node circle,#chatgpt-mermaid-\_r_73u\_ .node ellipse,#chatgpt-mermaid-\_r_73u\_ .node polygon,#chatgpt-mermaid-\_r_73u\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .rough-node .label text,#chatgpt-mermaid-\_r_73u\_ .node .label text,#chatgpt-mermaid-\_r_73u\_ .image-shape .label,#chatgpt-mermaid-\_r_73u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_73u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .rough-node .label,#chatgpt-mermaid-\_r_73u\_ .node .label,#chatgpt-mermaid-\_r_73u\_ .image-shape .label,#chatgpt-mermaid-\_r_73u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_73u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_73u\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_73u\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_73u\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_73u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_73u\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_73u\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_73u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_73u\_ .icon-shape,#chatgpt-mermaid-\_r_73u\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_73u\_ .icon-shape p,#chatgpt-mermaid-\_r_73u\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_73u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_73u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_73u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_73u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_73u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_73u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_73u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_73u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_73u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .node rect,#chatgpt-mermaid-\_r_73u\_ .node circle,#chatgpt-mermaid-\_r_73u\_ .node ellipse,#chatgpt-mermaid-\_r_73u\_ .node polygon,#chatgpt-mermaid-\_r_73u\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_73u\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_73u\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_73u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Concurrent account updatesLogical row lockIn-memory page latchAtomic synchronizationCache-line ownershiptransferCPU interconnect traffic

These layers must be diagnosed separately.

| Bottleneck       | Possible response                              |
| ---------------- | ---------------------------------------------- |
| Logical row lock | Redesign transaction scope or account model    |
| Page latch       | Investigate hot-page layout and access pattern |
| Shared counter   | Use local counters where semantics permit      |
| False sharing    | Separate independent mutable structures        |
| WAL flush        | Improve persistence throughput                 |
| NUMA traffic     | Investigate worker and memory placement        |

Do not remove required financial serialization simply to improve throughput.

A design that partitions balances or introduces asynchronous consolidation must still preserve ledger invariants, overdraft rules and reconciliation guarantees.

## **15.5 Hardware-aware workload classification**

| Banking workload       | Dominant design priorities               |
| ---------------------- | ---------------------------------------- |
| Account balance lookup | Low latency, index locality              |
| Payment authorization  | Predictable P99, locking, durable commit |
| Ledger posting         | Atomicity, WAL throughput, contention    |
| Fraud detection        | Hash locality, parallel execution        |
| End-of-day settlement  | Memory bandwidth, columnar scans         |
| Reconciliation         | Sequential access, exact aggregation     |
| Regulatory reporting   | Compression, projection, batch execution |
| Customer history       | Index range scans, pagination            |
| CDC processing         | Log decoding and sequential throughput   |

There is no single optimal hardware configuration for every banking workload.

## **15.6 Performance investigation decision tree**

\#chatgpt-mermaid-\_r_73v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_73v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_73v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_73v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_73v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_73v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_73v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_73v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_73v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_73v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_73v\_ p{margin:0;}#chatgpt-mermaid-\_r_73v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_73v\_ .label text,#chatgpt-mermaid-\_r_73v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ .node rect,#chatgpt-mermaid-\_r_73v\_ .node circle,#chatgpt-mermaid-\_r_73v\_ .node ellipse,#chatgpt-mermaid-\_r_73v\_ .node polygon,#chatgpt-mermaid-\_r_73v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ .rough-node .label text,#chatgpt-mermaid-\_r_73v\_ .node .label text,#chatgpt-mermaid-\_r_73v\_ .image-shape .label,#chatgpt-mermaid-\_r_73v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_73v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ .rough-node .label,#chatgpt-mermaid-\_r_73v\_ .node .label,#chatgpt-mermaid-\_r_73v\_ .image-shape .label,#chatgpt-mermaid-\_r_73v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_73v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_73v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_73v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_73v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_73v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_73v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_73v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_73v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_73v\_ .icon-shape,#chatgpt-mermaid-\_r_73v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_73v\_ .icon-shape p,#chatgpt-mermaid-\_r_73v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_73v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_73v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_73v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_73v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_73v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_73v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_73v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_73v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_73v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_73v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_73v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_73v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_73v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_73v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ .node rect,#chatgpt-mermaid-\_r_73v\_ .node circle,#chatgpt-mermaid-\_r_73v\_ .node ellipse,#chatgpt-mermaid-\_r_73v\_ .node polygon,#chatgpt-mermaid-\_r_73v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_73v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_73v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_73v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_73v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database latency orthroughput problemCPU service time high?Investigate locks storageWAL and networkInstruction count excessive?Optimize query plan andalgorithmic workIPC unusually low?Cache or TLB misses high?Investigate locality layoutNUMA and memoryBranch misses high?Investigate predicates andcontrol flowInvestigate dependenciesand execution stallsParallel scaling poor?Investigate bandwidth skewand synchronizationInvestigate CPU capacity andfrequencyNoYesYesNoYesYesNoYesNoNoYesNo

IPC and other counter thresholds must be interpreted relative to the actual workload and processor architecture.

## **15.7 Engineering decision matrix**

| Technique              | Prefer when                                 | Avoid assuming                         |
| ---------------------- | ------------------------------------------- | -------------------------------------- |
| Columnar layout        | Few columns scanned across many rows        | Always faster for point lookups        |
| SIMD                   | Regular fixed-width numeric processing      | Lane count equals speedup              |
| Branchless processing  | Unpredictable inexpensive predicates        | Always faster than branches            |
| Cache partitioning     | Large random-access hash tables             | Partitioning overhead is negligible    |
| Huge pages             | Large allocations with translation pressure | Every workload benefits                |
| NUMA-local allocation  | Measured remote-memory bottleneck           | CPU affinity alone solves locality     |
| Per-worker aggregation | Associative mergeable operations            | All business operations are mergeable  |
| Cache-line padding     | Confirmed false sharing                     | Padding is free                        |
| Software prefetch      | Predictable future addresses                | More prefetching is always better      |
| JIT compilation        | Long CPU-intensive expressions              | Compilation has no cost                |
| Higher DOP             | Workload has available parallel capacity    | More workers always improve throughput |
| Covering index         | Repeated expensive base-row lookups         | Additional write cost is irrelevant    |

## **15.8 Benchmark engineering anti-patterns**

| Anti-pattern                                 | Problem                               |
| -------------------------------------------- | ------------------------------------- |
| Measuring only elapsed time                  | Cannot identify hardware bottleneck   |
| Comparing different result sets              | Invalid performance comparison        |
| Ignoring conversion cost                     | Overstates columnar benefit           |
| Reporting only best time                     | Hides variability                     |
| Running a single repetition                  | Weak reproducibility                  |
| Ignoring compiler transformations            | Incorrect algorithm attribution       |
| Comparing warm and cold workloads            | Confounded cache state                |
| Ignoring NUMA placement                      | Uncontrolled memory latency           |
| Assuming all logical CPUs are equivalent     | Incorrect capacity model              |
| Treating logical reads as cache misses       | Confuses database and hardware layers |
| Ignoring overflow                            | Financial correctness failure         |
| Benchmarking without concurrent workload     | May miss contention                   |
| Using production for destructive experiments | Operational risk                      |

## **15.9 Production readiness checklist**

**Hardware optimization readiness**

0 / 20

Hardware topology and effective CPU quota are documented.

CPU time and elapsed time are measured separately.

Execution plans and actual row counts have been investigated.

Hardware counter semantics are understood for the processor.

Cache and TLB behavior are measured where relevant.

NUMA allocation and worker placement have been investigated.

Parallelism is tuned against measured scaling curves.

Memory bandwidth saturation is considered.

Spinlock and latch contention are monitored.

False sharing is investigated before adding padding.

Benchmark inputs and outputs are identical across implementations.

Warm-up and repeated measurements are included.

Median and tail latency are recorded.

Data conversion and materialization costs are included.

Compiler options and generated instructions are recorded.

NULL, overflow and financial arithmetic semantics are preserved.

MVCC visibility and recovery guarantees remain intact.

Performance regressions are tested under realistic concurrency.

Optimization results are correlated with application SLOs.

Hardware configuration changes have rollback procedures.

This is a production engineering checklist, not a knowledge assessment.

## **15.10 Architecture Decision Record**

**ADR-MINIDB-011 — Hardware-aware packed execution**

| Field                       | Decision                                                                        |
| --------------------------- | ------------------------------------------------------------------------------- |
| Status                      | Accepted for educational implementation                                         |
| Context                     | Dictionary-based rows have substantial representation and interpreter overhead  |
| Representation              | Packed status, amount and validity vectors                                      |
| Execution                   | Filtered numeric aggregate                                                      |
| Numeric contract            | Signed 64-bit input, exact Python integer sum                                   |
| NULL handling               | Explicit validity vector                                                        |
| Transaction visibility      | Reuse inherited MVCC scan                                                       |
| Durability                  | Retain v0.10 WAL protocol                                                       |
| Persistent format           | No changes                                                                      |
| Native implementation       | Separate C microbenchmark                                                       |
| Native database integration | Deferred                                                                        |
| Shared column cache         | Not introduced                                                                  |
| Validation                  | 29 passing automated tests                                                      |
| Performance finding         | Native compact layout improved measured scan time; Python packing did not       |
| Primary trade-off           | Correctness and experimental simplicity over full execution-engine optimization |

# **16. References, summary and next lesson**

## **16.1 Foundational books and research**

| Reference                                                                                                        | Subject                                        |
| ---------------------------------------------------------------------------------------------------------------- | ---------------------------------------------- |
| Hennessy and Patterson, *Computer Architecture: A Quantitative Approach*                                         | CPU and memory architecture                    |
| Bryant and O'Hallaron, *Computer Systems: A Programmer's Perspective*                                            | Machine-level programming and memory hierarchy |
| Boncz, Zukowski and Nes, *MonetDB/X100: Hyper-Pipelining Query Execution*                                        | Vectorized database execution                  |
| Manegold, Boncz and Kersten, *Optimizing Database Architecture for the New Bottleneck: Memory Access*            | Cache-conscious database algorithms            |
| Kim et al., *Sort vs. Hash Revisited: Fast Join Implementation on Modern Multi-Core CPUs*                        | Hardware-aware join algorithms                 |
| Williams, Waterman and Patterson, *Roofline: An Insightful Visual Performance Model for Multicore Architectures* | Roofline performance model                     |
| Amdahl, *Validity of the Single Processor Approach to Achieving Large Scale Computing Capabilities*              | Parallel speedup                               |
| Brendan Gregg, *Systems Performance*                                                                             | System and hardware profiling                  |

## **16.2 Hardware and operating-system references**

| Reference                                                                                                                                      | Subject                           |
| ---------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------- |
| [Intel Software Developer Manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html?utm_source=chatgpt.com) | CPU architecture and instructions |
| [Intel Intrinsics Guide](https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html?utm_source=chatgpt.com)                      | SIMD intrinsics                   |
| [Arm Developer](https://developer.arm.com/?utm_source=chatgpt.com)                                                                             | ARM architecture, NEON and SVE    |
| [Linux perf documentation](https://perf.wiki.kernel.org/?utm_source=chatgpt.com)                                                               | Hardware profiling                |
| [Linux NUMA memory policy](https://docs.kernel.org/admin-guide/mm/numa_memory_policy.html?utm_source=chatgpt.com)                              | Memory placement                  |
| [Linux HugeTLB pages](https://docs.kernel.org/admin-guide/mm/hugetlbpage.html?utm_source=chatgpt.com)                                          | Huge pages                        |
| [Linux cgroup v2](https://docs.kernel.org/admin-guide/cgroup-v2.html?utm_source=chatgpt.com)                                                   | CPU and memory controls           |
| [FlameGraph repository](https://github.com/brendangregg/FlameGraph?utm_source=chatgpt.com)                                                     | Stack visualization               |
| [Apple Instruments](https://developer.apple.com/documentation/xcode/instruments?utm_source=chatgpt.com)                                        | macOS performance profiling       |

## **16.3 SQL Server references**

| Documentation                                                                                                                                                                       | Subject                          |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------- |
| [Thread and task architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/thread-and-task-architecture-guide?utm_source=chatgpt.com)                          | SQLOS scheduling                 |
| [Soft-NUMA](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/soft-numa-sql-server?utm_source=chatgpt.com)                                                    | CPU topology                     |
| [Query processing architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)                        | Execution modes                  |
| [Columnstore indexes overview](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-overview?utm_source=chatgpt.com)                              | Columnar storage                 |
| [Intelligent query processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?utm_source=chatgpt.com)                          | Batch mode and adaptive features |
| [sys.dm_os_schedulers](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-schedulers-transact-sql?utm_source=chatgpt.com)         | Scheduler diagnostics            |
| [sys.dm_os_spinlock_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-spinlock-stats-transact-sql?utm_source=chatgpt.com) | Spinlock diagnostics             |

## **16.4 PostgreSQL references**

| Documentation                                                                                                           | Subject                       |
| ----------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [Executor internals](https://www.postgresql.org/docs/18/executor.html?utm_source=chatgpt.com)                           | Query execution               |
| [Parallel query](https://www.postgresql.org/docs/18/parallel-query.html?utm_source=chatgpt.com)                         | Parallel execution            |
| [JIT compilation](https://www.postgresql.org/docs/18/jit.html?utm_source=chatgpt.com)                                   | Native expression compilation |
| [Resource consumption settings](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com) | Memory and huge pages         |
| [Monitoring statistics](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)                | Runtime diagnostics           |
| [PostgreSQL source repository](https://github.com/postgres/postgres/tree/REL_18_STABLE?utm_source=chatgpt.com)          | Source investigation          |

## **16.5 MySQL references**

| Documentation                                                                                                   | Subject                 |
| --------------------------------------------------------------------------------------------------------------- | ----------------------- |
| [InnoDB buffer pool](https://dev.mysql.com/doc/refman/8.4/en/innodb-buffer-pool.html?utm_source=chatgpt.com)    | Memory architecture     |
| [Adaptive hash index](https://dev.mysql.com/doc/refman/8.4/en/innodb-adaptive-hash.html?utm_source=chatgpt.com) | Search optimization     |
| [Hash join optimization](https://dev.mysql.com/doc/refman/8.4/en/hash-joins.html?utm_source=chatgpt.com)        | Hash joins              |
| [EXPLAIN](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)                          | Execution diagnostics   |
| [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com)    | Runtime instrumentation |
| [MySQL source repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                         | Source investigation    |

The references are provided as technical study resources. I have not live-verified every documentation URL, source symbol or version-specific configuration field during this lesson.

The MiniDB test suite and the two supplied benchmark programs were actually executed. The other laboratory programs, database SQL experiments, hardware-counter examples and theoretical models have not been independently executed or measured in this session.

## **16.6 Complete hardware optimization mental model**

## **16.7 Essential engineering conclusions**

| Concept                | Principle to retain                                 |
| ---------------------- | --------------------------------------------------- |
| IPC                    | Instructions completed per CPU cycle                |
| ILP                    | Overlap independent machine operations              |
| Out-of-order execution | Execute ready work while other operations stall     |
| Branch prediction      | Reduce pipeline disruption from control flow        |
| Cache locality         | Reuse nearby and recently accessed data             |
| Cache line             | Hardware transfer and coherence unit                |
| TLB                    | Cache virtual-to-physical address translations      |
| Huge pages             | Increase translation coverage                       |
| NUMA                   | Memory access cost depends on placement             |
| MESI                   | Coordinate cached copies across cores               |
| False sharing          | Independent variables can contend on one cache line |
| SIMD                   | Process multiple packed values per instruction      |
| Vectorized execution   | Amortize per-row execution overhead                 |
| SoA                    | Improve access efficiency for selected columns      |
| Memory bandwidth       | Limits large streaming workloads                    |
| Memory latency         | Limits dependent random accesses                    |
| Amdahl's Law           | Serial work limits parallel speedup                 |
| Roofline               | Compute and bandwidth jointly constrain performance |
| Hardware counters      | Provide evidence of microarchitectural behavior     |
| Flame graphs           | Reveal sampled execution hotspots                   |

The most important result from today's implementation is not the 7.4× best-time native benchmark improvement.

It is the contrast between the native and Python experiments.

**Changing the data representation improved the native workload substantially, but made the Python workload slower once interpretation and conversion costs were included.**

Hardware-aware optimization must therefore consider the entire execution path, not just an isolated algorithm.

# **Phase 02 — Learning progress**

**Advanced Database Internals Engineering**

11 / 12 lessons

21

Database Engine Source Code & Architecture

22

Physical Row & Page Internals

23

Advanced B-Tree Implementation

24

Buffer Pool Implementation

25

Query Execution Engine Implementation

26

Query Optimizer Implementation

27

Advanced Cardinality Estimation

28

Transaction Manager Internals

29

Lock Manager & Latch Internals

30

WAL, Redo, Undo & Recovery Implementation

31

Database CPU & Hardware Optimization

32

Build a Mini Relational Database Engine

Next

Phase 02 coverage

# **91.7%**

Master curriculum coverage

# **31 / 104**

29.8%

Progress represents lesson coverage, not assessed mastery or completion of all laboratories.

# **Next lesson — Lesson 32**

Phase 02 · Final integration capstone

# **Build a Mini Relational Database Engine**

Lesson 32 is the culmination of Phase 02. Rather than introducing another isolated subsystem, we will focus on integrating the components developed throughout Lessons 21–31 into MiniDB v1.0.

The main challenge is closing the architectural gaps between persistent page storage, query optimization, execution, transactional visibility and WAL recovery.

**Reusable lesson prompt**

Start Lesson 32 — Build a Mini Relational Database Engine. Complete Phase 02 Advanced Database Internals Engineering with an end-to-end MiniDB v1.0 integration capstone based on our actual MiniDB v0.2–v0.11 implementations. Include relational database architecture, SQL parser, binder, schema catalog, data types, persistent slotted pages, heap storage, B+ tree indexes, buffer pool, logical and physical execution plans, cost-based optimizer, cardinality estimation, row and batch execution, joins, sorting, aggregation, transaction manager, MVCC, logical locks, latches, deadlock handling, persistent WAL, checkpoints, crash recovery, hardware-aware execution, transaction visibility across operators, storage and recovery integration, financial correctness, architecture decision records, differential testing against established database engines, randomized testing, concurrency tests, crash-injection tests, reproducible performance benchmarks, enterprise banking ledger and payment capstone, production limitations, source-code package and Phase 02 integration review. Distinguish implemented features from architectural proposals and execute the available tests. No knowledge assessment.

&#x20;Copy promptStart Lesson 32&#x20;

After Lesson 32, we will move into **Phase 03 — Database Reliability Engineering (DBRE)**, covering production availability, replication, backup and restore, disaster recovery, capacity planning, observability, incident response, chaos engineering and zero-downtime database migration.
