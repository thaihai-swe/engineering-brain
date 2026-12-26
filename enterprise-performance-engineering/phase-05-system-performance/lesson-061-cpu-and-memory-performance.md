# **Lesson 61 — CPU & Memory Performance**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension      | Scope                                                                     |
| ----------------------- | ------------------------------------------------------------------------- |
| Lesson                  | 61 of 104                                                                 |
| Phase                   | 05 of 08                                                                  |
| Phase progress          | 03 of 16                                                                  |
| Previous implementation | BankPerf v0.2                                                             |
| Target implementation   | BankPerf v0.3                                                             |
| Engineering level       | Advanced hardware-aware performance engineering                           |
| Technologies            | Intel, AMD, Apple Silicon, SQL Server, PostgreSQL, MySQL, .NET, Python, C |
| Learning standard       | 16 sections                                                               |
| Knowledge assessment    | None                                                                      |

In Lesson 31, we investigated hardware-aware database execution. In Lesson 59, we established end-to-end performance measurement, and in Lesson 60, we examined operating system scheduling, virtual memory and resource accounting.

Today, we move deeper into processor microarchitecture and the physical memory hierarchy.

The central engineering principle of this lesson is:

**The cost of an algorithm is determined not only by how many operations it performs, but also by how efficiently those operations execute on real hardware.**

Two algorithms with identical \\(O(n)\\) complexity can have radically different performance because of memory locality, instruction dependencies, branch prediction, vectorization and cache coherence.

## **1. Modern CPU architecture fundamentals**

### **1.1 From application code to processor execution**

Consider a simple financial aggregation:

```csharp
long total = 0;

foreach (long amount in amounts)
{
    total += amount;
}
```

At the application level, this is a linear aggregation.

At the hardware level, the processor must fetch instructions, translate addresses, retrieve data, execute arithmetic, resolve dependencies and retire instructions.

Every abstraction introduces different opportunities and constraints for performance optimization.

### **1.2 Instruction set architecture versus microarchitecture**

| Dimension              | ISA                                             | Microarchitecture                              |
| ---------------------- | ----------------------------------------------- | ---------------------------------------------- |
| Meaning                | Software-visible instruction contract           | Internal processor implementation              |
| Examples               | x86-64, AArch64                                 | Zen, Intel Core designs, Apple M-series cores  |
| Defines                | Instructions, registers, architectural behavior | Pipelines, caches, predictors, execution units |
| Software compatibility | Directly relevant                               | Usually transparent                            |
| Performance            | Does not uniquely determine speed               | Strongly influences execution cost             |

Two processors implementing the same ISA may have substantially different performance characteristics.

### **1.3 Modern instruction execution pipeline**

| Stage    | Responsibility                            | Possible bottleneck             |
| -------- | ----------------------------------------- | ------------------------------- |
| Fetch    | Retrieve instructions                     | Instruction cache misses        |
| Decode   | Interpret instructions                    | Decoder bandwidth               |
| Rename   | Remove false register dependencies        | Physical register pressure      |
| Dispatch | Allocate execution resources              | Queue capacity                  |
| Schedule | Select ready operations                   | Operand dependencies            |
| Execute  | Perform computation and memory operations | Port contention, cache misses   |
| Retire   | Commit architectural results              | Earlier incomplete instructions |

Actual stage organization varies by processor.

### **1.4 Pipelining**

Pipelining allows multiple instructions to occupy different processing stages simultaneously.

Illustrative five-stage pipeline: fetch, decode, execute, memory and retire. Four instructions overlap across eight cycles.

An ideal five-stage pipeline executing 100 instructions takes approximately 104 cycles, rather than 500 cycles for a non-overlapped five-cycle execution model.

Real processors experience stalls, dependencies, branch recovery and resource conflicts.

### **1.5 Superscalar execution**

A superscalar processor can execute multiple independent operations during a single clock cycle.

For example:

```plaintext
a = b + c
d = e + f
g = h * i
```

These operations may execute concurrently if suitable execution resources are available.

Compare:

```plaintext
a = b + c
d = a + f
g = d * i
```

The second sequence has a dependency chain. Later operations cannot complete until earlier results become available.

### **1.6 Out-of-order execution**

Out-of-order execution allows independent instructions to proceed while earlier instructions wait for operands or memory.

```plaintext
Instruction 1: Load A from memory       ← cache miss
Instruction 2: Add independent values   ← can execute
Instruction 3: Multiply independent     ← can execute
Instruction 4: Use A                     ← must wait
```

The reorder buffer tracks in-flight operations and supports architecturally ordered retirement.

Out-of-order execution hides some latency, but it cannot eliminate a true dependency chain.

### **1.7 Register renaming**

Consider two instructions writing the same architectural register:

```plaintext
R1 = R2 + R3
R1 = R4 + R5
```

The processor can assign different physical registers to the two results.

This removes certain false dependencies, including write-after-write and write-after-read hazards.

True read-after-write dependencies remain.

### **1.8 Instruction-level parallelism**

Instruction-level parallelism, or ILP, describes the amount of independent instruction work that can overlap.

Important constraints include instruction-window capacity, execution-port availability, branch prediction, register dependencies and memory dependencies.

A hardware-aware algorithm exposes independent work where possible instead of constructing unnecessarily long serial dependency chains.

## **2. Mathematical foundations of CPU performance**

### **2.1 CPU execution time**

The fundamental CPU performance equation is:

\\[ T\_{CPU}= \frac{InstructionCount\times CPI}{ClockFrequency} \\]

Where:

- Instruction count represents the number of executed architectural instructions.
- CPI represents average cycles per instruction.
- Clock frequency represents cycles per second.

Consider a financial calculation executing 3 billion instructions with an average CPI of 1.5 on a processor operating at 3 GHz.

\\[ T\_{CPU}=\frac{3\times10^9\times1.5}{3\times10^9} =1.5s \\]

There are three broad optimization opportunities: reduce instruction count, reduce CPI or increase effective processor frequency.

Increasing frequency alone cannot solve every performance problem.

### **CPU execution time calculator**

Instruction count

**3.0 billion**

Cycles per instruction

**1.5**

Processor frequency

**3.0 GHz**

CPU execution time

# **1.500 s**

Instructions per cycle

# **0.67**

Simplified constant-frequency model for one instruction stream.

### **2.2 IPC versus CPI**

\\[ IPC=\frac{InstructionsRetired}{Cycles} \\]

\\[ CPI=\frac{Cycles}{InstructionsRetired} \\]

For measurements covering the same execution interval:

\\[ IPC=\frac{1}{CPI} \\]

| Workload | Instructions | Cycles      | IPC  | CPI |
| -------- | ------------ | ----------- | ---- | --- |
| A        | 1 billion    | 0.5 billion | 2.0  | 0.5 |
| B        | 1 billion    | 1 billion   | 1.0  | 1.0 |
| C        | 1 billion    | 4 billion   | 0.25 | 4.0 |

Workload C might be experiencing memory stalls, dependency chains, branch mispredictions or execution-resource contention.

IPC alone does not identify the cause.

### **2.3 Why higher IPC does not necessarily mean faster execution**

Consider two implementations running at the same frequency.

| Metric          | Implementation A | Implementation B |
| --------------- | ---------------- | ---------------- |
| Instructions    | 1 billion        | 3 billion        |
| IPC             | 1.0              | 2.0              |
| Required cycles | 1 billion        | 1.5 billion      |
| Time at 3 GHz   | 333 ms           | 500 ms           |

Implementation B has twice the IPC but takes 50% longer.

Performance engineering must optimize useful completed work, not an isolated hardware metric.

### **2.4 CPI decomposition**

A simplified conceptual model is:

\\[ CPI\approx CPI\_{base} +CPI\_{memory} +CPI\_{branch} +CPI\_{frontend} +CPI\_{resource} \\]

This is useful for reasoning, but actual stall categories can overlap.

Modern processors execute multiple operations simultaneously, so hardware performance attribution requires processor-specific event definitions.

### **2.5 Frontend versus backend bottlenecks**

A representative Intel top-down analysis divides pipeline-slot utilization into retiring, bad speculation, frontend bound and backend bound.

AMD and Arm processors provide their own performance-monitoring facilities. Do not assume that event names and attribution models are interchangeable.

### **2.6 Amdahl's Law**

If fraction \\(p\\) of a workload can be parallelized across \\(N\\) processors:

\\[ S(N)=\frac{1}{(1-p)+\frac{p}{N}} \\]

For a workload that is 95% parallelizable:

Ideal linear scalingAmdahl model, 95% parallel

0918273612481632

Even with unlimited processors, the theoretical maximum speedup is:

\\[ S\_{max}=\frac{1}{0.05}=20 \\]

This model excludes additional contention and communication costs.

### **2.7 Universal Scalability Law**

A more expressive empirical scalability model is:

\\[ C(N)= \frac{N} {1+\alpha(N-1)+\beta N(N-1)} \\]

Where \\(\alpha\\) models contention and \\(\beta\\) models coherency-related costs.

This becomes particularly relevant for shared database counters, lock managers, cache-coherent memory traffic and highly concurrent financial processing.

## **3. Branch prediction, speculation and execution resources**

### **3.1 Conditional branch execution**

Consider:

```csharp
if (transaction.Amount > threshold)
{
    highValueCount++;
}
else
{
    ordinaryCount++;
}
```

The processor may need to predict the branch direction before the condition has been fully evaluated.

Correct prediction allows instruction fetching and speculative execution to continue.

Incorrect prediction requires recovery and discarding affected speculative work.

### **3.2 Predictable versus unpredictable patterns**

Sorted transaction amounts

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

Alternating outcomes

0

1

0

1

0

1

0

1

0

1

0

1

0

1

0

1

Random-looking outcomes

1

0

0

1

1

0

1

0

0

0

1

1

0

1

1

0

Modern predictors can learn many repeating patterns. Random outcomes are generally harder to predict, but the actual miss rate depends on the processor and generated machine code.

### **3.3 Branch predictor components**

Representative modern mechanisms include branch history tables, global and local history, branch target buffers, return-address predictors and sophisticated history-based prediction algorithms.

The exact implementation is processor-specific and often proprietary.

### **3.4 Branch misprediction cost**

Assume:

- 1 billion retired instructions.
- 20% are conditional branches.
- 5% of those branches are mispredicted.
- Illustrative recovery cost of 15 cycles.

\\[ N\_{miss}=10^9\times0.2\times0.05 =10^7 \\]

\\[ Cycles\_{penalty}=10^7\times15 =150,000,000 \\]

At 3 GHz:

\\[ T\_{penalty}=50ms \\]

This is an approximate additive model. Real execution can overlap some costs.

### **3.5 Branchless execution**

A filtering operation may be transformed into conditional selection or arithmetic.

```csharp
count += amount > threshold ? 1 : 0;
```

This expression does not guarantee branchless machine code. The JIT compiler determines the actual instruction sequence.

Possible generated mechanisms include conditional moves, condition-setting instructions and SIMD masks.

Branchless execution can improve unpredictable workloads but may introduce unnecessary computation when branches are highly predictable.

### **3.6 Speculative execution**

Speculative execution performs work before all conditions determining its necessity have been resolved.

Correct speculation improves performance.

Incorrect speculation must not alter the architectural results of the program, although microarchitectural effects can remain. This distinction is important for processor security and isolation.

### **3.7 Execution latency versus throughput**

An instruction can have:

- Latency: cycles until its result becomes available.
- Reciprocal throughput: average cycles between independent instructions of the same kind.

Suppose a multiplication instruction has four-cycle latency but can accept a new independent operation every cycle.

A chain of 100 dependent multiplications may require approximately 400 cycles.

One hundred independent multiplications could approach approximately 100 cycles, subject to available resources.

### **3.8 Multiple accumulators**

A serial aggregation:

```c
for (size_t i = 0; i < n; i++)
    sum += a[i];
```

A representative independent-accumulator approach:

```c
uint64_t s0 = 0, s1 = 0;
uint64_t s2 = 0, s3 = 0;

size_t i = 0;

for (; i + 3 < n; i += 4) {
    s0 += a[i];
    s1 += a[i + 1];
    s2 += a[i + 2];
    s3 += a[i + 3];
}

for (; i < n; i++)
    s0 += a[i];

uint64_t sum = s0 + s1 + s2 + s3;
```

This exposes independent accumulation chains.

Optimizing compilers may already perform comparable transformations. For financial arithmetic, overflow and rounding semantics must remain correct.

### **3.9 Simultaneous multithreading**

SMT allows multiple architectural threads to share a physical core's execution resources.

It can improve utilization when one thread cannot fully use the core.

However:

| Resource          | Potential SMT interaction           |
| ----------------- | ----------------------------------- |
| Execution ports   | Shared contention                   |
| Caches            | Shared capacity and bandwidth       |
| Branch prediction | Implementation-dependent sharing    |
| Memory bandwidth  | Shared demand                       |
| Scheduling        | Multiple logical execution contexts |

Two logical CPUs on one physical core are not equivalent to two independent physical cores.

### **3.10 Frequency scaling and thermal behavior**

Modern processors dynamically adjust operating frequency according to workload, temperature, power limits and active-core count.

Consequently:

- Single-core benchmarks may operate at different frequencies from all-core benchmarks.
- Sustained workloads can behave differently from short bursts.
- Wide-vector execution may influence frequency on some processors.
- Virtual machines may not expose reliable physical frequency measurements.

A benchmark should record its execution environment rather than assuming a fixed advertised clock frequency.

## **4. CPU cache hierarchy and memory locality**

### **4.1 Memory hierarchy**

Illustrative access costs for a modern processor:

| Resource                     | Approximate illustrative latency |
| ---------------------------- | -------------------------------- |
| Register-dependent operation | Sub-nanosecond to several ns     |
| L1 cache                     | 1–2 ns                           |
| L2 cache                     | 3–10 ns                          |
| Last-level cache             | 10–40 ns                         |
| DRAM                         | 60–150 ns or more                |
| NVMe storage read            | Tens to hundreds of µs or more   |

These are teaching ranges, not measured values from the current BankPerf environment.

### **4.2 Cache lines**

Processors normally transfer cached memory in cache-line units rather than fetching individual application objects.

A common x86 cache-line size is 64 bytes. Other architectures and implementations can differ.

A 64-byte line can hold eight 64-bit financial amounts.

**64-byte cache line**

8 × 8-byte integers

A0

A1

A2

A3

A4

A5

A6

A7

Byte 0Byte 63

### **4.3 Spatial locality**

Spatial locality occurs when accessing one address makes nearby addresses likely to be accessed soon.

A sequential scan:

```c
for (size_t i = 0; i < n; i++)
    total += amounts[i];
```

can benefit from cache-line utilization and hardware prefetching.

A randomized lookup:

```c
for (size_t i = 0; i < n; i++)
    total += amounts[random_index[i]];
```

may fetch cache lines whose remaining contents are not immediately useful.

### **4.4 Temporal locality**

Temporal locality occurs when recently accessed data is reused.

Examples include repeatedly accessing upper B-tree levels, frequently used account metadata, hash-table entries and hot database pages.

A database buffer pool exploits temporal locality at the database-page level, while CPU caches exploit it at a much smaller hardware granularity.

### **4.5 Cache associativity**

A set-associative cache divides its storage into sets, each containing multiple ways.

For an illustrative cache:

- Capacity: 32 KiB.
- Cache line: 64 bytes.
- Associativity: eight ways.

\\[ Sets=\frac{32768}{64\times8}=64 \\]

For a simplified address mapping:

\\[ SetIndex= \left\lfloor\frac{Address}{64}\right\rfloor\bmod64 \\]

If too many active addresses map to the same set, conflict misses can occur even when the total working set is smaller than cache capacity.

Actual cache indexing may use additional address hashing.

### **4.6 Cache miss classifications**

| Miss type  | Cause                                           |
| ---------- | ----------------------------------------------- |
| Compulsory | First access to a line                          |
| Capacity   | Working set exceeds effective cache capacity    |
| Conflict   | Too many lines compete for the same cache set   |
| Coherence  | Another processor's activity invalidates a line |

This classification helps distinguish algorithmic locality problems from concurrent sharing problems.

### **4.7 Average memory access time**

For one cache level:

\\[ AMAT=T\_{hit}+MissRate\times MissPenalty \\]

Assume a 1 ns hit time and a 100 ns additional miss penalty.

### **Cache miss cost model**

Cache miss rate

**5%**

Additional miss penalty

**100 ns**

# **6.00 ns**

Average access cost with an assumed 1 ns cache hit.

● Base hit cost● Expected miss cost

### **4.8 Multilevel cache model**

Using conditional miss probabilities:

\\[ AMAT=t_1+m_1(t_2+m_2(t_3+m_3t_m)) \\]

Assume:

| Parameter                       | Value  |
| ------------------------------- | ------ |
| L1 lookup                       | 1 ns   |
| L1 miss probability             | 10%    |
| Additional L2 lookup            | 4 ns   |
| Conditional L2 miss probability | 20%    |
| Additional L3 lookup            | 15 ns  |
| Conditional L3 miss probability | 30%    |
| Additional DRAM cost            | 100 ns |

\\[ AMAT=1+0.1(4+0.2(15+0.3(100))) \\]

\\[ AMAT=2.3ns \\]

This is a serial analytical model. Out-of-order execution and overlapping memory operations change the observed effective cost.

### **4.9 Hardware prefetching**

Hardware prefetchers detect access patterns and attempt to retrieve data before explicit demand loads require it.

Sequential scans and regular strides are generally more prefetch-friendly than dependent randomized pointer chasing.

Prefetching can also waste bandwidth or evict useful cache lines when predictions are poor.

### **4.10 Software prefetching**

Representative GCC/Clang syntax:

```c
__builtin_prefetch(&data[i + distance], 0, 1);
```

The correct prefetch distance depends on memory latency, loop throughput, cache capacity and memory-level parallelism.

Software prefetching should be validated experimentally. It is not a universal improvement.

## **5. DRAM, TLB, memory bandwidth and Roofline modeling**

### **5.1 Physical memory architecture**

DRAM organizes memory into channels, ranks, banks, rows and columns.

The memory controller schedules requests while respecting device timing constraints and attempting to maximize useful bandwidth.

### **5.2 DRAM row-buffer behavior**

A simplified DRAM access sequence involves activating a row, accessing columns and precharging when switching rows.

Accesses to an already open row can have different costs from accesses requiring a row change.

This is one reason physical access patterns influence memory performance beyond CPU-cache behavior.

### **5.3 Theoretical memory bandwidth**

For an illustrative DDR5-5600 memory interface with 64 aggregate data bits per channel:

\\[ Bandwidth\_{channel} =5600\times10^6\times8 =44.8GB/s \\]

For eight such channels:

\\[ Bandwidth\_{total}=358.4GB/s \\]

Actual sustained bandwidth is lower or workload-dependent because of protocol overhead, access patterns, read/write mixtures and controller behavior.

### **5.4 Memory latency versus bandwidth**

| Property              | Latency                           | Bandwidth                                 |
| --------------------- | --------------------------------- | ----------------------------------------- |
| Meaning               | Time to complete an access        | Data transferred per unit time            |
| Typical unit          | ns                                | GB/s                                      |
| Dominant in           | Dependent random accesses         | Large streaming operations                |
| Improvement mechanism | Locality and dependency reduction | Parallel requests and efficient transfers |

A processor may achieve high streaming bandwidth while still exhibiting high latency for dependent random loads.

### **5.5 Memory-level parallelism**

Suppose each memory request transfers 64 bytes and takes 100 ns.

With one outstanding request:

\\[ B=\frac{64}{100\times10^{-9}} =0.64GB/s \\]

With 32 independent outstanding requests, the idealized result becomes:

\\[ B=\frac{32\times64}{100\times10^{-9}} =20.48GB/s \\]

A dependent pointer chain may permit only one useful outstanding demand load at a time.

Independent scans can expose substantially more memory-level parallelism.

### **5.6 TLB coverage**

As established in Lesson 60, a TLB caches virtual-to-physical address translations.

For a simplified 1,024-entry TLB:

| Page size | Coverage |
| --------- | -------- |
| 4 KiB     | 4 MiB    |
| 16 KiB    | 16 MiB   |
| 2 MiB     | 2 GiB    |

Large working sets with randomized accesses can experience both cache misses and TLB misses.

A TLB miss can trigger a page-table walk, which itself requires memory accesses. It is not necessarily an operating system page fault.

### **5.7 Roofline model**

The Roofline model relates arithmetic intensity to compute and memory bandwidth limits.

\\[ P=\min(P\_{peak},B\_{memory}\times I) \\]

Where \\(I\\) is useful arithmetic operations per byte transferred at the modeled memory boundary.

Assume:

- Peak compute throughput: 1,000 GFLOPS.
- Sustained memory bandwidth: 100 GB/s.

The ridge point is:

\\[ I\_{ridge}=\frac{1000}{100}=10 \ operations/byte \\]

### **Interactive Roofline model**

Arithmetic intensity

**2.0 FLOP/byte**

Modeled throughput ceiling

# **200 GFLOPS**

Dominant modeled limit

## **Memory bandwidth**

Illustrative analytical model, not measured BankPerf hardware limits.

Database workloads can use a related model based on integer operations, comparisons or processed rows per byte instead of floating-point operations.

### **5.8 Financial aggregation example**

Summing 100 million 64-bit amounts requires at least:

\\[ 100,000,000\times8=800MB \\]

of input data at the boundary where the full array must be fetched.

At 40 GB/s sustained bandwidth:

\\[ T\_{minimum}=\frac{0.8}{40}=0.02s \\]

This gives a 20 ms idealized memory-transfer lower bound, excluding filtering, decoding, synchronization and output.

## **6. Cache coherence, false sharing and concurrency**

### **6.1 Cache coherence**

When multiple cores cache the same memory location, the system must maintain coherent visibility according to its architectural memory model.

A representative coherence protocol is MESI.

| State     | Meaning                                       |
| --------- | --------------------------------------------- |
| Modified  | Exclusive dirty copy                          |
| Exclusive | Exclusive clean copy                          |
| Shared    | Clean copy potentially held by multiple cores |
| Invalid   | Line is not valid for use                     |

Modern processors may use MESIF, MOESI or other extensions and implementations.

### **6.2 Coherence ownership transfer**

Core BCoherence systemCore ACore BCoherence systemCore A#chatgpt-mermaid-\_r_ffm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ffm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ffm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ffm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ffm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ffm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ffm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ffm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ffm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ffm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ffm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ffm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ffm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ffm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ffm\_ p{margin:0;}#chatgpt-mermaid-\_r_ffm\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_ffm\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ffm\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ffm\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ffm\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ffm\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_ffm\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ffm\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ffm\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ffm\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ffm\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ffm\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ffm\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ffm\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_ffm\_ .labelText,#chatgpt-mermaid-\_r_ffm\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ffm\_ .loopText,#chatgpt-mermaid-\_r_ffm\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ffm\_ .sectionTitle,#chatgpt-mermaid-\_r_ffm\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ffm\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_ffm\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ffm\_ .noteText,#chatgpt-mermaid-\_r_ffm\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_ffm\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ffm\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ffm\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ffm\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_ffm\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_ffm\_ .actor-man circle,#chatgpt-mermaid-\_r_ffm\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_ffm\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ffm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ffm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ffm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ffm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ffm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ffm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ffm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ffm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request writable ownershipInvalidate shared copyAcknowledgeGrant ownershipModify cache lineRequest writable ownershipTransfer or invalidateGrant ownershipModify cache line

Repeated ownership transfers can limit performance even when the arithmetic itself is trivial.

### **6.3 True sharing versus false sharing**

True sharing occurs when multiple threads access the same logical variable and at least one modifies it.

False sharing occurs when threads modify independent variables located on the same cache line.

**False sharing**

**Separated counters**

### **6.4 False-sharing cost model**

Suppose two cores perform a combined 10 million updates per second and each update causes an illustrative 80 ns serialized ownership-transfer cost.

\\[ T=10^7\times80\times10^{-9}=0.8s \\]

This represents substantial potential coherence overhead.

The real cost depends on how often ownership actually changes, whether updates can be batched, and how execution overlaps.

### **6.5 C++ cache-line separation example**

```cpp
#include <atomic>
#include <cstdint>

struct alignas(64) WorkerCounter {
    std::atomic<uint64_t> value{0};
};

WorkerCounter counters[16];
```

Each worker can update a separate counter:

```cpp
counters[worker_id].value.fetch_add(
    1,
    std::memory_order_relaxed
);
```

The assumed 64-byte alignment must be checked against the target hardware. Relaxed ordering is suitable only when the surrounding algorithm does not require stronger ordering.

### **6.6 Atomic operations**

Atomic read-modify-write operations are necessary for many concurrent algorithms, but they can create coherence contention.

Representative operations include compare-and-swap, atomic increment, exchange and fetch-and-add.

A globally shared atomic counter can become a scalability bottleneck.

A per-worker counter with periodic aggregation can reduce contention, provided the resulting consistency semantics are acceptable.

### **6.7 Memory ordering**

Cache coherence and memory consistency are related but different.

Coherence concerns the visibility and ordering of accesses to individual memory locations.

Memory consistency defines the permitted ordering of memory operations across locations and threads.

| Ordering               | Conceptual guarantee                               |
| ---------------------- | -------------------------------------------------- |
| Relaxed                | Atomicity without general synchronization ordering |
| Acquire                | Constrains subsequent operations                   |
| Release                | Constrains preceding operations                    |
| Acquire-release        | Combines acquire and release                       |
| Sequential consistency | Stronger global ordering constraints               |

x86-64 and AArch64 expose different architectural ordering behavior. Correct concurrent software should rely on the language's memory model rather than accidental processor behavior.

### **6.8 C# publication example**

```csharp
private int _ready;
private long _amount;

public void Publish(long amount)
{
    _amount = amount;
    Volatile.Write(ref _ready, 1);
}

public bool TryRead(out long amount)
{
    if (Volatile.Read(ref _ready) == 1)
    {
        amount = _amount;
        return true;
    }

    amount = 0;
    return false;
}
```

This is a simplified single-publication pattern. Repeated concurrent updates require an appropriate synchronization protocol.

`volatile` is not a replacement for transactional consistency, locks or atomic multi-field updates.

## **7. Hardware-aware data structures and database execution**

### **7.1 Array of structures versus structure of arrays**

Consider a financial transaction containing:

```c
struct Transaction {
    uint64_t account_id;
    int64_t amount;
    uint64_t timestamp;
    uint32_t currency;
    uint32_t status;
};
```

Under a representative layout, each record occupies 32 bytes.

A query that needs only the eight-byte amount accesses just 25% of each record's logical bytes.

**Array of structures — row-oriented**

Account

Amount

Time

CCY

Status

Account

Amount

Time

CCY

Status

Account

Amount

Time

CCY

Status

Amount values are interleaved with other fields.

**Structure of arrays — column-oriented**

Account

Amount

Time

CCY

Status

The amount column can be scanned independently.

### **7.2 Data-layout efficiency**

For 100 million 32-byte records:

\\[ Bytes\_{row}=3.2GB \\]

Scanning a separate amount column:

\\[ Bytes\_{column}=0.8GB \\]

At 40 GB/s:

| Layout          | Idealized full input transfer |
| --------------- | ----------------------------- |
| Row-oriented    | 80 ms                         |
| Column-oriented | 20 ms                         |

The theoretical reduction is fourfold under these assumptions.

Compression, cache behavior, metadata, filtering and execution overhead affect actual results.

### **7.3 B-tree traversal**

A B-tree lookup can involve a chain of dependent page accesses.

\#chatgpt-mermaid-\_r_fid\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_fid\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fid\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fid\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_fid\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_fid\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_fid\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_fid\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_fid\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_fid\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fid\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fid\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_fid\_ p{margin:0;}#chatgpt-mermaid-\_r_fid\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_fid\_ .label text,#chatgpt-mermaid-\_r_fid\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ .node rect,#chatgpt-mermaid-\_r_fid\_ .node circle,#chatgpt-mermaid-\_r_fid\_ .node ellipse,#chatgpt-mermaid-\_r_fid\_ .node polygon,#chatgpt-mermaid-\_r_fid\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ .rough-node .label text,#chatgpt-mermaid-\_r_fid\_ .node .label text,#chatgpt-mermaid-\_r_fid\_ .image-shape .label,#chatgpt-mermaid-\_r_fid\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_fid\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ .rough-node .label,#chatgpt-mermaid-\_r_fid\_ .node .label,#chatgpt-mermaid-\_r_fid\_ .image-shape .label,#chatgpt-mermaid-\_r_fid\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_fid\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_fid\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fid\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fid\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_fid\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fid\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fid\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fid\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_fid\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_fid\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fid\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_fid\_ .icon-shape,#chatgpt-mermaid-\_r_fid\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fid\_ .icon-shape p,#chatgpt-mermaid-\_r_fid\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_fid\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_fid\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fid\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_fid\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_fid\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_fid\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_fid\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_fid\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_fid\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fid\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_fid\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fid\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fid\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fid\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_fid\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_fid\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ .node rect,#chatgpt-mermaid-\_r_fid\_ .node circle,#chatgpt-mermaid-\_r_fid\_ .node ellipse,#chatgpt-mermaid-\_r_fid\_ .node polygon,#chatgpt-mermaid-\_r_fid\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_fid\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_fid\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_fid\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_fid\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fid\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Root pageInternal pageInternal pageLeaf pageHeap or clustered row lookup

Each database page may contain many CPU cache lines.

Even if all pages are resident in the database buffer pool, traversal can incur CPU-cache and TLB misses.

**A database buffer-pool hit is not a CPU-cache hit.**

Upper tree levels are frequently reused and may have better locality than randomly accessed leaf pages.

### **7.4 Hash joins**

A hash join involves:

1. Reading build-side rows.
2. Computing hash values.
3. Inserting into a hash table.
4. Reading probe-side rows.
5. Locating candidate entries.
6. Checking equality and emitting matches.

The probe phase can be memory-latency-sensitive when the hash table is large and accesses are randomized.

Partitioned hash joins can improve locality by processing smaller hash-table partitions, although partitioning introduces additional data movement.

### **7.5 Cache-aware hash table design**

| Design                  | Hardware characteristic              |
| ----------------------- | ------------------------------------ |
| Separate chaining       | Potential pointer chasing            |
| Linear probing          | Stronger spatial locality            |
| Open addressing         | Contiguous storage                   |
| Metadata fingerprints   | Can reduce expensive key comparisons |
| Partitioned hash tables | Smaller active working sets          |
| Per-thread tables       | Reduced shared-state contention      |

The optimal design depends on load factor, key width, collision distribution and concurrency requirements.

### **7.6 Sorting**

Comparison-based sorting can be affected by unpredictable branches and nonlocal accesses.

For wide records, sorting compact keys and row identifiers may reduce data movement.

Radix sorting can avoid many comparisons for suitable fixed-width keys, but requires additional passes and temporary storage.

### **7.7 Aggregation**

A scalar aggregation maintains a running result.

Grouped aggregation adds hash-table or ordered-group access.

```sql
SELECT
    currency_code,
    SUM(amount_minor)
FROM payment_transactions
GROUP BY currency_code;
```

If there are only a few currency groups, aggregate state may fit in a small cache footprint.

Grouping by millions of account identifiers creates a much larger active state and potentially randomized accesses.

### **7.8 SIMD and vectorized execution**

SIMD allows one instruction to operate on multiple data elements.

| Instruction family | Representative capability                       |
| ------------------ | ----------------------------------------------- |
| SSE2               | 128-bit vector operations                       |
| AVX2               | 256-bit vector operations                       |
| AVX-512            | 512-bit vector operations where supported       |
| Arm NEON           | 128-bit vector operations                       |
| Arm SVE/SVE2       | Scalable vector length on supporting processors |

A vectorized database execution engine is not necessarily executing every operator using SIMD. Vectorized execution can also mean processing batches to reduce interpretation and function-call overhead.

### **7.9 SQL Server execution correlation**

SQL Server supports row-mode and batch-mode execution in eligible plans.

Batch processing can improve CPU efficiency through reduced per-row overhead, better locality and implementation-specific optimizations.

Investigate actual execution plans for:

| Property              | Interpretation         |
| --------------------- | ---------------------- |
| Actual execution mode | Row or batch           |
| Actual rows           | Work processed         |
| Estimated rows        | Optimizer expectation  |
| CPU time              | Processor consumption  |
| Elapsed time          | Wall-clock duration    |
| Memory grant          | Workspace allocation   |
| Spill warnings        | External data movement |

Representative diagnostic query:

```sql
SET STATISTICS TIME ON;
SET STATISTICS IO ON;

SELECT
    account_id,
    SUM(amount_minor)
FROM dbo.PaymentTransactions
WHERE transaction_date >= '20260101'
GROUP BY account_id;

SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

A batch-mode plan may consume less CPU for the same result, but the actual plan and workload must be measured.

### **7.10 PostgreSQL execution correlation**

PostgreSQL's traditional executor uses tuple-oriented execution interfaces.

Important hardware-related costs include tuple deformation, null checks, expression evaluation, memory-context allocation, function dispatch and hash-table access.

```sql
EXPLAIN (
    ANALYZE,
    BUFFERS,
    TIMING OFF,
    SUMMARY ON
)
SELECT
    account_id,
    SUM(amount_minor)
FROM payment_transactions
GROUP BY account_id;
```

`BUFFERS` reports database-buffer activity, not CPU-cache activity.

Operating system and hardware profiling are needed to attribute cache misses or branch behavior.

### **7.11 MySQL InnoDB execution correlation**

InnoDB stores rows and indexes using page-oriented structures.

Hardware-related performance factors include:

- Clustered-index traversal and secondary-index lookups.
- Record decoding.
- Buffer-pool metadata access.
- Latch contention.
- Adaptive caching structures where enabled.
- Hashing and comparison costs.

```sql
EXPLAIN ANALYZE
SELECT
    account_id,
    SUM(amount_minor)
FROM payment_transactions
GROUP BY account_id;
```

A covering index can reduce additional row lookups, potentially improving both storage-level and CPU-level locality.

## **8. Processor platforms, .NET memory layout and source-code investigation**

### **8.1 Representative processor comparison**

| Dimension       | Intel server processors         | AMD EPYC processors             | Apple Silicon                                     |
| --------------- | ------------------------------- | ------------------------------- | ------------------------------------------------- |
| ISA             | x86-64                          | x86-64                          | AArch64                                           |
| Core design     | Model-dependent                 | Zen family                      | Apple-designed cores                              |
| SIMD            | Model-dependent AVX families    | Model-dependent AVX families    | Arm NEON and model-specific facilities            |
| SMT             | Available on many models        | Available on many models        | No conventional SMT on typical M-series CPU cores |
| Cache topology  | Model-dependent                 | Often chiplet-related           | Core and cluster-oriented                         |
| Memory topology | Server memory channels and NUMA | Server memory channels and NUMA | Unified-memory SoC architecture                   |
| Profiling       | Intel PMU, VTune, perf          | AMD PMU, uProf, perf            | Instruments and platform facilities               |

Do not infer exact cache sizes, execution width or instruction support from a processor vendor alone.

### **8.2 .NET object layout**

Consider:

```csharp
public sealed class Payment
{
    public long AccountId;
    public long AmountMinor;
    public long Timestamp;
    public int Status;
}
```

An array of `Payment` references stores references contiguously, while the referenced objects can occupy different heap locations.

A value-type alternative:

```csharp
public struct PaymentValue
{
    public long AccountId;
    public long AmountMinor;
    public long Timestamp;
    public int Status;
}
```

An array of these value types generally stores the values inline.

Actual object headers, alignment, padding and reference sizes depend on runtime architecture and implementation.

### **8.3 Structure size measurement**

```csharp
using System.Runtime.CompilerServices;

Console.WriteLine(
    Unsafe.SizeOf<PaymentValue>()
);
```

For a reference type, `Unsafe.SizeOf<T>()` does not report the full size of the referenced heap object.

### **8.4 Span-based processing**

```csharp
public static long SumAmounts(
    ReadOnlySpan<long> amounts)
{
    long total = 0;

    foreach (long amount in amounts)
    {
        total = checked(total + amount);
    }

    return total;
}
```

`Span<T>` and `ReadOnlySpan<T>` can provide allocation-free views over contiguous memory.

They do not automatically guarantee vectorization or bounds-check elimination.

### **8.5 C# SIMD example**

```csharp
using System.Numerics;

public static long SumVectorized(
    ReadOnlySpan<long> values)
{
    var accumulator = Vector<long>.Zero;
    int width = Vector<long>.Count;
    int i = 0;

    for (; i <= values.Length - width; i += width)
    {
        accumulator += new Vector<long>(
            values.Slice(i, width)
        );
    }

    long total = Vector.Sum(accumulator);

    for (; i < values.Length; i++)
        total += values[i];

    return total;
}
```

This example uses ordinary fixed-width integer arithmetic. It is not a checked financial summation implementation.

For authoritative accounting, establish valid amount bounds and overflow behavior before using such a transformation.

### **8.6 Allocation and garbage collection**

Allocation-heavy processing can introduce:

| Cost                  | Mechanism                           |
| --------------------- | ----------------------------------- |
| Allocation overhead   | Runtime allocation path             |
| Memory initialization | Zeroing and page establishment      |
| Cache pressure        | Larger active object footprint      |
| GC scanning           | Traversal of live references        |
| GC copying            | Movement of surviving objects       |
| Fragmentation         | Allocation and reclamation patterns |
| Write barriers        | Reference assignment bookkeeping    |

We will examine the CLR and garbage collector in Lessons 63 and 64.

### **8.7 Source-code investigation map**

The following paths provide representative entry points for further investigation.

| Project    | Source area                           | Investigation target         |
| ---------- | ------------------------------------- | ---------------------------- |
| PostgreSQL | `src/backend/executor/nodeHashjoin.c` | Hash join execution          |
| PostgreSQL | `src/backend/executor/nodeHash.c`     | Hash-table construction      |
| PostgreSQL | `src/backend/executor/execTuples.c`   | Tuple processing             |
| PostgreSQL | `src/backend/utils/sort/tuplesort.c`  | Sorting                      |
| PostgreSQL | `src/backend/utils/mmgr/`             | Memory allocation            |
| MySQL      | `storage/innobase/btr/`               | B-tree internals             |
| MySQL      | `storage/innobase/buf/`               | Buffer-pool implementation   |
| .NET       | `src/coreclr/jit/`                    | JIT optimization             |
| .NET       | `src/coreclr/gc/`                     | Managed memory               |
| .NET       | `System.Private.CoreLib`              | Arrays, spans and vectors    |
| Linux      | `tools/perf/`                         | Hardware performance tooling |
| CPython    | `Objects/listobject.c`                | List representation          |
| CPython    | `Objects/longobject.c`                | Integer representation       |
| CPython    | `Modules/arraymodule.c`               | Packed arrays                |

### **8.8 Actual versus proposed source investigation**

The actual BankPerf v0.2 source inspected during this lesson included:

| File                 | Verified inherited interface                       |
| -------------------- | -------------------------------------------------- |
| `bankperf.py`        | `Config`, `run`, percentile and workload reporting |
| `osmetrics.py`       | `snapshot`, `interval`, `measured_run`             |
| `benchmark_os.py`    | Existing CPU, memory, wait and file experiments    |
| Inherited test files | 19 baseline regression tests                       |

The upstream database, kernel and runtime repositories were not checked out or traced. Their paths above are source-reading guides rather than claims of completed upstream source investigation.

The C# examples are illustrative and were not compiled.

## **9. Build from scratch — BankPerf v0.3**

### **9.1 Actual implementation deliverable**

## **BankPerf v0.3**

CPU and memory performance laboratory

Download complete BankPerf v0.3 package

Inherited baseline

# **19/19**

0.376 seconds

Complete regression suite

# **25/25**

0.528 seconds

Native benchmark trials

# **24**

Inherited files preserved

# **14/14**

&#x20;Actual v0.2 archive extracted and inspected

&#x20;All inherited files preserved byte-for-byte

&#x20;Native C benchmark compiled and executed

&#x20;ZIP integrity verified

&#x20;Hardware PMU measurements unavailable: perf executable not installed

### **9.2 Package architecture**

\#chatgpt-mermaid-\_r_fk9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_fk9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fk9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fk9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_fk9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_fk9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_fk9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_fk9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_fk9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_fk9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fk9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fk9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_fk9\_ p{margin:0;}#chatgpt-mermaid-\_r_fk9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_fk9\_ .label text,#chatgpt-mermaid-\_r_fk9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ .node rect,#chatgpt-mermaid-\_r_fk9\_ .node circle,#chatgpt-mermaid-\_r_fk9\_ .node ellipse,#chatgpt-mermaid-\_r_fk9\_ .node polygon,#chatgpt-mermaid-\_r_fk9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ .rough-node .label text,#chatgpt-mermaid-\_r_fk9\_ .node .label text,#chatgpt-mermaid-\_r_fk9\_ .image-shape .label,#chatgpt-mermaid-\_r_fk9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_fk9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ .rough-node .label,#chatgpt-mermaid-\_r_fk9\_ .node .label,#chatgpt-mermaid-\_r_fk9\_ .image-shape .label,#chatgpt-mermaid-\_r_fk9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_fk9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_fk9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fk9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fk9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_fk9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fk9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fk9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fk9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_fk9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_fk9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fk9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_fk9\_ .icon-shape,#chatgpt-mermaid-\_r_fk9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fk9\_ .icon-shape p,#chatgpt-mermaid-\_r_fk9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_fk9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_fk9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fk9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_fk9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_fk9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_fk9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_fk9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_fk9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_fk9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fk9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_fk9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fk9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fk9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fk9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_fk9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_fk9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ .node rect,#chatgpt-mermaid-\_r_fk9\_ .node circle,#chatgpt-mermaid-\_r_fk9\_ .node ellipse,#chatgpt-mermaid-\_r_fk9\_ .node polygon,#chatgpt-mermaid-\_r_fk9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_fk9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_fk9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_fk9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_fk9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fk9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf v0.1 workloadengineBankPerf v0.2 resourceaccountingBankPerf v0.3 hardwarelaboratoryHardware capabilitydetectionNative C memory benchmarkPython data-layoutbenchmarkAllocation measurementThread concurrencyexperimentsOptional perf availabilityprobeStructured JSON report

### **9.3 New package files**

The archive contains 21 files: 14 unchanged inherited files and seven new files.

| New file                   | Responsibility                                  |
| -------------------------- | ----------------------------------------------- |
| `hardware.py`              | Hardware detection and experiment orchestration |
| `native.c`                 | Native dependent-memory-access benchmark        |
| `test_hardware.py`         | Six new regression tests                        |
| `hardware-benchmarks.json` | Actual structured measurements                  |
| `baseline-v03.txt`         | Executed inherited baseline                     |
| `regression-v03.txt`       | Executed complete regression                    |
| `README-v03.md`            | Reproduction instructions and limitations       |

### **9.4 Hardware capability detection**

The implementation discovers processor affinity, guest-visible CPU topology and Linux cache information.

Representative source:

```python
cpus = (
    sorted(os.sched_getaffinity(0))
    if hasattr(os, "sched_getaffinity")
    else None
)
```

Linux topology sources:

```plaintext
/sys/devices/system/cpu/cpuN/topology/core_id
/sys/devices/system/cpu/cpuN/topology/physical_package_id
/sys/devices/system/cpu/cpuN/cache/indexN/level
/sys/devices/system/cpu/cpuN/cache/indexN/type
/sys/devices/system/cpu/cpuN/cache/indexN/size
/sys/devices/system/cpu/cpuN/cache/indexN/coherency_line_size
/sys/devices/system/cpu/cpuN/cache/indexN/shared_cpu_list
```

Unavailable files return `None` rather than fabricated measurements.

### **9.5 Actual execution environment**

| Property                 | Observed environment      |
| ------------------------ | ------------------------- |
| Architecture             | x86-64                    |
| Processor identification | Intel Xeon Platinum 8573C |
| Logical CPUs exposed     | 5                         |
| Virtualization           | KVM                       |
| Guest-visible NUMA nodes | 1                         |
| Compiler                 | GCC 14.2.0                |
| Compiler flags           | `-O3 -std=c11`            |
| perf executable          | Not found                 |

The guest reported aggregate L1 data cache of 144 KiB across three instances, L2 cache of 6 MiB across three instances and L3 cache of 260 MiB across one instance.

These are guest-visible topology reports, not independent verification of the underlying physical host configuration.

### **9.6 Native benchmark design**

The new native benchmark creates a ring of indices.

Sequential ring:

```plaintext
0 → 1 → 2 → 3 → 4 → ... → 0
```

Randomized ring:

```plaintext
0 → 7 → 3 → 9 → 1 → ... → 0
```

Both patterns perform dependent loads.

```c
uint32_t x = 0;

for (size_t i = 0; i < steps; i++)
    x = a[x];
```

The next address depends on the result of the previous load.

This deliberately restricts memory-level parallelism and distinguishes the experiment from a conventional independent streaming scan.

### **9.7 Deterministic randomized construction**

The implementation uses a deterministic xorshift generator and a Fisher–Yates-style permutation.

The permutation is transformed into one ring containing all entries.

```c
for (size_t i = 0; i < n; i++) {
    a[random ? p[i] : i] =
        random
        ? p[(i + 1) % n]
        : (i + 1) % n;
}
```

Unlike independently generated random next indices, this construction avoids unintentionally restricting the traversal to a small disconnected cycle.

### **9.8 Timing boundary**

```c
double start = now();

for (size_t i = 0; i < steps; i++)
    x = a[x];

double elapsed = now() - start;
```

Allocation, initialization and permutation generation occur outside the measured interval.

The result is printed as a checksum so the traversal's final value remains observable.

The compiler-generated assembly was not inspected, so instruction-level attribution remains outside the verified evidence.

### **9.9 Native experiment configuration**

| Parameter           | Actual configuration             |
| ------------------- | -------------------------------- |
| Element size        | 4 bytes                          |
| Working-set sizes   | 16 KiB, 256 KiB, 4 MiB, 32 MiB   |
| Access patterns     | Sequential ring, randomized ring |
| Steps per trial     | 8,388,608                        |
| Repetitions         | 3 per size and pattern           |
| Total native trials | 24                               |
| Process isolation   | Fresh subprocess per trial       |
| Timing              | Monotonic clock                  |

Total timed dependent loads:

\\[ 24\times8,388,608=201,326,592 \\]

### **9.10 Python data-layout experiment**

The Python benchmark compares boxed integer lists and packed unsigned 64-bit arrays.

```python
values = list(range(n))

packed = array.array("Q", values)
```

Sequential list aggregation:

```python
sum(values)
```

Sequential packed-array aggregation:

```python
sum(packed)
```

Randomized packed-array aggregation:

```python
sum(packed[i] for i in order)
```

These operations differ in both memory representation and interpreter execution path. The comparison is intentionally labeled a Python runtime experiment, not a pure hardware benchmark.

### **9.11 Allocation measurement**

```python
tracemalloc.start()

x = list(range(n))

list_peak = tracemalloc.get_traced_memory()[1]

del x
tracemalloc.stop()
```

The packed-array experiment uses the same tracing mechanism.

`tracemalloc` measures traced Python allocations. It does not directly measure total RSS, physical memory traffic or every native allocation.

### **9.12 Optional hardware performance counter probe**

The implementation checks whether `perf` is installed.

When available, it attempts a bounded probe using:

```bash
perf stat -x , \
  -e cycles,instructions,cache-misses,branch-misses \
  -- true
```

This tests basic tool and event accessibility. It does not collect hardware counters for the actual benchmark.

In the current environment:

```json
{
  "status": "unavailable",
  "reason": "perf not found",
  "values": null
}
```

No cycles, retired instructions, cache-miss counts or branch-miss counts have been fabricated.

## **10. Controlled benchmark experiments — actual measurements**

### **10.1 Experiment A — native memory-access locality**

The most important result of this lesson is the measured difference between sequential and randomized dependent access.

| Working set | Sequential | Randomized | Random/sequential |
| ----------- | ---------- | ---------- | ----------------- |
| 16 KiB      | 2.912 ns   | 3.011 ns   | 1.03×             |
| 256 KiB     | 3.840 ns   | 8.027 ns   | 2.09×             |
| 4 MiB       | 3.512 ns   | 100.316 ns | 28.56×            |
| 32 MiB      | 3.326 ns   | 221.656 ns | 66.64×            |

Values are medians of three actual trials, expressed as elapsed nanoseconds per dependent load.

### **Actual native dependent-load performance**

Median nanoseconds per step · lower is better

Sequential ringRandomized ring

0 ns60 ns120 ns180 ns240 ns16 KiB256 KiB4 MiB32 MiB

32 MiB sequential

# **3.326 ns**

32 MiB randomized

# **221.656 ns**

## **66.64× difference**

Observed elapsed cost per step, not a direct measurement of isolated DRAM latency.

Both algorithms execute the same number of dependent loads over the same-sized array.

Yet the largest working set exhibits a difference exceeding 66 times.

### **10.2 Why the small working set behaves differently**

The 16 KiB working set is small enough to benefit substantially from cache residency on typical modern processors.

The measured difference is only about 3.4%.

As working-set size increases, the randomized pattern becomes progressively more expensive.

Sequential access remains relatively stable, consistent with strong spatial locality and effective prefetching.

However, without PMU counters, the exact contributions of cache misses, TLB misses, memory placement and virtualization cannot be separated.

### **10.3 Native benchmark elapsed-time interpretation**

For 8,388,608 dependent loads at the 32 MiB median:

Sequential:

\\[ T=8,388,608\times3.326ns \approx27.90ms \\]

Randomized:

\\[ T=8,388,608\times221.656ns \approx1.859s \\]

The two loops have identical asymptotic complexity and equal step counts.

Their observed performance differs because their memory-access behavior differs.

### **10.4 Logical access rate**

The measured sequential 32 MiB result implies:

\\[ X\_{seq}=\frac{10^9}{3.326} \approx300.7M\ loads/s \\]

The randomized result implies:

\\[ X\_{random}=\frac{10^9}{221.656} \approx4.51M\ loads/s \\]

For four-byte entries:

| Pattern    | Logical accessed bytes per second |
| ---------- | --------------------------------- |
| Sequential | Approximately 1.20 GB/s           |
| Randomized | Approximately 18.0 MB/s           |

These are logical access rates, not measured DRAM bandwidth. Cache-line transfers and repeated traversal make the physical traffic different.

### **10.5 Experiment B — Python data representation**

The actual Python benchmark processed 200,000 integers.

| Operation                   | Median elapsed time |
| --------------------------- | ------------------- |
| Boxed-list sum              | 1.150 ms            |
| Packed-array sum            | 2.295 ms            |
| Randomized packed-array sum | 54.775 ms           |

0 ms15 ms30 ms45 ms60 msList sumPacked sumPacked random

The packed array uses less memory, but its Python-level sequential sum is approximately twice as slow as the boxed-list sum in this experiment.

This is a useful counterexample to the assumption that a more compact representation must always execute faster.

### **10.6 Why the Python list can be faster**

A Python list stores references to Python objects.

A packed array stores raw fixed-width values.

When iterating over a packed array through Python interfaces, elements may need to be converted into Python integer objects.

The built-in list aggregation path and packed-array iteration path therefore have different interpreter costs.

The randomized experiment additionally uses generator execution and explicit indexing.

Without inspecting the relevant CPython execution paths or collecting native profiles, these remain plausible explanations rather than proven causal attribution.

### **10.7 Experiment C — traced allocation footprint**

Python list peak allocation

# **7.62 MiB**

7,991,952 bytes

Packed array peak allocation

# **1.61 MiB**

1,691,456 bytes

Python list

Packed array

The packed representation reduced measured peak traced allocation by approximately 78.8%.

\\[ Reduction= 1-\frac{1,691,456}{7,991,952} \approx78.84\\% \\]

Approximate peak traced bytes per element:

| Representation | Bytes per element |
| -------------- | ----------------- |
| Boxed list     | 39.96             |
| Packed array   | 8.46              |

These figures include representation and allocation overhead. They are not exact object-size measurements.

### **10.8 Experiment D — branch patterns**

The Python benchmark compares a sorted binary pattern with a deterministic random binary pattern.

```python
def branch(xs):
    s = 0

    for x in xs:
        if x:
            s += 1
        else:
            s -= 1

    return s
```

Actual median results:

0 ms3 ms6 ms9 ms12 msSortedRandom

| Pattern                 | Median    |
| ----------------------- | --------- |
| Sorted                  | 8.188 ms  |
| Random                  | 10.939 ms |
| Random-pattern slowdown | 33.6%     |

This measures Python execution with different branch patterns.

It does not establish a hardware branch-misprediction rate. Interpreter dispatch, object behavior and arithmetic paths may contribute.

### **10.9 Experiment E — threaded CPU concurrency**

The actual inherited BankPerf workload engine was used for three CPU-bound experiments.

Each experiment executed 24 callbacks.

```python
lambda i: sum(j*j for j in range(30000))
```

| Workers | Actual goodput      | Process CPU |
| ------- | ------------------- | ----------- |
| 1       | 564.62 operations/s | 100.24%     |
| 2       | 606.34 operations/s | 96.33%      |
| 4       | 555.58 operations/s | 91.01%      |

Measured goodputIdeal linear scaling

0 ops/s600 ops/s1.2K ops/s1.8K ops/s2.4K ops/s124

There is no meaningful linear scaling in this short CPU-bound threaded experiment.

The results are consistent with conventional CPython interpreter serialization and thread-management costs.

The experiment does not independently establish the interpreter's GIL configuration or quantify its exact contribution. Each worker count was measured once, so small differences should not be interpreted as stable improvements.

### **10.10 Summary of executed experiments**

| Experiment family                       | Actual trials |
| --------------------------------------- | ------------- |
| Native dependent memory access          | 24            |
| Python sequential and randomized access | 9             |
| Python branch patterns                  | 6             |
| Traced allocation measurements          | 2             |
| Inherited threaded workload experiments | 3             |
| Total measured runs                     | 44            |

The native benchmark executed over 201 million dependent loads.

The threaded workload experiments completed 72 callbacks.

The measurements are available in the structured benchmark file.

**Download actual hardware benchmark results**

## **11. Hardware performance observability and profiling**

### **11.1 Performance Monitoring Units**

A PMU provides hardware events and counters associated with processor execution.

Representative events include:

| Event                | Diagnostic use                   |
| -------------------- | -------------------------------- |
| CPU cycles           | Execution cost                   |
| Instructions retired | Architectural instruction work   |
| Branch instructions  | Branch activity                  |
| Branch misses        | Prediction behavior              |
| Cache references     | Cache-related activity           |
| Cache misses         | Cache-related misses             |
| TLB events           | Translation behavior             |
| Frontend stalls      | Instruction delivery limitations |
| Backend stalls       | Execution-resource limitations   |

Generic event names can map to different underlying events across processors.

### **11.2 Linux perf stat**

On a suitable Linux system:

```bash
cc -O3 -std=c11 native.c -o native

perf stat \
  -e cycles,instructions,branches,branch-misses,cache-references,cache-misses \
  -- ./native random 8388608
```

This command measures the whole native process, including initialization.

For accurate timed-region attribution, a future implementation should enable and disable counters around the traversal itself.

### **11.3 Derived hardware metrics**

\\[ IPC=\frac{Instructions}{Cycles} \\]

\\[ BranchMissRate= \frac{BranchMisses}{Branches} \\]

\\[ MPKI= \frac{CacheMisses}{Instructions}\times1000 \\]

Illustrative example:

| Counter       | Hypothetical measurement |
| ------------- | ------------------------ |
| Cycles        | 4 billion                |
| Instructions  | 2 billion                |
| Branches      | 300 million              |
| Branch misses | 15 million               |
| Cache misses  | 20 million               |

Derived metrics:

| Metric           | Result |
| ---------------- | ------ |
| IPC              | 0.5    |
| CPI              | 2.0    |
| Branch miss rate | 5%     |
| Cache MPKI       | 10     |

These are worked examples, not actual BankPerf v0.3 PMU results.

### **11.4 Counter multiplexing**

Processors expose a limited number of programmable hardware counters.

When more events are requested than can be measured simultaneously, the operating system may multiplex them.

Reported values can be scaled according to time enabled and time running.

Short experiments with heavily multiplexed counters can produce unreliable attribution.

### **11.5 Linux profiling commands**

CPU profiling:

```bash
perf record -F 99 -g -- ./native random 8388608
perf report
```

Assembly-level investigation:

```bash
objdump -d native
```

Memory profiling where supported:

```bash
perf mem record -- ./native random 8388608
perf mem report
```

Cache-line sharing investigation where supported:

```bash
perf c2c record -- ./concurrent_benchmark
perf c2c report
```

The final command assumes a separately implemented concurrent native benchmark. Such a benchmark is not included in v0.3.

### **11.6 Intel VTune Profiler**

Representative investigation categories include hotspots, microarchitecture exploration, memory access, threading and NUMA-related behavior.

Use processor-specific event documentation when interpreting results.

### **11.7 AMD uProf**

AMD uProf provides processor-specific performance analysis, including hardware-counter profiling and supported instruction-based sampling mechanisms.

AMD event semantics should not be assumed to match Intel event semantics.

### **11.8 Apple Silicon profiling**

On macOS:

```bash
xcrun xctrace list templates
```

Representative CPU profiling:

```bash
xcrun xctrace record \
  --template 'Time Profiler' \
  --launch -- ./native random 8388608
```

Available counter instruments depend on the macOS version, hardware and installed developer tools.

### **11.9 Windows hardware profiling**

Windows performance investigation can combine ETW, Windows Performance Recorder, Windows Performance Analyzer and supported processor-specific profilers.

.NET runtime measurements can be correlated with hardware profiling using:

```powershell
dotnet-counters monitor --process-id 1234
```

Runtime counters do not directly replace processor hardware counters.

### **11.10 Metric interpretation matrix**

| Observed signature               | Possible explanation               | Additional evidence              |
| -------------------------------- | ---------------------------------- | -------------------------------- |
| High CPU, low IPC                | Memory or dependency stalls        | PMU stall breakdown              |
| High cache MPKI                  | Poor locality                      | Working-set sweep                |
| High branch miss rate            | Unpredictable control flow         | Disassembly and branch profiling |
| High frontend stalls             | Instruction-cache or decode limits | Code footprint                   |
| High backend stalls              | Memory or execution-port limits    | Processor-specific events        |
| High coherence traffic           | Shared writes or false sharing     | Cache-to-cache profiling         |
| High bandwidth, low throughput   | Memory-intensive algorithm         | Bytes per useful operation       |
| Low bandwidth, high load latency | Dependent memory accesses          | Pointer-chasing experiment       |
| Poor multicore scaling           | Contention or serialization        | Thread and lock profiling        |

## **12. Enterprise banking performance engineering**

### **12.1 Scenario A — high-volume ledger aggregation**

Suppose a bank processes 100 million ledger entries.

The row-oriented representation contains 128 bytes per entry, while the calculation needs only an eight-byte amount.

\\[ Bytes\_{row}=12.8GB \\]

\\[ Bytes\_{amount}=0.8GB \\]

At an assumed sustained bandwidth of 40 GB/s:

0 ms85 ms170 ms255 ms340 msFull rowsAmount column

The idealized transfer reduction is 16-fold.

This illustrates why columnar storage is attractive for large reconciliation and analytical workloads.

It does not mean the complete reconciliation query will run 16 times faster.

### **12.2 Scenario B — randomized account lookup**

Suppose a payment service performs multiple dependent lookups through account metadata, fraud rules and limit structures.

\#chatgpt-mermaid-\_r_fq2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_fq2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fq2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fq2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_fq2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_fq2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_fq2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_fq2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_fq2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_fq2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fq2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fq2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_fq2\_ p{margin:0;}#chatgpt-mermaid-\_r_fq2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_fq2\_ .label text,#chatgpt-mermaid-\_r_fq2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ .node rect,#chatgpt-mermaid-\_r_fq2\_ .node circle,#chatgpt-mermaid-\_r_fq2\_ .node ellipse,#chatgpt-mermaid-\_r_fq2\_ .node polygon,#chatgpt-mermaid-\_r_fq2\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ .rough-node .label text,#chatgpt-mermaid-\_r_fq2\_ .node .label text,#chatgpt-mermaid-\_r_fq2\_ .image-shape .label,#chatgpt-mermaid-\_r_fq2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_fq2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ .rough-node .label,#chatgpt-mermaid-\_r_fq2\_ .node .label,#chatgpt-mermaid-\_r_fq2\_ .image-shape .label,#chatgpt-mermaid-\_r_fq2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_fq2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_fq2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fq2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fq2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_fq2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fq2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fq2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fq2\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_fq2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_fq2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fq2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_fq2\_ .icon-shape,#chatgpt-mermaid-\_r_fq2\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fq2\_ .icon-shape p,#chatgpt-mermaid-\_r_fq2\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_fq2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_fq2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fq2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_fq2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_fq2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_fq2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_fq2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_fq2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_fq2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fq2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_fq2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fq2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fq2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fq2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_fq2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_fq2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ .node rect,#chatgpt-mermaid-\_r_fq2\_ .node circle,#chatgpt-mermaid-\_r_fq2\_ .node ellipse,#chatgpt-mermaid-\_r_fq2\_ .node polygon,#chatgpt-mermaid-\_r_fq2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_fq2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_fq2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_fq2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_fq2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fq2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Account lookupCustomer metadataRisk profileLimit structureDecision

If each lookup depends on the previous result, memory-level parallelism is limited.

Potential optimizations include compact metadata representations, fewer indirection levels, colocating frequently accessed fields and batching independent requests.

Authoritative account state and consistency requirements must remain unchanged.

### **12.3 Scenario C — shared payment counters**

A payment platform has 32 worker threads updating one global atomic transaction counter.

The counter can become a coherence hotspot.

A sharded alternative maintains independent counters:

```plaintext
Worker 0  → Counter 0
Worker 1  → Counter 1
...
Worker 31 → Counter 31
                ↓
        Periodic aggregation
```

This is suitable for many operational metrics.

It is not automatically suitable for a global financial limit, account balance or authoritative transaction sequence, where stronger consistency may be required.

### **12.4 Scenario D — fraud feature processing**

A fraud-scoring service processes:

- Transaction amount.
- Merchant category.
- Geographic risk.
- Account history.
- Transaction frequency.

An object graph may involve multiple heap allocations and dependent pointer accesses.

A compact feature matrix can improve locality and enable batch computation.

However, transformations must preserve missing-value semantics, feature ordering, numerical precision and model compatibility.

### **12.5 Scenario E — database hash aggregation**

Assume an aggregation over 20 million distinct accounts.

Each hash-table entry occupies an illustrative 48 bytes.

\\[ M=20,000,000\times48=960MB \\]

This excludes unused hash-table capacity and auxiliary allocations.

At a 75% load factor:

\\[ M\_{allocated}\approx\frac{960}{0.75} =1280MB \\]

The active structure is likely much larger than a core's private caches.

Partitioned aggregation can improve locality but introduces partitioning overhead and possible skew.

### **12.6 Scenario F — financial integer overflow**

Consider summing one billion amounts, each potentially containing one trillion minor currency units.

\\[ MaximumSum=10^9\times10^{12}=10^{21} \\]

A signed 64-bit integer can represent a maximum of approximately:

\\[ 9.22\times10^{18} \\]

The aggregation can overflow.

Possible solutions include wider integer arithmetic, checked arithmetic, appropriate decimal representations and validated domain bounds.

A SIMD implementation that silently wraps is not a valid optimization of an authoritative financial calculation.

### **12.7 Scenario G — end-of-day reconciliation capacity**

Assume:

| Property                 | Illustrative value |
| ------------------------ | ------------------ |
| Ledger entries           | 500 million        |
| Required bytes per entry | 32                 |
| Number of passes         | 3                  |
| Sustained bandwidth      | 30 GB/s            |

Total modeled data movement:

\\[ 500M\times32\times3=48GB \\]

Idealized transfer time:

\\[ T=\frac{48}{30}=1.6s \\]

This lower bound excludes storage ingestion, decompression, hash lookups, sorting, network movement and reconciliation logic.

It helps determine whether reducing memory traffic could materially improve the workload.

## **13. Practical laboratories and regression testing**

### **13.1 Reproduce BankPerf v0.3**

Download BankPerf v0.3.

```bash
unzip bankperf_v03.zip -d bankperf_v03

cd bankperf_v03

python3 -m unittest -v
```

Run the full hardware laboratory:

```bash
python3 hardware.py > hardware-local.json
```

Requirements:

| Component                | Requirement                            |
| ------------------------ | -------------------------------------- |
| Python                   | Standard-library environment           |
| Native benchmark         | POSIX-compatible C compiler named `cc` |
| Linux topology           | Readable procfs/sysfs                  |
| Optional PMU probe       | Linux perf executable and permissions  |
| External Python packages | None                                   |

### **13.2 Lab A — native memory benchmark**

```bash
cc -O3 -std=c11 native.c -o native

./native sequential 4096
./native random 4096

./native sequential 8388608
./native random 8388608
```

The argument is the number of four-byte entries, not the number of bytes.

### **13.3 Lab B — working-set sweep**

```bash
for n in 4096 65536 1048576 8388608
do
    ./native sequential "$n"
    ./native random "$n"
done
```

Compare nanoseconds per step as working-set size increases.

Do not automatically assign each change in latency to a specific cache level without additional evidence.

### **13.4 Lab C — compiler optimization comparison**

```bash
cc -O0 -std=c11 native.c -o native_O0
cc -O2 -std=c11 native.c -o native_O2
cc -O3 -std=c11 native.c -o native_O3
```

Execute identical inputs for each binary.

This experiment can expose compiler overhead and generated-code differences.

It was not executed during the current lesson.

### **13.5 Lab D — inspect generated assembly**

```bash
cc -O3 -std=c11 -S native.c -o native.s
```

Inspect the timed loop for:

- Dependent loads.
- Loop-control instructions.
- Register allocation.
- Unrolling.
- Unexpected transformations.

On macOS and Linux, the emitted assembly differs according to target architecture and compiler.

### **13.6 Lab E — CPU affinity**

On Linux, inspect the permitted CPUs:

```bash
taskset -pc $$
```

Choose a permitted CPU:

```bash
taskset -c 0 ./native random 8388608
```

Adjust the CPU identifier to match the environment.

Compare repeated pinned and unpinned runs. Affinity does not eliminate all virtualization or system interference.

### **13.7 Lab F — Python allocation experiment**

```python
from hardware import python_trials

result = python_trials(500_000)

print(result["allocation_peak_bytes"])
```

The function also executes timing and concurrency experiments.

Use bounded element counts appropriate to the available memory.

### **13.8 Lab G — native false-sharing experiment**

A proposed next experiment should create two native worker threads and compare adjacent counters against separately aligned counters.

The experiment should control:

| Variable          | Requirement            |
| ----------------- | ---------------------- |
| Operation count   | Identical              |
| Atomic semantics  | Identical              |
| Thread placement  | Recorded or controlled |
| Counter alignment | Verified               |
| Repetitions       | Multiple               |
| Correctness       | Final counts validated |

This laboratory is proposed, not part of the executed v0.3 native benchmark.

### **13.9 Lab H — C# data-layout comparison**

Using BenchmarkDotNet, compare:

```plaintext
Payment[]             Reference objects
PaymentValue[]        Inline value types
long[]                Amount-only column
ReadOnlySpan<long>    Contiguous view
Vector<long>          Vectorized aggregation
```

Use equivalent financial results and explicitly defined overflow behavior.

Collect execution time, allocated bytes, GC activity and generated assembly where supported.

This laboratory was not compiled or executed in the current environment.

### **13.10 Actual inherited baseline**

Before adding the new implementation, the actual BankPerf v0.2 archive was extracted and its regression suite executed.

```plaintext
----------------------------------------------------------------------
Ran 19 tests in 0.376s

OK
```

### **13.11 New regression tests**

| Test                | Verified behavior                                  | Result |
| ------------------- | -------------------------------------------------- | ------ |
| `test_missing`      | Missing hardware file returns unavailable          | Pass   |
| `test_read`         | Hardware text-file parsing                         | Pass   |
| `test_capabilities` | Capability report structure                        | Pass   |
| `test_no_perf`      | Missing perf produces unavailable counters         | Pass   |
| `test_no_compiler`  | Missing compiler produces unavailable native sweep | Pass   |
| `test_python`       | Aggregation checksums and workload completion      | Pass   |

The Python regression verifies that sequential and randomized summations return the same expected sum for its test dataset.

Timing thresholds are deliberately excluded because performance varies across execution environments.

### **13.12 Complete regression result**

```plaintext
----------------------------------------------------------------------
Ran 25 tests in 0.528s

OK
```

&#x20;Complete regression passed

**25/25**

19 inherited tests

6 new tests

### **13.13 Laboratory execution status**

| Laboratory                           | Status                   |
| ------------------------------------ | ------------------------ |
| Actual v0.2 source inspection        | Executed                 |
| Inherited baseline                   | Executed                 |
| Complete v0.3 regression             | Executed                 |
| Native C compilation                 | Executed                 |
| Native working-set sweep             | Executed, 24 trials      |
| Python layout and access patterns    | Executed, 9 trials       |
| Python branch patterns               | Executed, 6 trials       |
| Traced allocation                    | Executed, 2 measurements |
| Thread concurrency                   | Executed, 3 trials       |
| Hardware topology detection          | Executed                 |
| perf availability detection          | Executed, unavailable    |
| Native assembly inspection           | Proposed                 |
| Native branch-miss experiment        | Proposed                 |
| Native false-sharing experiment      | Proposed                 |
| NUMA placement experiment            | Proposed                 |
| Native streaming bandwidth benchmark | Proposed                 |
| C# BenchmarkDotNet experiments       | Proposed                 |
| Database-native hardware profiling   | Proposed                 |

## **14. Production optimization and incident runbooks**

### **14.1 CPU performance investigation hierarchy**

\#chatgpt-mermaid-\_r_fsi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_fsi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fsi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fsi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_fsi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_fsi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_fsi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_fsi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_fsi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_fsi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_fsi\_ p{margin:0;}#chatgpt-mermaid-\_r_fsi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_fsi\_ .label text,#chatgpt-mermaid-\_r_fsi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ .node rect,#chatgpt-mermaid-\_r_fsi\_ .node circle,#chatgpt-mermaid-\_r_fsi\_ .node ellipse,#chatgpt-mermaid-\_r_fsi\_ .node polygon,#chatgpt-mermaid-\_r_fsi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ .rough-node .label text,#chatgpt-mermaid-\_r_fsi\_ .node .label text,#chatgpt-mermaid-\_r_fsi\_ .image-shape .label,#chatgpt-mermaid-\_r_fsi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_fsi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ .rough-node .label,#chatgpt-mermaid-\_r_fsi\_ .node .label,#chatgpt-mermaid-\_r_fsi\_ .image-shape .label,#chatgpt-mermaid-\_r_fsi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_fsi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_fsi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_fsi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fsi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fsi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fsi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_fsi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_fsi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_fsi\_ .icon-shape,#chatgpt-mermaid-\_r_fsi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fsi\_ .icon-shape p,#chatgpt-mermaid-\_r_fsi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_fsi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_fsi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fsi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_fsi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_fsi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_fsi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_fsi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_fsi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_fsi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_fsi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fsi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fsi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_fsi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_fsi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ .node rect,#chatgpt-mermaid-\_r_fsi\_ .node circle,#chatgpt-mermaid-\_r_fsi\_ .node ellipse,#chatgpt-mermaid-\_r_fsi\_ .node polygon,#chatgpt-mermaid-\_r_fsi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_fsi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_fsi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_fsi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_fsi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application latency or CPUregressionMeasure useful completedworkMeasure CPU demand peroperationCPU demand increased?Investigate OS schedulingand waitingCollect CPU profileInspect expensive executionpathsCollect hardware counters ifavailableFrontend and branch analysisBackend and memoryanalysisCoherence and contentionanalysisControlled optimizationValidate correctness andend-to-end performanceNoYes

### **14.2 Runbook — high CPU with low IPC**

| Step | Investigation                                      |
| ---- | -------------------------------------------------- |
| 1    | Verify CPU frequency, quota and measurement scope  |
| 2    | Compare instruction count per completed operation  |
| 3    | Inspect frontend and backend stall indicators      |
| 4    | Measure cache and TLB events                       |
| 5    | Inspect dependent memory accesses                  |
| 6    | Inspect branch behavior                            |
| 7    | Compare data layouts and working-set sizes         |
| 8    | Validate changes against production-like workloads |

Low IPC is a symptom, not a diagnosis.

### **14.3 Runbook — memory bandwidth saturation**

Potential indicators include high sustained memory-controller bandwidth, poor scaling as workers increase and large streaming data movement.

Investigate whether the workload can reduce bytes transferred through column projection, compact representations, compression, partitioning or avoiding repeated passes.

Adding processors may provide little benefit once the memory subsystem is saturated.

### **14.4 Runbook — suspected false sharing**

\#chatgpt-mermaid-\_r_fsj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_fsj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fsj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_fsj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_fsj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_fsj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_fsj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_fsj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_fsj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_fsj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_fsj\_ p{margin:0;}#chatgpt-mermaid-\_r_fsj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_fsj\_ .label text,#chatgpt-mermaid-\_r_fsj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ .node rect,#chatgpt-mermaid-\_r_fsj\_ .node circle,#chatgpt-mermaid-\_r_fsj\_ .node ellipse,#chatgpt-mermaid-\_r_fsj\_ .node polygon,#chatgpt-mermaid-\_r_fsj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ .rough-node .label text,#chatgpt-mermaid-\_r_fsj\_ .node .label text,#chatgpt-mermaid-\_r_fsj\_ .image-shape .label,#chatgpt-mermaid-\_r_fsj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_fsj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ .rough-node .label,#chatgpt-mermaid-\_r_fsj\_ .node .label,#chatgpt-mermaid-\_r_fsj\_ .image-shape .label,#chatgpt-mermaid-\_r_fsj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_fsj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_fsj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_fsj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fsj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fsj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fsj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_fsj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_fsj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_fsj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_fsj\_ .icon-shape,#chatgpt-mermaid-\_r_fsj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_fsj\_ .icon-shape p,#chatgpt-mermaid-\_r_fsj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_fsj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_fsj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_fsj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_fsj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_fsj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_fsj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_fsj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_fsj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_fsj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_fsj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_fsj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fsj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_fsj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_fsj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_fsj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ .node rect,#chatgpt-mermaid-\_r_fsj\_ .node circle,#chatgpt-mermaid-\_r_fsj\_ .node ellipse,#chatgpt-mermaid-\_r_fsj\_ .node polygon,#chatgpt-mermaid-\_r_fsj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_fsj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_fsj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_fsj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_fsj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_fsj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Multicore scaling regressionInspect shared writesIdentify frequently modifiedcache linesSeparate true and falsesharingPartition or align stateValidate memory orderingRepeat concurrencybenchmarkVerify applicationcorrectness

Padding can reduce false sharing but increases memory footprint. Apply it selectively to genuinely hot mutable state.

### **14.5 Runbook — database query CPU regression**

Collect the following evidence before changing the query:

| Layer              | Evidence                                      |
| ------------------ | --------------------------------------------- |
| Application        | Request latency, goodput, CPU demand          |
| Database optimizer | Estimated versus actual rows                  |
| Database execution | Join algorithms, execution mode, spills       |
| Database storage   | Logical reads, physical reads                 |
| Operating system   | CPU utilization, runnable delay               |
| Hardware           | Instructions, cycles, cache and branch events |
| Correctness        | Equivalent financial results                  |

A query may have the same logical-read count before and after a regression but consume more CPU because of different expression processing, data distribution or cache behavior.

### **14.6 Illustrative hardware dashboard**

### **Payment processing CPU profile**

Illustrative data

Process CPU

# **760%**

7.6 logical CPU equivalents

Instructions per cycle

# **0.62**

Cache MPKI

# **24.8**

Branch miss rate

# **2.1%**

Memory bandwidth

# **74 GB/s**

Payment goodput

# **12,400 TPS**

Illustrative top-down pipeline-slot attribution

22%

8%

12%

58%

Retiring

Bad speculation

Frontend bound

Backend bound

Investigation direction: backend execution and memory behavior. These values are hypothetical and are not collected by BankPerf v0.3.

### **14.7 Performance regression methodology**

A production-quality hardware benchmark should control or record warm-up, CPU affinity, compiler version, generated code, CPU frequency, NUMA placement, working-set size, concurrency, thermal state, background activity and virtualization.

Measure distributions rather than only averages.

Retain raw observations so future changes can be compared against the original evidence.

## **15. Engineering decisions, risk register and technical debt**

### **15.1 Hardware optimization decision matrix**

| Workload characteristic    | Candidate optimization        | Main trade-off          |
| -------------------------- | ----------------------------- | ----------------------- |
| Large sequential scan      | Columnar representation       | Row reconstruction      |
| Random pointer chasing     | Compact structures            | Update complexity       |
| Unpredictable branches     | Conditional selection or SIMD | Additional computation  |
| Serial dependency chain    | Independent accumulators      | More registers          |
| Large object footprint     | Packed values                 | Conversion overhead     |
| High allocation rate       | Reuse or pooling              | Lifetime management     |
| Shared atomic hotspot      | Sharded state                 | Aggregation consistency |
| False sharing              | Cache-line separation         | Memory overhead         |
| TLB pressure               | Suitable large pages          | Allocation constraints  |
| Remote NUMA access         | Local allocation              | Placement complexity    |
| Memory bandwidth limit     | Reduce bytes transferred      | Algorithm redesign      |
| Instruction-cache pressure | Smaller hot code path         | Abstraction trade-offs  |

### **15.2 BankPerf architecture decision records**

Continuing from ADR-PERF-026 in Lesson 60:

| ADR          | Decision                                                                       |
| ------------ | ------------------------------------------------------------------------------ |
| ADR-PERF-027 | Preserve all inherited BankPerf files unchanged                                |
| ADR-PERF-028 | Execute the complete inherited baseline before implementation                  |
| ADR-PERF-029 | Separate native hardware-sensitive experiments from Python runtime experiments |
| ADR-PERF-030 | Use deterministic single-cycle randomized index rings                          |
| ADR-PERF-031 | Compare dependent sequential and randomized loads                              |
| ADR-PERF-032 | Exclude allocation and initialization from native timing                       |
| ADR-PERF-033 | Use fresh native subprocesses for each trial                                   |
| ADR-PERF-034 | Record compiler version and optimization flags                                 |
| ADR-PERF-035 | Sweep multiple bounded working-set sizes                                       |
| ADR-PERF-036 | Preserve raw structured benchmark observations                                 |
| ADR-PERF-037 | Measure Python allocation with explicit scope                                  |
| ADR-PERF-038 | Reuse inherited resource accounting for concurrency experiments                |
| ADR-PERF-039 | Detect PMU tool availability without inventing measurements                    |
| ADR-PERF-040 | Avoid environment-sensitive timing assertions in regression tests              |

### **15.3 Risk register**

| Risk                                              | Severity | Engineering control                         |
| ------------------------------------------------- | -------- | ------------------------------------------- |
| Confusing interpreter cost with hardware latency  | High     | Separate native and Python experiments      |
| Incorrect cache-level attribution                 | High     | Require PMU and topology evidence           |
| Compiler eliminating benchmark work               | High     | Observable checksum and assembly inspection |
| Misinterpreting guest topology                    | High     | Explicit virtualization scope               |
| CPU frequency variation                           | Medium   | Record and control frequency where feasible |
| Benchmark memory exhaustion                       | High     | Bounded working sets                        |
| False sharing introduced by optimization          | High     | Coherence profiling                         |
| Incorrect atomic memory ordering                  | Critical | Language-level synchronization contract     |
| SIMD financial overflow                           | Critical | Validated bounds or checked arithmetic      |
| Incorrect PMU event mapping                       | High     | Processor-specific documentation            |
| Counter multiplexing distortion                   | Medium   | Limit events and inspect running time       |
| Treating microbenchmark gains as production gains | High     | End-to-end workload validation              |

### **15.4 New technical debt**

| ID         | Outstanding capability                              |
| ---------- | --------------------------------------------------- |
| PERF-TD051 | Native Windows hardware collector                   |
| PERF-TD052 | Native macOS hardware topology collector            |
| PERF-TD053 | Actual PMU benchmark collection                     |
| PERF-TD054 | PMU event parsing and validation                    |
| PERF-TD055 | PMU multiplexing diagnostics                        |
| PERF-TD056 | Timed-region hardware counter boundaries            |
| PERF-TD057 | Native benchmark assembly verification              |
| PERF-TD058 | Native branch-pattern benchmark                     |
| PERF-TD059 | Native false-sharing benchmark                      |
| PERF-TD060 | Native atomic-contention benchmark                  |
| PERF-TD061 | Streaming memory-bandwidth benchmark                |
| PERF-TD062 | Independent-load memory-level parallelism sweep     |
| PERF-TD063 | NUMA-aware allocation experiments                   |
| PERF-TD064 | CPU affinity control                                |
| PERF-TD065 | CPU frequency and thermal monitoring                |
| PERF-TD066 | Explicit warm-up and cold-cache experiments         |
| PERF-TD067 | Native data-layout comparison                       |
| PERF-TD068 | Native SIMD benchmark                               |
| PERF-TD069 | C# BenchmarkDotNet integration                      |
| PERF-TD070 | Database-native hardware profiling                  |
| PERF-TD071 | Statistical confidence intervals                    |
| PERF-TD072 | Repeated concurrency trials                         |
| PERF-TD073 | Native benchmark correctness regression automation  |
| PERF-TD074 | Compiler failure and timeout reporting              |
| PERF-TD075 | Production hardware capability compatibility matrix |

### **15.5 Implementation limitations and unverified capabilities**

BankPerf v0.3 is an actual working educational hardware-performance laboratory, but it is not yet a production-grade microarchitecture profiler.

The following boundaries are important:

- All 14 inherited files were preserved byte-for-byte, but inherited technical debt remains unresolved.
- The native benchmark measures elapsed dependent-load cost, not isolated cache or DRAM latency.
- The processor topology is reported by a virtualized environment and cannot establish the physical host topology.
- No hardware PMU measurements were collected because `perf` was unavailable. The optional implementation currently probes accessibility rather than collecting and parsing benchmark-region counters.
- Native compilation and execution succeeded, but generated assembly was not inspected.
- Native trials were process-isolated but not CPU-pinned. Frequency, thermal state and background workload were not controlled.
- Cache flushing and explicit warm-up were not implemented.
- Python branch-pattern experiments cannot isolate hardware branch mispredictions.
- Python list and packed-array experiments include different interpreter execution paths.
- The threaded experiments use one trial per worker count, limiting statistical confidence.
- The six new unit tests do not directly execute the complete native benchmark. Native compilation and execution were verified separately.
- Native false-sharing, SIMD, streaming bandwidth and NUMA experiments remain proposed.
- C# examples were not compiled, and native database engines were not profiled.
- No upstream source repository was checked out. The source investigation maps are provided for further study.

The selected working-set sizes, trial counts, deterministic seed, compiler flags and benchmark implementation details were engineering choices made for this lesson.

## **16. References, engineering summary and next milestone**

### **16.1 Foundational literature**

| Reference                                      | Primary focus                                       |
| ---------------------------------------------- | --------------------------------------------------- |
| Computer Architecture: A Quantitative Approach | Processor architecture and quantitative performance |
| Computer Systems: A Programmer's Perspective   | Machine execution and memory hierarchy              |
| Systems Performance                            | Hardware and operating system profiling             |
| Computer Organization and Design               | Processor organization                              |
| The Art of Multiprocessor Programming          | Concurrent algorithms and memory ordering           |
| What Every Programmer Should Know About Memory | Memory architecture and locality                    |

### **16.2 Official documentation and source repositories**

| Technology           | Reference                                                                                                                                      |
| -------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------- |
| Intel architecture   | [Intel software developer manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html?utm_source=chatgpt.com) |
| Intel profiling      | [VTune Profiler](https://www.intel.com/content/www/us/en/developer/tools/oneapi/vtune-profiler.html?utm_source=chatgpt.com)                    |
| AMD profiling        | [AMD uProf](https://www.amd.com/en/developer/uprof.html?utm_source=chatgpt.com)                                                                |
| Arm architecture     | [Arm developer documentation](https://developer.arm.com/documentation?utm_source=chatgpt.com)                                                  |
| Apple performance    | [Apple developer documentation](https://developer.apple.com/documentation/?utm_source=chatgpt.com)                                             |
| Linux kernel         | [Kernel documentation](https://docs.kernel.org/?utm_source=chatgpt.com)                                                                        |
| Linux perf           | [perf documentation](https://perf.wiki.kernel.org/?utm_source=chatgpt.com)                                                                     |
| Linux source         | [Linux repository](https://github.com/torvalds/linux?utm_source=chatgpt.com)                                                                   |
| GCC                  | [GCC documentation](https://gcc.gnu.org/onlinedocs/?utm_source=chatgpt.com)                                                                    |
| CPython              | [CPython source](https://github.com/python/cpython?utm_source=chatgpt.com)                                                                     |
| Python allocation    | [tracemalloc documentation](https://docs.python.org/3/library/tracemalloc.html?utm_source=chatgpt.com)                                         |
| Python packed arrays | [array documentation](https://docs.python.org/3/library/array.html?utm_source=chatgpt.com)                                                     |
| .NET runtime         | [Runtime source](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                     |
| .NET SIMD            | [System.Numerics.Vector](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.vector?utm_source=chatgpt.com)                           |
| BenchmarkDotNet      | [Official documentation](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                  |
| PostgreSQL           | [PostgreSQL source](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                                               |
| MySQL                | [MySQL Server source](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                                            |
| SQL Server           | [Microsoft SQL documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                                   |

These reference entry points were not live-verified against current release-specific content during this lesson.

### **16.3 Essential CPU and memory engineering principles**

| Principle                                      | Engineering implication                      |
| ---------------------------------------------- | -------------------------------------------- |
| Algorithmic complexity is insufficient         | Measure actual hardware behavior             |
| IPC is not useful work                         | Optimize completed operations                |
| Memory latency differs from bandwidth          | Identify dependent versus independent access |
| Cache lines determine transfer granularity     | Improve spatial locality                     |
| Working-set size matters                       | Measure across cache and memory capacities   |
| Pointer chasing limits parallelism             | Reduce unnecessary indirection               |
| Branch patterns influence execution            | Inspect generated code and PMU evidence      |
| Compact data is not always faster              | Account for runtime conversion overhead      |
| SIMD is not automatically correct              | Preserve numerical semantics                 |
| Shared writes can limit scaling                | Investigate cache coherence                  |
| Database buffer hits are not CPU-cache hits    | Correlate multiple hierarchy levels          |
| Logical CPUs are not equivalent physical cores | Account for SMT and heterogeneous hardware   |
| Microbenchmarks are not production benchmarks  | Validate end-to-end goodput and correctness  |

### **16.4 Most important actual findings**

# **66.64×**

**Memory locality**

At a 32 MiB working set, randomized dependent loads were approximately 66.64 times slower than sequential dependent loads.

# **78.8%**

**Memory footprint**

Packed arrays reduced peak traced allocation by approximately 78.8% compared with boxed Python lists.

# **2.0×**

**Runtime overhead**

Despite the lower allocation footprint, the packed-array Python sum took approximately twice as long as the list sum.

# **25/25**

**Regression correctness**

All inherited and new regression tests passed.

These findings demonstrate why performance engineering requires both hardware-aware reasoning and actual measurement.

### **16.5 BankPerf development roadmap**

| Lesson | Topic                                  | Version | Status    |
| ------ | -------------------------------------- | ------- | --------- |
| 59     | End-to-End Performance Engineering     | v0.1    | Completed |
| 60     | Operating System Performance           | v0.2    | Completed |
| 61     | CPU & Memory Performance               | v0.3    | Completed |
| 62     | Network Performance Engineering        | v0.4    | Next      |
| 63     | .NET Runtime & CLR Internals           | v0.5    | Pending   |
| 64     | .NET Garbage Collection                | v0.6    | Pending   |
| 65     | C# Async/Await & Thread Pool Internals | v0.7    | Pending   |
| 66     | ASP.NET Core Performance               | v0.8    | Pending   |
| 67     | EF Core Performance Engineering        | v0.9    | Pending   |
| 68     | ADO.NET & Connection Pooling           | v0.10   | Pending   |
| 69     | Redis Performance Engineering          | v0.11   | Pending   |
| 70     | Messaging Performance Engineering      | v0.12   | Pending   |
| 71     | API & Microservices Performance        | v0.13   | Pending   |
| 72     | Container & Kubernetes Performance     | v0.14   | Pending   |
| 73     | Distributed Tracing & Profiling        | v0.15   | Pending   |
| 74     | End-to-End Performance Capstone        | v1.0    | Pending   |

### **16.6 Master curriculum progress**

Overall curriculum

# **58.65%**

61 of 104 lessons covered

Phase 05

# **18.75%**

3 of 16 lessons covered

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

3/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

43 lessons remaining. Progress measures curriculum coverage rather than independently assessed mastery.

# **Next lesson — Lesson 62: Network Performance Engineering**

Having studied operating system execution and processor-level performance, we will move to the communication path between distributed application components.

This lesson will explain why a fast database query can still produce a slow application request, why network round trips dominate some workloads, and how connection management, protocol behavior, serialization and backpressure influence distributed-system performance.

## **Proposed BankPerf v0.4 architecture**

\#chatgpt-mermaid-\_r_g0j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_g0j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_g0j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_g0j\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_g0j\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_g0j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_g0j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_g0j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_g0j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_g0j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_g0j\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_g0j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_g0j\_ p{margin:0;}#chatgpt-mermaid-\_r_g0j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_g0j\_ .label text,#chatgpt-mermaid-\_r_g0j\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ .node rect,#chatgpt-mermaid-\_r_g0j\_ .node circle,#chatgpt-mermaid-\_r_g0j\_ .node ellipse,#chatgpt-mermaid-\_r_g0j\_ .node polygon,#chatgpt-mermaid-\_r_g0j\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ .rough-node .label text,#chatgpt-mermaid-\_r_g0j\_ .node .label text,#chatgpt-mermaid-\_r_g0j\_ .image-shape .label,#chatgpt-mermaid-\_r_g0j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_g0j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ .rough-node .label,#chatgpt-mermaid-\_r_g0j\_ .node .label,#chatgpt-mermaid-\_r_g0j\_ .image-shape .label,#chatgpt-mermaid-\_r_g0j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_g0j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_g0j\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_g0j\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_g0j\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_g0j\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_g0j\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_g0j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_g0j\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_g0j\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_g0j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_g0j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_g0j\_ .icon-shape,#chatgpt-mermaid-\_r_g0j\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_g0j\_ .icon-shape p,#chatgpt-mermaid-\_r_g0j\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_g0j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_g0j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_g0j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_g0j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_g0j\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_g0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_g0j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_g0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_g0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_g0j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_g0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_g0j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_g0j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_g0j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_g0j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_g0j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ .node rect,#chatgpt-mermaid-\_r_g0j\_ .node circle,#chatgpt-mermaid-\_r_g0j\_ .node ellipse,#chatgpt-mermaid-\_r_g0j\_ .node polygon,#chatgpt-mermaid-\_r_g0j\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_g0j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_g0j\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_g0j\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_g0j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_g0j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf v0.3Network performancelaboratoryTCP client and serverConnection reusePayload-size experimentsRequest pipeliningLatency and throughputaccountingControlled delay andbackpressureOS resource correlationStructured networkbenchmark report

## **Complete Lesson 62 prompt**

Start Lesson 62 — Network Performance Engineering.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Teach me in full technical detail following our established 16-section learning standard.

Include network architecture, OSI and TCP/IP models, Ethernet, IP addressing, routing, MTU, MSS, fragmentation, network interface cards, DMA, interrupt handling, interrupt moderation, RSS, receive and transmit queues, NAPI, GRO, GSO, TSO, checksum offloading, kernel socket buffers, socket lifecycle, blocking and nonblocking sockets, readiness and completion notification, epoll, kqueue, IOCP and io_uring networking concepts.

Include TCP connection establishment, connection termination, sequence numbers, acknowledgements, sliding windows, flow control, congestion control, slow start, congestion avoidance, retransmission, retransmission timeout, fast retransmit, selective acknowledgements, congestion windows, receive windows, Nagle's algorithm, delayed acknowledgements, TCP_NODELAY, head-of-line blocking, connection reuse, keepalive, TIME_WAIT, ephemeral port exhaustion and connection backlog.

Include UDP, QUIC, HTTP/1.1, HTTP/2, HTTP/3, TLS handshake and encryption costs, session resumption, DNS latency, connection pooling, multiplexing, request pipelining, serialization, compression, application framing, message batching, backpressure, load balancers, proxies, NAT, service meshes and cloud network architecture.

Include mathematical models for propagation delay, transmission delay, processing delay, queueing delay, RTT, bandwidth-delay product, TCP window-limited throughput, serialization cost, packet overhead, connection establishment cost, TLS handshake cost, retransmission effects, Little's Law, concurrent request capacity, batching efficiency, fan-out tail latency and network amplification.

Compare Linux, Windows and macOS networking architectures. Correlate network behavior with SQL Server TDS, PostgreSQL wire protocol, MySQL client/server protocol, Redis, Kafka, HTTP APIs, ASP.NET Core, ADO.NET, database connection pools, distributed queries, replication, CDC and enterprise banking transaction processing.

Build upon Lessons 45–58 and 59–61 without unnecessary repetition.

Implement BankPerf v0.3 to v0.4 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Add a bounded local TCP client/server benchmark with explicit application framing, exact payload validation, robust partial-read and partial-write handling, timeouts, connection lifecycle management, connection reuse, request pipelining, payload-size sweeps, bounded concurrency, latency distributions, throughput accounting, logical byte accounting and process resource correlation using inherited BankPerf interfaces.

Where feasible, include controlled application-level delay, bounded server processing queues, slow consumers, backpressure and failure experiments. Clearly distinguish application-level delay injection from actual network latency, packet loss, TCP congestion and WAN simulation.

Execute actual loopback TCP experiments comparing connection-per-request versus persistent connections, multiple payload sizes, different concurrency levels and pipelining. Where supported, investigate socket buffer sizes and TCP_NODELAY. Collect repeated measurements and validate all responses.

Where available, inspect OS network statistics and appropriate TCP information. Do not fabricate packet counts, retransmissions, congestion windows, physical network throughput or hardware NIC measurements. Distinguish loopback results from real LAN, WAN, TLS and cloud-network behavior.

Include actual regression tests for message framing, fragmented application reads, invalid lengths, payload correctness, connection reuse, timeouts, interrupted connections, bounded concurrency, request accounting and inherited integration.

Include C# networking examples using Socket, TcpClient, NetworkStream, HttpClient and asynchronous I/O. Distinguish compiled examples from illustrative code.

Include representative source-code investigation, internal architecture diagrams, TCP message-sequence diagrams, mathematical calculations, actual benchmark results, database protocol comparisons, network observability, tcpdump, Wireshark, ss, iperf3, perf, eBPF, ETW and cloud-network diagnostics.

Include enterprise banking scenarios for payment APIs, database round trips, transaction replication, fraud-service fan-out, cross-region latency, settlement messaging, reconciliation and financial correctness under network failure.

Include production incident runbooks, practical laboratories, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankPerf v0.4 source code, structured measurements, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines.

Start Lesson 62 — Network Performance Engineering&#x20;

## **Lesson 61 deliverables**

**BankPerf v0.3 — Complete package**

21 files, including all 14 unchanged inherited files and seven new implementation and evidence files.

**Hardware performance laboratory — hardware.py**

Hardware detection, native benchmark orchestration, Python data-layout experiments, allocation and concurrency measurement.

**Native C benchmark — native.c**

Compiled and executed dependent-memory-access benchmark.

**Actual hardware benchmark results**

44 measured runs, raw observations, hardware capability information and compiler evidence.

**New regression tests**

Inherited baseline evidence · Complete regression evidence

19 inherited tests and six new tests passed.

**BankPerf v0.3 documentation**

Reproduction instructions, measurement semantics and implementation limitations.

**Lesson 61 completed. BankPerf v0.3 implemented using the actual previous package. All 25 regression tests passed, and 24 native C benchmark trials were successfully executed.**

The next milestone is network-level performance attribution, extending our engineering model from processor and memory behavior to communication between distributed banking applications and database systems.
