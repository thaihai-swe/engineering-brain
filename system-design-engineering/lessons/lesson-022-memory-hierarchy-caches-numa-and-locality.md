# **Lesson 022 — Memory Hierarchy, Caches, NUMA and Locality**

# **1. Context and Motivation**

In Lesson 021, we studied how processors execute instructions using pipelines, registers, execution units, branch prediction, out-of-order execution, SIMD and multiple hardware threads.

We now investigate another fundamental performance problem:

> A CPU may be capable of executing billions of operations per second, but it cannot execute useful operations if the required instructions and data are unavailable.

Consider two C# implementations that calculate a total transaction amount.

```csharp
long total = 0;

for (int i = 0; i < amounts.Length; i++)
{
    total += amounts[i];
}
```

Compared with:

```csharp
long total = 0;

foreach (int index in randomIndexes)
{
    total += amounts[index];
}
```

Both may perform the same number of additions and access the same amount of useful data.

However, their performance can differ enormously because they access memory differently.

Sequential access generally provides better spatial locality and opportunities for prefetching. Random access may cause expensive cache misses and dependent memory accesses.

This matters in enterprise systems, including:

- Banking account lookups.
- Database index traversal.
- Transaction processing.
- Financial journal aggregation.
- JSON serialization.
- In-memory caches.
- Large analytical workloads.
- Concurrent request processing.

## **1.1 Connecting memory performance to system design**

Business requestApplication algorithmData structures and memoryaccessCPU registers and cachesMain memory and NUMACPU waiting and memorytrafficCPU service demandThroughput and latencyResource saturationArchitecture and capacitydecisions

A system designer needs to understand that:

- A CPU upgrade does not automatically solve a memory bottleneck.
- Additional cores can increase competition for memory bandwidth.
- An application with sufficient RAM can still experience expensive memory access.
- Logically independent operations can contend for the same hardware cache line.
- Two identical servers can behave differently because of memory placement.

These are the problems we will investigate mathematically and experimentally.

# **2. Prerequisites and Learning Objectives**

## **2.1 Connections to previous lessons**

| Previous lesson            | Application in memory engineering               |
| -------------------------- | ----------------------------------------------- |
| 011 — Units and data sizes | Cache size, bandwidth and memory capacity       |
| 012 — Latency              | Memory-access latency and dependency chains     |
| 013 — Throughput           | Memory-access rate and bandwidth                |
| 014 — Concurrency          | Overlapping memory operations                   |
| 015 — Utilization          | Memory controller and bandwidth saturation      |
| 016 — Probability          | Cache hit and miss probabilities                |
| 017 — Percentiles          | Variable memory access times                    |
| 018 — Tail latency         | Amplification from repeated expensive accesses  |
| 019 — Queueing theory      | Memory controller queues                        |
| 020 — Benchmarking         | Cache-size and access-pattern experiments       |
| 021 — CPU architecture     | Execution stalls and hardware-level parallelism |

## **2.2 Learning objectives**

By the end of this lesson, you will understand:

- Why computers use multiple memory levels.
- How SRAM and DRAM differ.
- How CPU caches store and locate data.
- How cache addresses are divided into tags, indexes and offsets.
- Why cache misses occur.
- How replacement and write policies operate.
- How to derive average memory access time.
- How memory bandwidth and memory-level parallelism interact.
- How data layout influences hardware performance.
- How multicore processors maintain cache coherence.
- How false sharing degrades scalability.
- How NUMA affects memory access and infrastructure design.
- How to measure memory behavior using controlled experiments.
- How to apply these concepts to enterprise banking architecture.

# **3. Terminology and Memory Hierarchy Fundamentals**

## **3.1 Why does a memory hierarchy exist?**

Ideally, a computer would contain memory that is:

- Extremely fast.
- Extremely large.
- Inexpensive.
- Energy-efficient.

Physical memory technologies cannot simultaneously maximize all these properties.

Computers therefore use a hierarchy.

Conceptual memory hierarchy. Exact cache organization, capacity and latency vary by processor and platform.

Frequently needed data should remain near the processor, while less frequently needed data can reside in larger and slower memory levels.

## **3.2 Representative memory access latencies**

The following values are illustrative orders of magnitude, not specifications for every processor.

| Memory level      | Illustrative access latency                    |
| ----------------- | ---------------------------------------------- |
| Register operand  | Often available within the execution pipeline  |
| L1 data cache     | Approximately 1–2 ns                           |
| L2 cache          | Approximately 3–10 ns                          |
| L3 cache          | Approximately 10–50 ns                         |
| Local DRAM        | Approximately 60–120 ns                        |
| Remote NUMA DRAM  | Potentially appreciably higher than local DRAM |
| SSD random access | Tens to hundreds of microseconds or more       |

At 3 GHz:

\\[ T\_{\text{cycle}}=\frac{1}{3\times10^9} \approx0.333\text{ ns} \\]

A 100 ns memory access corresponds to:

\\[ 100/0.333\approx300\text{ CPU cycles} \\]

Those cycles can represent a substantial delay in a dependent instruction chain.

## **3.3 CPU registers versus caches**

A register is part of the CPU's execution model.

A cache stores copies of memory contents and is managed primarily by hardware.

| Characteristic    | Registers                                    | CPU cache                           |
| ----------------- | -------------------------------------------- | ----------------------------------- |
| Main purpose      | Immediate instruction operands               | Recently or nearby accessed memory  |
| Primary selection | Machine instructions and register allocation | Memory address and cache controller |
| Management        | Compiler, instructions and hardware          | Primarily hardware                  |
| Capacity          | Very small                                   | KiB to many MiB                     |
| Typical access    | Register operand                             | Memory load or store                |

## **3.4 SRAM — static random-access memory**

SRAM stores information using bistable electronic circuits.

A common SRAM cell implementation uses six transistors.

Conceptually:

```plaintext
Two interconnected storage nodes
          +
Access transistors
          +
Word line and bit lines
```

Properties:

- Does not require periodic refresh while powered.
- Fast access.
- Relatively expensive per bit.
- Lower storage density than DRAM.
- Volatile.

SRAM is widely used in processor caches.

## **3.5 DRAM — dynamic random-access memory**

DRAM typically stores each bit using a capacitor and access transistor.

Because stored charge leaks over time, DRAM requires periodic refresh.

Its advantages include:

- Higher storage density.
- Lower cost per bit.
- Large memory capacities.

Its disadvantages include:

- More complicated access operations.
- Refresh requirements.
- Higher access latency than SRAM.

### **SRAM cell**

Conceptual bistable storage.

### **DRAM cell**

Conceptual charge-based storage.

| Property                  | SRAM             | DRAM             |
| ------------------------- | ---------------- | ---------------- |
| Typical storage mechanism | Bistable circuit | Capacitor charge |
| Periodic refresh          | No               | Yes              |
| Relative speed            | Faster           | Slower           |
| Density                   | Lower            | Higher           |
| Typical use               | CPU cache        | Main memory      |

## **3.6 DRAM organization**

Main memory is organized into multiple levels of physical structure.

```plaintext
Memory controller
    └── Memory channel
          └── DIMM / memory module
                └── Rank
                      └── DRAM banks
                            └── Rows and columns
```

The precise organization depends on the memory technology.

A simplified DRAM read involves:

1. Select the required bank.
2. Activate a row if required.
3. Read selected columns.
4. Transfer data through the memory channel.
5. Precharge or retain the row according to controller policy.

Important timing concepts include:

- `tRCD`: delay between row activation and column access.
- `CL`: CAS read latency, expressed in memory clock cycles.
- `tRP`: row precharge time.
- `tRAS`: minimum row active time.

A row-buffer hit can avoid some activation and precharge overhead. Random access across competing rows may incur additional delays.

DRAM itself is therefore not a uniform, fixed-latency storage resource.

## **3.7 Memory latency versus memory bandwidth**

| Metric                   | Meaning                                  |
| ------------------------ | ---------------------------------------- |
| Memory latency           | Time for a particular access to complete |
| Memory bandwidth         | Amount of data transferred per second    |
| Access throughput        | Completed accesses per second            |
| Memory-level parallelism | Multiple outstanding memory operations   |

A memory system can have high bandwidth and still exhibit high random-access latency.

This is similar to a network connection with high bandwidth but large round-trip time.

# **4. Mental Models: Data Locality**

## **4.1 Temporal locality**

Temporal locality describes the tendency to access recently used information again.

```plaintext
A → B → A → C → A → B
```

Data item A is repeatedly accessed.

Examples:

- Frequently used configuration.
- Current transaction state.
- Hot customer accounts.
- Repeated access to loop variables.
- Recently accessed database pages.

## **4.2 Spatial locality**

Spatial locality describes the tendency to access memory addresses near recently accessed addresses.

```plaintext
1000 → 1008 → 1016 → 1024 → 1032
```

Sequential array traversal exhibits strong spatial locality.

When a CPU fetches a cache line, it obtains a block of adjacent addresses, not just the requested value.

## **4.3 Why cache lines exist**

Suppose each integer value occupies eight bytes and the processor uses 64-byte cache lines.

A cache line can contain:

\\[ 64/8=8 \\]

values.

### **Accessing one value can fetch eight adjacent values**

Assumes the array begins on a cache-line boundary and uses contiguous 8-byte elements.

If we visit all eight values sequentially, the line transfer may serve eight useful accesses.

If we visit only the first value before jumping elsewhere, seven values may be transferred without being used.

## **4.4 Interactive cache-line utilization demonstration**

### **Spatial locality and cache-line efficiency**

Element size

4 bytes8 bytes16 bytes

Access every Nth element

1

Useful data in this line

# **64 B**

Useful line fraction

# **100.0%**

Assumes the first element is aligned and accessed. For arbitrary stride patterns, utilization can vary between successive cache lines.

## **4.5 Working set**

The working set is the amount of actively accessed data within a selected execution interval.

An application may allocate 20 GiB of memory while frequently using only 200 MiB.

Conversely, a 1 GiB allocated structure may exhibit poor cache locality if accesses are uniformly scattered throughout it.

Important distinction:

\\[ \text{Allocated memory}\ne\text{Active working set} \\]

The working set helps determine whether a workload fits in L1, L2, L3 or must frequently access DRAM.

# **5. Mathematics and Formal Cache Architecture**

## **5.1 Cache geometry**

A conventional set-associative cache has four important parameters:

| Symbol  | Meaning                        |
| ------- | ------------------------------ |
| \\(C\\) | Data capacity in bytes         |
| \\(B\\) | Cache-line size in bytes       |
| \\(A\\) | Associativity, or ways per set |
| \\(S\\) | Number of sets                 |

Total cache lines:

\\[ N\_{\text{lines}}=\frac{C}{B} \\]

Number of sets:

\\[ \boxed{S=\frac{C}{BA}} \\]

Equivalently:

\\[ \boxed{C=SAB} \\]

### **Worked example**

Suppose an L1 cache has:

- Capacity: 32 KiB.
- Line size: 64 B.
- Associativity: eight ways.

Then:

\\[ C=32768\text{ B} \\]

\\[ N\_{\text{lines}}=\frac{32768}{64}=512 \\]

\\[ S=\frac{512}{8}=64 \\]

The cache contains:

```plaintext
64 sets
× 8 ways per set
× 64 bytes per line
= 32 KiB of data
```

Tag and controller metadata require additional storage beyond this data capacity.

## **5.2 Direct-mapped cache**

A direct-mapped cache has one way per set.

\\[ A=1 \\]

Each memory block maps to exactly one cache entry.

\\[ \text{set}=\text{block number}\bmod S \\]

This is relatively simple but can produce conflict misses.

## **5.3 Fully associative cache**

A fully associative cache has one set with many possible line locations.

\\[ S=1 \\]

A memory block can occupy any cache entry.

It reduces mapping conflicts, but finding a matching line and selecting replacements becomes more expensive as capacity grows.

## **5.4 Set-associative cache**

A set-associative cache provides multiple ways per set.

A memory block maps to one set but can reside in any of the ways within that set.

Direct mapped

Two-way set associative

Fully associative

Each model has four total lines. Highlighted entries indicate possible placements for a selected memory block.

## **5.5 Cache address decomposition**

In a simplified physically indexed, physically tagged cache with power-of-two geometry:

```plaintext
Memory address
┌───────────────────────┬──────────────┬──────────────┐
│ Tag                   │ Set index    │ Byte offset  │
└───────────────────────┴──────────────┴──────────────┘
```

Offset bits:

\\[ b=\log_2B \\]

Index bits:

\\[ s=\log_2S \\]

Tag bits:

\\[ t=P-s-b \\]

Where \\(P\\) is the modeled address width.

For the earlier 32 KiB eight-way cache with 64-byte lines:

\\[ b=\log_2 64=6 \\]

\\[ s=\log_2 64=6 \\]

For a hypothetical 48-bit physical-address model:

\\[ t=48-6-6=36 \\]

The address contains:

| Field     | Width   |
| --------- | ------- |
| Tag       | 36 bits |
| Set index | 6 bits  |
| Offset    | 6 bits  |

Real processors may use virtual indexing, physical tags, cache slicing, hashing or other mapping mechanisms. Our simple model isolates the core concepts.

## **5.6 Address mapping algorithm**

For byte address \\(x\\):

\\[ \text{block}=\left\lfloor\frac{x}{B}\right\rfloor \\]

\\[ \text{offset}=x\bmod B \\]

\\[ \text{set}=\text{block}\bmod S \\]

\\[ \text{tag}=\left\lfloor\frac{\text{block}}{S}\right\rfloor \\]

### **Example: address 5000**

Assume:

- Line size: 64 bytes.
- 64 sets.

Then:

\\[ \text{block}=\lfloor5000/64\rfloor=78 \\]

\\[ \text{offset}=5000\bmod64=8 \\]

\\[ \text{set}=78\bmod64=14 \\]

\\[ \text{tag}=\lfloor78/64\rfloor=1 \\]

The processor searches set 14 for a valid entry with tag 1.

## **5.7 Interactive cache-mapping calculator**

### **Cache address and geometry explorer**

Cache capacity32 KiB

Associativity8-way

Cache-line size

32 B64 B128 B

Decimal byte address

Number of sets

## **64**

Total cache lines

## **512**

Line number

## **78**

Line's starting address

## **4992**

Teaching model with power-of-two parameters and modulo indexing. Fields are shown schematically, not to proportional bit width.

# **6. Internal Cache Architecture**

## **6.1 Anatomy of a cache line**

A cache entry contains both data and metadata.

```plaintext
┌───────┬───────┬──────────┬───────────────┬──────────┐
│ Valid │ Dirty │ Tag      │ Data payload  │ Other    │
│ flag  │ state │          │               │ metadata │
└───────┴───────┴──────────┴───────────────┴──────────┘
```

| Component                     | Purpose                                                    |
| ----------------------------- | ---------------------------------------------------------- |
| Valid bit                     | Indicates whether an entry contains meaningful cached data |
| Tag                           | Identifies the associated memory block                     |
| Dirty state                   | Indicates modification not yet propagated to a lower level |
| Data                          | Cached block contents                                      |
| Replacement state             | Helps select eviction victims                              |
| Coherence state               | Tracks permissions and sharing in multicore systems        |
| ECC/parity, where implemented | Helps detect or correct corruption                         |

Dirty and coherence information may be encoded together rather than stored as independent fields.

## **6.2 Set-associative lookup architecture**

Requested addressTagSet indexByte offsetSelected cache setWay 0 tag and dataWay 1 tag and dataWay 2 tag and dataWay 3 tag and dataTag comparisonsValid matching tag?Select matching dataReturn requested bytesInitiate cache missLower memory levelYesNo

The cache lookup must locate the correct set, compare candidate tags and select the desired byte or word.

Higher associativity provides more candidate locations, but may increase lookup circuitry, energy or complexity.

## **6.3 Cache hits and misses**

A cache hit occurs when the requested memory block is available in an appropriate cache entry.

A cache miss occurs when it is not available at that level.

A cache miss does not necessarily imply access to DRAM.

For example:

```plaintext
L1 miss
  ↓
L2 hit
  ↓
Return data
```

This is an L1 miss and an L2 hit.

## **6.4 L1, L2 and L3 caches**

| Cache level           | Typical relationship to processor cores   | Common purpose               |
| --------------------- | ----------------------------------------- | ---------------------------- |
| L1 instruction cache  | Usually close and private to a core       | Machine instructions         |
| L1 data cache         | Usually close and private to a core       | Frequently accessed data     |
| L2                    | Often private to a core, sometimes shared | Larger secondary working set |
| L3 / last-level cache | Frequently shared within a core group     | Larger shared working set    |

A conceptual four-core system:

Illustrative topology. Real processors may have multiple LLC groups, cache slices, chiplets and more complex sharing relationships.

## **6.5 Inclusive, exclusive and non-inclusive caches**

### **Inclusive cache hierarchy**

If a higher-level cache contains a line, the inclusive lower-level cache also contains it, according to that hierarchy's inclusion contract.

For example:

\\[ \text{L2 contents}\subseteq\text{L3 contents} \\]

Potential advantages:

- Simpler filtering of coherence requests.
- Easier identification of cached lines.

Potential disadvantages:

- Data duplication consumes capacity.
- Eviction from an inclusive lower cache may require invalidation of upper-level copies.

### **Exclusive cache hierarchy**

Different levels aim not to hold duplicate copies of the same data blocks.

This can increase combined effective cache capacity, at the cost of more complicated line movement.

### **Non-inclusive, non-exclusive hierarchy**

There is no universal inclusion or exclusion requirement.

A block may reside in multiple levels or only one level depending on hardware policy.

| Property           | Inclusive                            | Exclusive                      | Non-inclusive            |
| ------------------ | ------------------------------------ | ------------------------------ | ------------------------ |
| Duplication        | Required for included levels         | Generally avoided              | Permitted                |
| Effective capacity | Reduced by duplicate copies          | Potentially greater            | Workload-dependent       |
| Eviction behavior  | Can require upper-level invalidation | May move blocks between levels | Implementation-dependent |

Do not assume that L3 capacity plus all L2 capacities equals usable distinct cached data.

# **7. Cache Algorithms, Misses and Write Policies**

## **7.1 Read path**

For a read operation:

```plaintext
1. Receive memory address.
2. Identify set and tag.
3. Check valid tags.
4. If matching line exists, return data.
5. Otherwise request the line from another cache or lower level.
6. Select a replacement entry if necessary.
7. Install the line.
8. Resume dependent execution.
```

Modern processors may support forwarding, speculative loading and multiple simultaneous outstanding misses.

## **7.2 Cache miss classifications**

| Miss type       | Cause                                                                     |
| --------------- | ------------------------------------------------------------------------- |
| Compulsory miss | First access to a block in the classical cache model                      |
| Capacity miss   | Working set exceeds modeled cache capacity                                |
| Conflict miss   | Blocks compete for the same set despite space elsewhere                   |
| Coherence miss  | Another core's coherence activity invalidates or changes access to a line |

The classical 3C taxonomy distinguishes compulsory, capacity and conflict misses by comparing cache models. Coherence misses extend this reasoning to multicore systems.

## **7.3 Worked conflict miss example**

Assume:

- Cache capacity: 256 bytes.
- Line size: 64 bytes.
- Direct mapped.
- Four sets.

Access the following two addresses repeatedly:

```plaintext
0, 256, 0, 256, 0, 256
```

For address 0:

\\[ \text{set}=0\bmod4=0 \\]

For address 256:

\\[ \text{set}=4\bmod4=0 \\]

Both blocks map to set 0.

| Access | Address | Set | Result                   |
| ------ | ------- | --- | ------------------------ |
| 1      | 0       | 0   | Miss                     |
| 2      | 256     | 0   | Miss, evicts first block |
| 3      | 0       | 0   | Miss                     |
| 4      | 256     | 0   | Miss                     |
| 5      | 0       | 0   | Miss                     |
| 6      | 256     | 0   | Miss                     |

Even though the cache has room for four lines, this access pattern suffers a 100% miss rate.

The problem is mapping conflict rather than total cache capacity.

With a two-way cache of the same overall capacity, both blocks can remain in their shared set.

Only the first reference to each block must miss in this simplified example.

## **7.4 Replacement policies**

When a set is full, the controller chooses a victim.

| Policy             | Mechanism                                      |
| ------------------ | ---------------------------------------------- |
| LRU                | Evict least recently used entry                |
| FIFO               | Evict oldest inserted entry                    |
| Random             | Select a victim pseudorandomly                 |
| Pseudo-LRU         | Approximate recency using less metadata        |
| RRIP-like policies | Estimate future reuse distance                 |
| LFU                | Prefer to retain frequently referenced entries |

Exact LRU tracks relative recency between entries, becoming more expensive at high associativity.

Real hardware caches often use approximations or adaptive policies rather than textbook LRU.

## **7.5 Cache pollution**

Cache pollution occurs when low-reuse data displaces valuable reusable data.

Consider:

```plaintext
Frequently reused account metadata
               +
A large one-time statement export
```

The statement export may bring a large number of lines into cache, evicting hot account data.

The system performs unnecessary expensive reloads of previously useful data.

## **7.6 Cache thrashing**

Thrashing describes frequent eviction and reloading that prevents the cache from retaining useful data.

Examples:

- Alternating blocks mapping to the same set.
- Repeated scans of a working set larger than cache.
- Multiple workloads competing for the shared LLC.
- Contending writers repeatedly invalidating the same line.

The symptoms can resemble insufficient CPU capacity because memory stalls consume time while requests execute.

## **7.7 Write-through policy**

With write-through caching, a store updates the current cached copy and propagates the write toward the next memory level.

CPU storeUpdate cacheWrite bufferLower memory level

Potential benefits:

- Lower levels are updated promptly through the write path.
- Cache eviction does not require ordinary dirty-line writeback for those stores.

Costs:

- More lower-level write traffic.
- Dependence on store-buffer and downstream write throughput.

Write buffers can allow execution to continue before downstream propagation completes.

## **7.8 Write-back policy**

With write-back caching, modifications can remain in the cache until eviction, coherence activity or another relevant condition requires propagation.

```plaintext
CPU writes cache line
        ↓
Line becomes modified
        ↓
Additional writes remain cached
        ↓
Writeback when required
```

A dirty line contains data newer than the relevant lower-level copy.

Write-back avoids sending every individual store to main memory.

## **7.9 Write-allocate and no-write-allocate**

These policies determine what happens when a store misses in a cache.

| Policy            | Behavior on store miss                                        |
| ----------------- | ------------------------------------------------------------- |
| Write-allocate    | Obtain a cache entry and apply the store                      |
| No-write-allocate | Send the store onward without allocating a line in that cache |

Write-back is commonly associated with write-allocate, and write-through can be associated with no-write-allocate, although actual combinations and specialized instructions vary.

### **Read for ownership**

A core intending to modify a coherent cache line may need to obtain exclusive write permission.

This can involve:

- Retrieving current line data.
- Requesting ownership.
- Invalidating shared copies.

Consequently, writing an 8-byte value can cause more than eight bytes of memory-system traffic.

## **7.10 Store buffers**

A store buffer temporarily holds pending stores before their final cache or memory-system completion.

It permits the execution pipeline to proceed without waiting for every store immediately.

A load may obtain a value from an earlier store to the same address through store-to-load forwarding, where supported and permitted.

Store buffers are finite. If they fill, further store-related execution can stall.

They also help explain why:

- Instruction retirement does not necessarily imply immediate visibility to every other core.
- Writing many independent memory locations can become a resource bottleneck.
- Memory ordering must be understood separately from cache coherence.

# **8. Memory Access Timelines, Prefetching and Cache Behavior**

## **8.1 Sequential versus dependent random access**

These access patterns lead to very different performance.

A sequential stream can benefit from predictable addresses and overlapping fetches.

A dependent random-load chain may expose a large portion of memory latency because the processor cannot determine the next address until the current load finishes.

## **8.2 Hardware prefetching**

Hardware prefetchers attempt to anticipate future memory accesses.

For example:

```plaintext
Read address 0
Read address 64
Read address 128
```

The processor may infer a stream of future accesses and request upcoming lines.

Prefetching can reduce demand-load waiting time.

However, aggressive or inaccurate prefetching may:

- Waste bandwidth.
- Consume cache capacity.
- Evict useful data.
- Increase contention.

Not every processor recognizes the same access patterns.

## **8.3 Software prefetching**

Software may provide explicit memory-access hints on supported architectures.

C example using a GCC builtin:

```c
for (size_t i = 0; i < count; i++)
{
    if (i + 16 < count)
        __builtin_prefetch(&values[i + 16]);

    sum += values[i];
}
```

The optimal prefetch distance depends on computation time, memory latency and other overlapping requests.

An estimate:

\\[ d\approx \frac{\text{Memory latency}} {\text{Time between processed elements}} \\]

If memory latency is 100 ns and one element is processed every 5 ns:

\\[ d\approx20\text{ elements} \\]

This is a starting heuristic, not a universal best distance.

## **8.4 Interactive cache simulator**

The following simulator demonstrates conflict and capacity miss behavior using a small teaching cache.

### **Cache hits, evictions and associativity simulator**

256-byte cache · 64-byte lines · LRU replacement

Direct mapped2-wayFully associative

Memory access patternConflicting blocks: 0, 256

Accesses processed

8 / 16

PreviousNext access

Hits

# **0**

Misses

# **8**

Hit rate

# **0.0%**

H = hit; M = miss. Each displayed set is ordered from least recently used to most recently used among valid entries.

With this simulator, changing associativity eliminates the two-block conflict pattern but does not eliminate capacity pressure caused by cycling through eight lines in a four-line cache.

# **9. Mathematical Memory Performance Models**

## **9.1 Cache hit rate and miss rate**

For \\(N\\) cache accesses:

\\[ N=H+M \\]

Where:

- \\(H\\): cache hits.
- \\(M\\): cache misses.

Hit rate:

\\[ h=\frac{H}{N} \\]

Miss rate:

\\[ m=\frac{M}{N} \\]

Therefore:

\\[ \boxed{h+m=1} \\]

Suppose:

```plaintext
Total accesses: 1,000,000
Cache hits:       980,000
Cache misses:      20,000
```

\\[ h=98\\%,\qquad m=2\\% \\]

A small miss rate can be important when the miss penalty is large.

## **9.2 Average Memory Access Time (AMAT)**

For a single cache level:

\\[ \boxed{ AMAT=T\_{\text{hit}}+ mP\_{\text{miss}} } \\]

Where:

- \\(T\_{\text{hit}}\\): time spent checking/accessing the cache.
- \\(m\\): cache miss probability.
- \\(P\_{\text{miss}}\\): additional time incurred on a miss.

### **Derivation using conditional expectation**

A hit has probability \\(h\\) and costs:

\\[ T\_{\text{hit}} \\]

A miss has probability \\(m\\) and costs:

\\[ T\_{\text{hit}}+P\_{\text{miss}} \\]

Expected access time:

\\[ E[T]=hT\_{\text{hit}} +m(T\_{\text{hit}}+P\_{\text{miss}}) \\]

Since \\(h+m=1\\):

\\[ \boxed{ E[T]=T\_{\text{hit}}+mP\_{\text{miss}} } \\]

## **9.3 Worked AMAT calculation**

Assume:

- L1 access time: 1 ns.
- Additional miss penalty: 100 ns.
- Hit rate: 99%.

Then:

\\[ AMAT=1+0.01(100) \\]

\\[ \boxed{AMAT=2\text{ ns}} \\]

If the hit rate falls to 95%:

\\[ AMAT=1+0.05(100)=6\text{ ns} \\]

This is a threefold increase in average modeled access time.

| Hit rate | Miss rate | AMAT   |
| -------- | --------- | ------ |
| 99.9%    | 0.1%      | 1.1 ns |
| 99%      | 1%        | 2 ns   |
| 98%      | 2%        | 3 ns   |
| 95%      | 5%        | 6 ns   |
| 90%      | 10%       | 11 ns  |

Add More

0.020.040.060.080.10.120.140.160.180.2510152025303540−5−10

Give feedback

The horizontal axis represents miss probability. The vertical axis represents average access time in nanoseconds for a fixed 1 ns hit cost and different miss penalties.

## **9.4 Local versus global miss rates**

Consider three cache levels.

- L1 miss rate: 10%.
- Of requests reaching L2, 20% miss.
- Of requests reaching L3, 30% miss.

The L2 local miss rate is 20%.

But its global miss probability relative to original requests is:

\\[ P(L2\_{\text{miss}})=0.1(0.2)=0.02 \\]

The probability of reaching DRAM is:

\\[ P(DRAM)=0.1(0.2)(0.3) \\]

\\[ \boxed{P(DRAM)=0.006=0.6\\%} \\]

For one million original requests:

| Outcome     | Expected accesses |
| ----------- | ----------------- |
| L1 hit      | 900,000           |
| L2 hit      | 80,000            |
| L3 hit      | 14,000            |
| DRAM access | 6,000             |

Do not directly average the local miss rates of different cache levels.

## **9.5 Multilevel AMAT derivation**

Assume the following incremental access costs:

- \\(t_1\\): L1 lookup.
- \\(t_2\\): additional L2 lookup after L1 miss.
- \\(t_3\\): additional L3 lookup after L2 miss.
- \\(t_M\\): additional main-memory access after L3 miss.

Then:

\\[ AMAT=t_1+ m_1(t_2+m_2(t_3+m_3t_M)) \\]

Expanding:

\\[ \boxed{ AMAT=t_1+m_1t_2+m_1m_2t_3+m_1m_2m_3t_M } \\]

Let:

| Parameter                 | Value  |
| ------------------------- | ------ |
| L1 lookup                 | 1 ns   |
| L2 additional lookup      | 4 ns   |
| L3 additional lookup      | 15 ns  |
| DRAM additional access    | 100 ns |
| L1 local miss probability | 10%    |
| L2 local miss probability | 20%    |
| L3 local miss probability | 30%    |

\\[ AMAT=1+0.1(4)+0.1(0.2)(15) +0.1(0.2)(0.3)(100) \\]

\\[ AMAT=1+0.4+0.3+0.6 \\]

\\[ \boxed{AMAT=2.3\text{ ns}} \\]

The DRAM component contributes 0.6 ns to the average despite only 0.6% of references reaching it.

## **9.6 Interactive multilevel AMAT calculator**

### **Three-level cache and AMAT calculator**

L1 local miss rate

10%

L2 local miss rate

20%

L3 local miss rate

30%

Additional DRAM latency

100 ns

Average memory access time

# **2.300 ns**

References reaching DRAM

# **0.600%**

Contribution to average access time

L1

1.000 ns

L2

0.400 ns

L3

0.300 ns

DRAM

0.600 ns

Fixed incremental lookup costs of 1, 4 and 15 ns. Assumes serial lookup and does not account for overlapped memory requests, prefetching or coherence traffic.

## **9.7 AMAT versus actual application runtime**

AMAT describes an average access cost under an assumed memory model.

It does not imply:

\\[ T\_{\text{application}} = N\_{\text{references}}\times AMAT \\]

because modern processors can overlap memory operations and useful computation.

For strongly dependent chains, however, the sum of access latencies can be a meaningful critical-path approximation.

## **9.8 Memory-level parallelism (MLP)**

Memory-level parallelism is the number of memory requests that can be outstanding concurrently.

Using an application of Little's Law:

\\[ L=XW \\]

For memory requests:

\\[ \boxed{ X\_{\text{memory}}\approx\frac{MLP}{T\_{\text{access}}} } \\]

If each request retrieves a line of size \\(B\\):

\\[ \boxed{ BW\approx\frac{MLP\times B}{T\_{\text{access}}} } \\]

Assume:

- Access latency: 100 ns.
- Line size: 64 bytes.

| Outstanding independent line accesses | Latency-limited bandwidth |
| ------------------------------------- | ------------------------- |
| 1                                     | 0.64 GB/s                 |
| 4                                     | 2.56 GB/s                 |
| 8                                     | 5.12 GB/s                 |
| 16                                    | 10.24 GB/s                |
| 32                                    | 20.48 GB/s                |
| 64                                    | 40.96 GB/s                |

The actual throughput is further bounded by memory controller capacity and other resources.

A single pointer chain may have an MLP near one, whereas independent sequential streams may sustain many outstanding requests.

## **9.9 Interactive memory bandwidth and parallelism calculator**

### **Memory latency versus bandwidth capacity**

Mean line-access latency

100 ns

Outstanding independent line requests

16

Available memory bandwidth

40 GB/s

Latency-limited bandwidth

# **10.24 GB/s**

Modeled deliverable bandwidth

# **10.24 GB/s**

Outstanding requests to reach bandwidth limit

## **63**

Limiting factor

## **Latency / MLP**

Assumes 64-byte transfers, independent outstanding requests and fixed latency. Actual latency usually changes as bandwidth becomes saturated.

# **10. Memory Access Patterns, Data Layout and Engineering Trade-offs**

## **10.1 Pointer chasing**

Pointer chasing occurs when one memory access determines the address of the next access.

```c
while (node != NULL)
{
    total += node->amount;
    node = node->next;
}
```

The CPU cannot know the next node's address until it obtains the current node's `next` pointer.

Node ANode BNode CNode D

This creates a dependency chain of memory accesses.

Examples:

- Linked lists.
- Tree traversal.
- Hash-table collision chains.
- Object-reference graphs.
- Some database index traversals.

For \\(n\\) fully dependent memory accesses, each costing \\(L\\):

\\[ T\approx nL \\]

At 100 ns per access, one million dependent accesses require approximately:

\\[ 10^6(100\text{ ns})=0.1\text{ s} \\]

This excludes other computation and variations in cache behavior.

## **10.2 Arrays versus linked structures**

| Property            | Contiguous array   | Scattered linked nodes         |
| ------------------- | ------------------ | ------------------------------ |
| Spatial locality    | Usually strong     | Potentially weak               |
| Address calculation | Predictable        | Often dependent                |
| Prefetching         | Often effective    | More difficult                 |
| Metadata            | Relatively compact | References and object metadata |
| Vectorization       | Often easier       | More difficult                 |
| Arbitrary access    | Direct indexing    | May require traversal          |

This helps explain why two algorithms with the same asymptotic complexity can have very different real performance.

## **10.3 Row-major memory layout**

A row-major two-dimensional array stores row elements contiguously.

For a matrix with \\(R\\) rows and \\(C\\) columns:

\\[ \boxed{ address(i,j)=base+(iC+j)w } \\]

Where \\(w\\) is element width.

For a row-major matrix, iterating across columns within a row gives sequential memory access:

```csharp
for (int i = 0; i < rows; i++)
{
    for (int j = 0; j < columns; j++)
    {
        sum += matrix[i, j];
    }
}
```

Reversing the loops may introduce large memory strides.

## **10.4 Column-major layout**

In column-major storage:

\\[ \boxed{ address(i,j)=base+(jR+i)w } \\]

Columns are stored contiguously.

The optimal traversal direction depends on the actual physical layout.

Numbers indicate visit order. In actual row-major storage, the left traversal follows contiguous addresses.

## **10.5 Array of structures (AoS)**

A transaction record might contain:

```csharp
public struct Transaction
{
    public long AccountId;
    public long AmountCents;
    public long Timestamp;
    public long Reference;
}
```

An array of these records conceptually stores:

```plaintext
[Id, Amount, Timestamp, Reference]
[Id, Amount, Timestamp, Reference]
[Id, Amount, Timestamp, Reference]
```

AoS is useful when each operation needs most fields of one transaction.

## **10.6 Structure of arrays (SoA)**

A structure-of-arrays layout stores each field separately:

```csharp
long[] accountIds;
long[] amounts;
long[] timestamps;
long[] references;
```

This is useful when processing many records but accessing only selected fields.

Array of structures

Structure of arrays

When computing the sum of transaction amounts, the SoA representation places the required values next to each other.

This is closely related to the differences between row-oriented and column-oriented database execution.

## **10.7 Worked data-layout calculation**

Assume:

- 1,000,000 financial journal records.
- Each record occupies 64 bytes.
- Only an 8-byte amount field is required for aggregation.

AoS memory footprint:

\\[ V\_{\text{AoS}}=1000000(64)=64\text{ MB} \\]

SoA amount-column footprint:

\\[ V\_{\text{SoA}}=1000000(8)=8\text{ MB} \\]

Ideal reduction in relevant line traffic for a cold scan:

\\[ \frac{64-8}{64}=87.5\\% \\]

The maximum potential improvement from traffic reduction is substantial, but actual runtime speedup depends on cache behavior, vectorization, memory bandwidth and other costs.

## **10.8 Cache alignment**

An object is aligned when its starting address is a multiple of a specified alignment requirement.

For alignment \\(A\\):

\\[ address\bmod A=0 \\]

Alignment can improve:

- Efficient wide loads.
- Cache-line placement.
- Separation of per-thread counters.
- Atomic operation suitability.

However, padding increases memory footprint.

A cache-aligned 8-byte counter may occupy a 64-byte or 128-byte slot to avoid sharing. That can be beneficial for frequent writes, but wasteful for millions of rarely updated counters.

# **11. Memory Bandwidth, Memory Wall and Capacity**

## **11.1 Memory-channel bandwidth**

For a memory channel transferring 64 payload data bits per transfer:

\\[ BW= \text{Transfer rate}\times8\text{ bytes} \\]

For an illustrative DDR rate of 5600 MT/s:

\\[ BW=5600\times10^6(8) \\]

\\[ \boxed{BW=44.8\text{ GB/s}} \\]

With eight equivalent fully utilized channels:

\\[ BW\_{\text{theoretical}}=8(44.8)=358.4\text{ GB/s} \\]

This is theoretical aggregate payload bandwidth.

Real sustainable bandwidth is affected by:

- Memory read/write mixture.
- Request distribution across channels.
- Bank conflicts and row locality.
- Memory controller scheduling.
- Refresh.
- NUMA placement.
- Concurrent workloads.
- Platform configuration.

## **11.2 Bandwidth saturation**

Suppose a server sustains 40 GB/s for a particular workload.

Each worker generates 8 GB/s demand.

Then:

\\[ N\_{\max}=\frac{40}{8}=5 \\]

Beyond approximately five idealized workers, adding more workers cannot increase aggregate memory throughput proportionally.

Offered bandwidth demandModeled delivered bandwidth

0 GB/s25 GB/s50 GB/s75 GB/s100 GB/s123456810

*Illustrative capacity model, not hardware measurements.*

Individual worker throughput decreases once the shared resource is saturated.

## **11.3 The memory wall**

The memory wall describes the performance gap between processor execution capability and access to main memory.

A CPU's arithmetic units can operate at extremely high throughput, yet a workload may fail to utilize them because it cannot supply operands quickly enough.

Examples:

- Traversing scattered account objects.
- Large hash-table lookups.
- Deep index lookups.
- Random graph traversal.
- Memory-intensive analytical processing.

## **11.4 Arithmetic intensity and the Roofline model**

Arithmetic intensity measures computational work relative to memory traffic.

\\[ AI=\frac{\text{Operations}}{\text{Bytes transferred}} \\]

A simplified Roofline-type performance bound:

\\[ \boxed{ P\le\min(P\_{\text{compute,max}},BW\_{\text{memory}}\times AI) } \\]

Suppose:

- Compute capacity: 200 GFLOP/s.
- Memory bandwidth: 50 GB/s.

The transition intensity is:

\\[ AI\_{\text{critical}}=\frac{200}{50}=4 \text{ FLOP/byte} \\]

| Arithmetic intensity | Memory-limited bound | Overall modeled bound |
| -------------------- | -------------------- | --------------------- |
| 0.5 FLOP/B           | 25 GFLOP/s           | 25 GFLOP/s            |
| 1 FLOP/B             | 50 GFLOP/s           | 50 GFLOP/s            |
| 2 FLOP/B             | 100 GFLOP/s          | 100 GFLOP/s           |
| 4 FLOP/B             | 200 GFLOP/s          | 200 GFLOP/s           |
| 8 FLOP/B             | 400 GFLOP/s          | 200 GFLOP/s           |

### **Interactive Roofline performance model**

Memory bandwidth

50 GB/s

Peak compute capacity

200 GFLOP/s

Arithmetic intensity

2.0 FLOP/B

Modeled throughput bound

# **100.0 GFLOP/s**

Limiting resource

## **Memory bandwidth**

Idealized performance upper bound. Does not guarantee achievable throughput.

## **11.5 Memory-related CPU stalls**

A simplified CPI decomposition:

\\[ CPI\_{\text{total}} \approx CPI\_{\text{base}}+ CPI\_{\text{memory stalls}} \\]

If there are \\(r\\) memory references per instruction, miss probability \\(m\\), and effective exposed miss penalty \\(P\\):

\\[ CPI\_{\text{memory stalls}}\approx rmP \\]

For:

- Base CPI: 0.8.
- 0.4 memory references per instruction.
- 2% expensive misses.
- Effective exposed miss penalty: 150 cycles.

\\[ CPI=0.8+0.4(0.02)(150) \\]

\\[ \boxed{CPI=2.0} \\]

If the expensive miss rate falls to 0.5%:

\\[ CPI'=0.8+0.4(0.005)(150)=1.1 \\]

At equal frequency and instruction count:

\\[ S=\frac{2.0}{1.1}\approx1.82 \\]

The improvement comes from memory behavior, not from adding processor cores.

# **12. Multicore Cache Coherence and Correctness**

## **12.1 Why cache coherence is necessary**

Suppose two cores cache a shared memory location.

Initial state:

```plaintext
Main memory: balance = 100

Core A cache: balance = 100
Core B cache: balance = 100
```

Core A modifies the value:

```plaintext
Core A cache: balance = 80
Core B cache: balance = 100
```

Without a coherence mechanism, the processors could retain conflicting copies indefinitely.

Cache coherence coordinates access to shared cache lines so that writes and subsequent observations satisfy the architecture's coherence guarantees.

## **12.2 A simplified coherence model**

Conceptually, a coherence protocol must provide:

1. Appropriate permission to read or modify a cache line.
2. Communication of conflicting ownership.
3. Invalidation or updating of incompatible cached copies.
4. Access to the latest coherent data.
5. A consistent ordering of writes to a particular memory location.

There may temporarily be multiple copies of a read-only shared line. Coherence does not mean that every access requires obtaining a fresh copy from DRAM.

## **12.3 MESI protocol**

MESI is a classical four-state coherence protocol.

| State | Name      | Meaning                                                      |
| ----- | --------- | ------------------------------------------------------------ |
| M     | Modified  | Writable modified copy; lower-level memory copy may be stale |
| E     | Exclusive | Clean exclusive copy                                         |
| S     | Shared    | Clean copy potentially shared with other caches              |
| I     | Invalid   | No valid copy                                                |

### **Simplified state transitions**

| Current state | Event                                | Result                                            |
| ------------- | ------------------------------------ | ------------------------------------------------- |
| I             | Read miss with no sharers            | E, where the protocol can establish exclusivity   |
| I             | Read miss with sharers               | S                                                 |
| I             | Write miss                           | M after obtaining write permission                |
| E             | Local write                          | M                                                 |
| S             | Local write                          | M after invalidating incompatible sharers         |
| M             | Other core reads                     | Supplies or propagates current data; may become S |
| M/E/S         | Conflicting remote ownership request | May become I                                      |

Real implementations include additional transient states and protocol optimizations.

## **12.4 Interactive MESI demonstration**

### **MESI cache coherence simulator**

Initially no cached copies

No core has cached the line.

Previous1 / 6Next event

ResetIllustrative MESI sequence with a simplified backing-memory model. Real hardware may satisfy coherence actions through intermediate cache levels and additional protocol states.

## **12.5 MOESI protocol**

MOESI extends MESI with an additional Owned state.

| State | Meaning   |
| ----- | --------- |
| M     | Modified  |
| O     | Owned     |
| E     | Exclusive |
| S     | Shared    |
| I     | Invalid   |

The Owned state enables a modified line to be shared while one cache remains responsible for supplying the current data or ensuring eventual writeback.

A backing memory copy may remain stale while valid shared copies contain the current value.

Core A: Modified (M)Core A: Owned (O)Core B: Shared (S)Backing memory may bestaleCore B requests readResponsible for current dirtydata

AMD's architecture documentation describes MOESI as a five-state coherence protocol.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.amd.com\&sz=32)

docs.amd.com



## **12.6 Snooping versus directory coherence**

| Mechanism       | Description                                                            |
| --------------- | ---------------------------------------------------------------------- |
| Snooping        | Agents observe relevant coherence transactions                         |
| Directory-based | Directory information tracks sharing or ownership and directs requests |
| Hybrid          | Combines techniques                                                    |

Broadcast-style snooping may become expensive as processor and socket counts grow.

Directory structures can reduce unnecessary communication by targeting relevant agents.

Real multicore and multisocket implementations often use sophisticated interconnect and coherence mechanisms.

## **12.7 Cache coherence versus memory consistency**

These are distinct concepts.

| Concept            | Concern                                                                    |
| ------------------ | -------------------------------------------------------------------------- |
| Cache coherence    | Correct behavior of accesses to a particular shared memory location        |
| Memory consistency | Permitted ordering and visibility of operations across different locations |

Consider:

```plaintext
Core A:
    data = 42
    ready = true

Core B:
    if ready:
        read data
```

Coherence of `data` and `ready` individually does not by itself establish the required cross-location publication order in every programming and hardware memory model.

Software must use appropriate synchronization.

C# example:

```csharp
using System.Threading;

private int data;
private int ready;

public void Publish()
{
    data = 42;
    Volatile.Write(ref ready, 1);
}

public int Read()
{
    while (Volatile.Read(ref ready) == 0)
    {
        Thread.SpinWait(1);
    }

    return data;
}
```

This demonstrates release/acquire-style publication for a simple one-time event.

It is not a general-purpose concurrent data structure, and production waiting should typically avoid unlimited spinning.

## **12.8 Cache coherence is not transaction isolation**

In an enterprise bank, CPU coherence does not guarantee:

- Atomic debit and credit.
- Serializable database transactions.
- Distributed consistency.
- Durable accounting records.
- Idempotent transfer processing.

A coherent CPU cache can execute an application that still contains a race condition or an incorrect financial transaction.

Hardware correctness and business correctness exist at different abstraction levels.

# **13. False Sharing, True Sharing, NUMA and Reliability**

## **13.1 What is false sharing?**

False sharing occurs when independent variables are placed within the same coherence granule—commonly a cache line—and different cores repeatedly access them with conflicting writes.

Consider:

```csharp
long[] counters = new long[2];
```

Worker A increments `counters[0]`.

Worker B increments `counters[1]`.

Logically, these workers use different counters.

Physically, both counters may reside in the same cache line.

False sharing: adjacent counters

Separate cache lines

False sharing causes coherence traffic without actual sharing of the logical value. It is a well-established multicore performance problem.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.intel.com\&sz=32)

intel.com



## **13.2 True sharing**

True sharing occurs when different threads genuinely access the same logical data.

For example:

```csharp
Interlocked.Increment(ref globalTransactionCount);
```

Every worker modifies the same counter.

Padding cannot eliminate that fundamental sharing requirement.

Possible alternatives include:

- Thread-local counters.
- Per-partition counters.
- Batched updates.
- Periodic aggregation.

However, these alternatives can change the freshness or consistency of the aggregate value.

## **13.3 Mathematical false-sharing cost model**

Suppose a shared line undergoes \\(K\\) ownership transfers, with an additional effective cost \\(L_c\\) per transfer.

An approximate serialized overhead is:

\\[ T\_{\text{coherence}}\approx KL_c \\]

For:

\\[ K=10^6,\qquad L_c=50\text{ ns} \\]

\\[ T\_{\text{coherence}}\approx50\text{ ms} \\]

This assumes exposed, non-overlapping ownership costs.

The number of ownership transfers is not necessarily equal to the number of writes. Several writes may occur while one core retains ownership of the line.

## **13.4 NUMA — Non-Uniform Memory Access**

NUMA is a hardware organization where memory-access cost depends on the relationship between the executing processor and the memory location.

A two-node system might look like:

A core can access memory attached to another node, but may incur:

- Additional transport latency.
- Remote memory controller access.
- Interconnect traffic.
- Contention on remote-node resources.

## **13.5 Local versus remote memory access**

Illustrative values:

| Access type        | Latency |
| ------------------ | ------- |
| Local NUMA memory  | 80 ns   |
| Remote NUMA memory | 140 ns  |

Remote latency amplification:

\\[ \frac{140}{80}=1.75 \\]

If \\(r\\) is the fraction of relevant memory accesses that are remote:

\\[ \boxed{ E[T]=(1-r)T\_{\text{local}}+ rT\_{\text{remote}} } \\]

For 25% remote accesses:

\\[ E[T]=0.75(80)+0.25(140) \\]

\\[ \boxed{E[T]=95\text{ ns}} \\]

This is 18.75% higher than the modeled all-local average.

## **13.6 Interactive NUMA performance calculator**

### **NUMA locality and memory latency**

Local memory access

80 ns

Remote memory access

140 ns

Remote accesses

25%

Fully exposed memory accesses

100,000

Weighted access latency

# **95.0 ns**

Relative latency change

# **18.8%**

Modeled exposed memory time

## **9.500 ms**

Difference versus all-local placement

## **1.500 ms**

Assumes the specified accesses are not satisfied by nearer caches and their latency is fully exposed. Real execution may overlap accesses.

## **13.7 First-touch allocation**

Allocating a virtual memory range does not necessarily allocate all its physical pages immediately.

When a thread first writes to a newly allocated page, the operating system may allocate physical memory preferentially from that thread's local NUMA node.

Example:

```plaintext
Thread on node 0 initializes all pages.
Threads on node 1 later process half of those pages.
```

Many accesses by node-1 workers may then be remote.

A better design, where appropriate:

```plaintext
Node 0 worker initializes its own partition.
Node 1 worker initializes its own partition.
Each worker processes its local partition.
```

Linux normally prefers local allocation under its default memory policy, but allocation can be affected by memory pressure, explicit policies and migration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.kernel.org\&sz=32)

The Linux Kernel documentation



## **13.8 CPU affinity versus memory affinity**

| Mechanism       | Controls                                            |
| --------------- | --------------------------------------------------- |
| CPU affinity    | Where threads may execute                           |
| Memory affinity | Preferred or permitted physical memory placement    |
| NUMA binding    | Association of workload and selected NUMA resources |
| Interleaving    | Distribution of physical pages across nodes         |

CPU pinning alone does not guarantee local memory access.

If pages were first allocated elsewhere, pinning a worker can actually increase its remote access fraction.

## **13.9 NUMA imbalance**

A server may have sufficient total free memory while one particular NUMA node is heavily utilized.

Consequences can include:

- Remote allocations.
- Increased remote bandwidth.
- Local memory pressure.
- Uneven CPU utilization.
- Variable request latency.
- Reduced multicore scaling.

For large database systems, per-node buffer pools and resource placement may be important optimization dimensions.

## **13.10 Reliability and security considerations**

Memory and cache systems also affect reliability and security.

Important considerations include:

- ECC and memory error reporting.
- Hardware memory failures.
- Excessive allocation and memory exhaustion.
- Noisy-neighbor cache or memory bandwidth contention.
- Timing side channels.
- Microarchitectural effects of speculative execution.

Production optimizations should preserve security configuration and financial correctness. Do not disable memory protection or security mitigations merely to obtain favorable benchmark results.

# **14. Hardware Performance Counters and Memory Performance Investigation**

## **14.1 Memory-related performance metrics**

To diagnose memory behavior, distinguish operating-system metrics from hardware performance counters.

| Metric                   | Measurement domain                 | Purpose                                               |
| ------------------------ | ---------------------------------- | ----------------------------------------------------- |
| RSS                      | Operating system                   | Resident process memory                               |
| Working set              | Operating system / workload        | Actively used memory                                  |
| Page faults              | Operating system / hardware events | Address-translation and page availability behavior    |
| Allocation rate          | Runtime                            | Volume of newly allocated memory                      |
| Cache references         | CPU PMU                            | Selected cache-related events                         |
| Cache misses             | CPU PMU                            | Selected cache miss events                            |
| L1 data-cache misses     | CPU PMU                            | Near-core data locality                               |
| Last-level cache misses  | CPU PMU                            | Potential expensive memory accesses                   |
| Memory bandwidth         | Memory controller / uncore         | Data traffic                                          |
| Remote NUMA accesses     | Platform-specific counters         | Memory placement effectiveness                        |
| Cache-to-cache transfers | Coherence-related counters         | Sharing and ownership behavior                        |
| Backend stalls           | CPU PMU                            | Execution delays, potentially including memory stalls |

Generic hardware-counter names do not necessarily have identical semantics across all processor families.

## **14.2 Useful derived measurements**

### **Cache miss rate**

\\[ MR=\frac{M}{R} \\]

### **Misses per thousand instructions**

\\[ MPKI=1000\frac{M}{I} \\]

### **Memory bandwidth**

\\[ BW=\frac{\text{Transferred bytes}}{\text{Elapsed time}} \\]

### **CPU memory stall fraction**

If a suitable non-overlapping stall counter is available:

\\[ F\_{\text{stall}}=\frac{C\_{\text{memory stall}}}{C\_{\text{total}}} \\]

Be careful: different hardware events may overlap and use different counting domains. Not every stall counter can be added together.

## **14.3 Linux performance investigation**

On an appropriately configured Linux system:

```bash
perf stat \
  -e cycles,instructions,cache-references,cache-misses \
  ./memory_benchmark
```

Investigate available platform events:

```bash
perf list
```

Investigate cache-to-cache behavior where supported:

```bash
perf c2c record -- ./false_sharing
perf c2c report
```

Such analysis can help identify frequently transferred cache lines and potential false-sharing patterns.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://cdrdv2-public.intel.com\&sz=32)

cdrdv2-public.intel.com



For NUMA:

```bash
numactl --hardware
numastat
numastat -p <PID>
```

For CPU cache topology:

```bash
lscpu -C
```

Or inspect available Linux sysfs cache information:

```bash
ls /sys/devices/system/cpu/cpu0/cache/
```

For process memory:

```bash
cat /proc/<PID>/smaps_rollup
```

## **14.4 Actual execution environment investigation**

I inspected the execution environment used for this lesson.

| Property                         | Actual observation |
| -------------------------------- | ------------------ |
| CPU model reported               | AMD EPYC 9V74      |
| Architecture                     | x86-64             |
| Python                           | 3.12.16            |
| GCC                              | 14.2.0             |
| Allowed logical processors       | 0–8                |
| Allowed memory-node list         | 0                  |
| Reported CLFLUSH line size       | 64 bytes           |
| Verified physical cache topology | Unavailable        |
| `numactl`                        | Not installed      |
| `perf`                           | Not installed      |
| .NET SDK                         | Not installed      |
| Virtualization indicator         | Present            |

I also compiled a native probe attempting to open a hardware cache-miss counter through Linux `perf_event_open`.

Actual result:

```plaintext
cache-miss counter: No such file or directory (2)
```

Therefore:

- Hardware cache-miss counts could not be collected.
- Exact cache capacities could not be independently verified.
- Local-versus-remote NUMA benchmarks could not be performed.
- The available logical CPU IDs do not establish physical-core or SMT placement.

The following native timing experiments are actual measurements. Cache-level interpretations are reasoned explanations, not directly measured cache-hit classifications.

# **15. Standalone Implementations and Controlled Memory Experiments**

## **15.1 Python — set-associative cache simulator**

The following standalone simulator implements:

- Configurable cache capacity.
- Configurable cache-line size.
- Configurable associativity.
- Modulo-based set mapping.
- LRU replacement.
- Hit and miss recording.

```python
class Cache:
    def __init__(
        self,
        capacity: int,
        line_size: int,
        ways: int
    ):
        if min(capacity, line_size, ways) <= 0:
            raise ValueError("Invalid cache geometry")

        if capacity % (line_size * ways) != 0:
            raise ValueError("Invalid number of sets")

        self.line_size = line_size
        self.ways = ways

        self.set_count = (
            capacity // (line_size * ways)
        )

        if self.set_count == 0:
            raise ValueError("Cache has no sets")

        self.sets = [
            [] for _ in range(self.set_count)
        ]

        self.hits = 0
        self.misses = 0

    def access(self, address: int) -> bool:
        if address < 0:
            raise ValueError("Negative address")

        block = address // self.line_size

        set_index = block % self.set_count

        entries = self.sets[set_index]

        if block in entries:
            # Move the most recently used block
            # to the end of the LRU list.
            entries.remove(block)
            entries.append(block)

            self.hits += 1
            return True

        self.misses += 1

        if len(entries) == self.ways:
            entries.pop(0)

        entries.append(block)

        return False

    @property
    def access_count(self):
        return self.hits + self.misses

    @property
    def hit_rate(self):
        if self.access_count == 0:
            return 0.0

        return self.hits / self.access_count


def experiment(name, addresses):
    for ways in [1, 2, 4]:
        cache = Cache(
            capacity=256,
            line_size=64,
            ways=ways
        )

        for address in addresses:
            cache.access(address)

        print(
            name,
            f"ways={ways}",
            f"hits={cache.hits}",
            f"misses={cache.misses}",
            f"hit_rate={cache.hit_rate:.2%}"
        )


experiment(
    "sequential",
    list(range(0, 512, 8)) * 4
)

experiment(
    "conflict",
    [0, 256] * 16
)

experiment(
    "capacity",
    list(range(0, 512, 64)) * 4
)
```

### **Actual executed simulation results**

I executed the equivalent simulation and verified deterministic cache access assertions.

| Workload           | Associativity | Hits | Misses | Hit rate |
| ------------------ | ------------- | ---- | ------ | -------- |
| Sequential         | 1             | 224  | 32     | 87.50%   |
| Sequential         | 2             | 224  | 32     | 87.50%   |
| Sequential         | 4             | 224  | 32     | 87.50%   |
| Conflicting blocks | 1             | 0    | 32     | 0%       |
| Conflicting blocks | 2             | 30   | 2      | 93.75%   |
| Conflicting blocks | 4             | 30   | 2      | 93.75%   |
| Capacity pressure  | 1             | 0    | 32     | 0%       |
| Capacity pressure  | 2             | 0    | 32     | 0%       |
| Capacity pressure  | 4             | 0    | 32     | 0%       |

Direct mapped

Two-way

Fully associative

0%25%50%75%100%SequentialConflictCapacity pressure

Important observations:

- Associativity resolved the specific mapping conflict.
- Higher associativity did not resolve insufficient capacity.
- Spatial locality produced multiple hits after fetching each line.

These results are deterministic simulations of a simplified cache, not physical CPU cache measurements.

## **15.2 C# — row-major versus column-major traversal**

Create a standalone console application:

```bash
dotnet new console -n MemoryLocalityLab
cd MemoryLocalityLab
```

Replace `Program.cs`:

```csharp
using System;
using System.Diagnostics;

const int Rows = 4096;
const int Columns = 4096;

var matrix = new long[Rows * Columns];

for (int i = 0; i < matrix.Length; i++)
{
    matrix[i] = i % 1000;
}

long RowMajor()
{
    long sum = 0;

    for (int row = 0; row < Rows; row++)
    {
        int offset = row * Columns;

        for (int col = 0; col < Columns; col++)
        {
            sum += matrix[offset + col];
        }
    }

    return sum;
}

long ColumnTraversal()
{
    long sum = 0;

    for (int col = 0; col < Columns; col++)
    {
        for (int row = 0; row < Rows; row++)
        {
            sum += matrix[row * Columns + col];
        }
    }

    return sum;
}

long expected = RowMajor();

if (ColumnTraversal() != expected)
    throw new Exception("Result mismatch");

double Measure(Func<long> operation)
{
    var samples = new double[7];

    for (int i = 0; i < samples.Length; i++)
    {
        long start = Stopwatch.GetTimestamp();

        long result = operation();

        samples[i] = Stopwatch
            .GetElapsedTime(start)
            .TotalMilliseconds;

        if (result != expected)
            throw new Exception("Incorrect result");
    }

    Array.Sort(samples);

    return samples[samples.Length / 2];
}

double rowMs = Measure(RowMajor);
double columnMs = Measure(ColumnTraversal);

Console.WriteLine($"Row scan: {rowMs:F3} ms");
Console.WriteLine($"Column scan: {columnMs:F3} ms");
Console.WriteLine(
    $"Relative slowdown: {columnMs / rowMs:F2}x");
```

Memory consumed by the data array, excluding object overhead:

\\[ 4096^2(8)=134217728\text{ bytes}=128\text{ MiB} \\]

Row traversal has an eight-byte stride.

Column traversal has a stride of:

\\[ 4096(8)=32768\text{ bytes}=32\text{ KiB} \\]

The same values are added in both versions, but the access pattern differs.

This program is supplied for local execution. It was not run in the current environment.

## **15.3 Native experiment — sequential versus randomized pointer chasing**

To measure exposed memory access latency more directly, I constructed a native C benchmark.

Instead of performing independent random array reads, the benchmark follows a chain in which each loaded index identifies the next location.

```c
__attribute__((noinline))
uint32_t chase(
    const uint32_t *next,
    size_t steps)
{
    uint32_t index = 0;

    for (size_t i = 0; i < steps; i++)
    {
        index = next[index];
    }

    return index;
}
```

A sequential chain looks like:

```plaintext
0 → 1 → 2 → 3 → 4 → ...
```

A randomized single-cycle chain might look like:

```plaintext
0 → 7082 → 17 → 920 → 31 → ...
```

Both have the same number of dependent loads.

The difference is locality.

### **Actual experiment configuration**

| Parameter                 | Value                                         |
| ------------------------- | --------------------------------------------- |
| Implementation            | Native C                                      |
| Compiler                  | GCC 14.2.0, `-O3`                             |
| Element size              | 4 bytes                                       |
| Working sets              | 4 KiB through 64 MiB                          |
| Access pattern            | Sequential or pseudorandom single-cycle chain |
| Dependent loads per trial | 4,000,000                                     |
| Trials per configuration  | 3                                             |
| Reported statistic        | Median nanoseconds per step                   |
| Warm-up                   | A traversal before measured trials            |

The working-set sweep multiplies capacity by four at each step.

### **Actual measured results**

| Working set | Sequential chain | Randomized chain |
| ----------- | ---------------- | ---------------- |
| 4 KiB       | 1.396 ns         | 1.396 ns         |
| 16 KiB      | 1.393 ns         | 1.404 ns         |
| 64 KiB      | 1.459 ns         | 2.868 ns         |
| 256 KiB     | 1.448 ns         | 4.071 ns         |
| 1 MiB       | 1.471 ns         | 8.035 ns         |
| 4 MiB       | 1.437 ns         | 14.789 ns        |
| 16 MiB      | 1.428 ns         | 23.405 ns        |
| 64 MiB      | 1.413 ns         | 112.795 ns       |

Sequential dependent loadsRandomized dependent loads

0 ns35 ns70 ns105 ns140 ns4 KiB16 KiB64 KiB256 KiB1 MiB4 MiB16 MiB64 MiB

64 MiB sequential chain

# **1.413 ns**

Median time per step

64 MiB randomized chain

# **112.795 ns**

Approximately 79.8× slower

### **Engineering interpretation**

For small working sets, both patterns perform similarly.

As working-set size grows, randomized dependent accesses become substantially slower.

This behavior is consistent with:

- Reduced cache residency.
- Inability to efficiently prefetch unpredictable future addresses.
- Dependent-load latency.
- Address-translation overhead for larger working sets.
- Access to slower levels of the memory hierarchy.

However, we cannot identify exact L1, L2 or L3 capacity boundaries from these measurements alone.

The sequential timings also must not be interpreted as direct DRAM latency. Spatial reuse and prefetching can make sequential traversal much faster than an isolated random DRAM load.

## **15.4 Reproducible pointer-chasing benchmark**

The following standalone C program reproduces the essential experiment.

```c
#define _POSIX_C_SOURCE 200809L

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>

static volatile uint64_t sink;
static uint32_t rng = 42;

static uint32_t random_u32(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;

    return rng;
}

static double now(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return t.tv_sec + t.tv_nsec * 1e-9;
}

__attribute__((noinline))
static uint32_t chase(
    const uint32_t *next,
    size_t steps)
{
    uint32_t index = 0;

    for (size_t i = 0; i < steps; i++)
        index = next[index];

    return index;
}

int main(void)
{
    const size_t steps = 4000000;

    for (
        size_t bytes = 4096;
        bytes <= 64 * 1024 * 1024;
        bytes *= 4)
    {
        size_t n = bytes / sizeof(uint32_t);

        uint32_t *next = malloc(bytes);
        uint32_t *order = malloc(bytes);

        assert(next && order);

        for (size_t i = 0; i < n; i++)
            order[i] = (uint32_t)i;

        // Shuffle before measurement.
        for (size_t i = n - 1; i > 0; i--)
        {
            size_t j = random_u32() % (i + 1);

            uint32_t temp = order[i];
            order[i] = order[j];
            order[j] = temp;
        }

        // Build a single cycle visiting every element.
        for (size_t i = 0; i < n; i++)
        {
            next[order[i]] = order[(i + 1) % n];
        }

        assert(chase(next, n) == 0);

        for (int mode = 0; mode < 2; mode++)
        {
            if (mode == 1)
            {
                for (size_t i = 0; i < n; i++)
                    next[i] = (i + 1) % n;
            }

            sink ^= chase(next, n);

            for (int trial = 0; trial < 3; trial++)
            {
                double start = now();

                sink ^= chase(next, steps);

                double elapsed = now() - start;

                printf(
                    "%zu bytes, %s, %.3f ns/access\n",
                    bytes,
                    mode ? "sequential" : "random",
                    elapsed * 1e9 / steps
                );
            }
        }

        free(next);
        free(order);
    }

    printf("Checksum: %llu\n",
           (unsigned long long)sink);

    return 0;
}
```

Compile and execute:

```bash
gcc -O3 pointer_chase.c -o pointer_chase
./pointer_chase
```

The volatile checksum prevents the result from simply being discarded. Randomization and initialization occur outside the timed interval.

## **15.5 Native experiment — cache-line stride**

The next experiment reads a 64 MiB array of 8-byte integers.

```c
__attribute__((noinline))
uint64_t scan(
    const uint64_t *values,
    size_t count,
    size_t stride)
{
    uint64_t sum = 0;

    for (size_t i = 0; i < count; i += stride)
    {
        sum += values[i];
    }

    return sum;
}
```

We change the stride from one element to 64 elements.

### **Measurement definition**

Useful application-level read bandwidth:

\\[ BW\_{\text{useful}}= \frac{\text{Selected elements}\times8} {\text{Elapsed time}} \\]

This is not a direct measurement of DRAM bus traffic.

The CPU can fetch an entire line even when only one element is selected.

### **Actual measured results**

Three trials were executed per configuration, with repeated scans in each trial.

| Byte stride | Median ns per selected element | Useful read bandwidth |
| ----------- | ------------------------------ | --------------------- |
| 8 B         | 0.212 ns                       | 37.813 GB/s           |
| 16 B        | 0.418 ns                       | 19.126 GB/s           |
| 32 B        | 0.808 ns                       | 9.903 GB/s            |
| 64 B        | 1.577 ns                       | 5.071 GB/s            |
| 128 B       | 6.336 ns                       | 1.263 GB/s            |
| 256 B       | 6.592 ns                       | 1.214 GB/s            |
| 512 B       | 6.674 ns                       | 1.199 GB/s            |

0 GB/s15 GB/s30 GB/s45 GB/s8 B16 B32 B64 B128 B256 B512 B

0 ns2 ns4 ns6 ns8 ns8 B16 B32 B64 B128 B256 B512 B

The contiguous scan achieved approximately:

\\[ \frac{37.813}{1.199}\approx31.54 \\]

times the useful element bandwidth of the 512-byte-stride scan.

This is an observed application-level throughput difference.

It does not mean the underlying memory bus delivered 31.54 times more bytes.

Additionally, the 0.212 ns per selected element is an aggregate throughput measurement across overlapping operations, not the individual latency of a DRAM load. Compiler optimization and vectorization may contribute.

## **15.6 Native experiment — false sharing**

I implemented a two-thread experiment using C11 atomic counters.

The critical update operation was:

```c
atomic_fetch_add_explicit(
    &counters[index],
    1,
    memory_order_relaxed
);
```

The array was aligned to a 128-byte boundary.

The two configurations were:

```c
// Adjacent counters: eight bytes apart.
index_a = 0;
index_b = 1;

// Separated counters: 128 bytes apart.
index_a = 0;
index_b = 16;
```

Each worker performed three million increments.

The workers were pinned to distinct available logical CPU IDs, 0 and 1. Both affinity calls returned success.

A synchronization barrier coordinated their start.

All final counter values were checked.

### **Actual executed results**

| Trial      | Adjacent counters | Separated counters |
| ---------- | ----------------- | ------------------ |
| 1          | 22.579 ms         | 6.166 ms           |
| 2          | 21.066 ms         | 6.121 ms           |
| 3          | 24.840 ms         | 6.217 ms           |
| 4          | 26.217 ms         | 6.146 ms           |
| 5          | 27.232 ms         | 6.126 ms           |
| **Median** | **24.840 ms**     | **6.146 ms**       |

0 ms7 ms14 ms21 ms28 msAdjacent countersSeparated counters

Measured speedup from separating counters:

\\[ \frac{24.840}{6.146}\approx4.04 \\]

The separated-counter workload completed approximately four times faster in this experiment.

The result is consistent with removal of coherence-line contention.

Actual ownership transfer counts could not be measured, and the physical-core relationship of the selected logical CPUs was not independently confirmed.

### **Standalone Linux C demonstration**

```c
#define _GNU_SOURCE

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <assert.h>
#include <sched.h>

static _Alignas(128)
    _Atomic uint64_t counters[32];

static pthread_barrier_t barrier;

typedef struct
{
    int cpu;
    int index;
    unsigned iterations;
    int pin_error;
} WorkerArgs;

static double now(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return t.tv_sec + t.tv_nsec * 1e-9;
}

static void *worker(void *input)
{
    WorkerArgs *args = input;

    cpu_set_t cpus;

    CPU_ZERO(&cpus);
    CPU_SET(args->cpu, &cpus);

    args->pin_error = pthread_setaffinity_np(
        pthread_self(),
        sizeof(cpus),
        &cpus
    );

    pthread_barrier_wait(&barrier);

    for (unsigned i = 0;
         i < args->iterations;
         i++)
    {
        atomic_fetch_add_explicit(
            &counters[args->index],
            1,
            memory_order_relaxed
        );
    }

    return NULL;
}

static double run(
    int cpu_a,
    int cpu_b,
    int separated)
{
    int second_index = separated ? 16 : 1;

    atomic_store(&counters[0], 0);
    atomic_store(&counters[second_index], 0);

    pthread_barrier_init(&barrier, NULL, 3);

    WorkerArgs a = {
        cpu_a, 0, 3000000, 0
    };

    WorkerArgs b = {
        cpu_b, second_index, 3000000, 0
    };

    pthread_t t1, t2;

    assert(pthread_create(
        &t1, NULL, worker, &a
    ) == 0);

    assert(pthread_create(
        &t2, NULL, worker, &b
    ) == 0);

    double start = now();

    pthread_barrier_wait(&barrier);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    double elapsed = now() - start;

    assert(atomic_load(&counters[0])
           == 3000000);

    assert(atomic_load(&counters[second_index])
           == 3000000);

    printf("Affinity results: %d, %d\n",
           a.pin_error, b.pin_error);

    pthread_barrier_destroy(&barrier);

    return elapsed * 1000;
}

int main(void)
{
    cpu_set_t available;

    assert(sched_getaffinity(
        0, sizeof(available), &available
    ) == 0);

    int cpus[2];
    int found = 0;

    for (int cpu = 0;
         cpu < CPU_SETSIZE && found < 2;
         cpu++)
    {
        if (CPU_ISSET(cpu, &available))
            cpus[found++] = cpu;
    }

    assert(found == 2);

    for (int trial = 0; trial < 5; trial++)
    {
        // Alternate order to reduce systematic bias.
        for (int i = 0; i < 2; i++)
        {
            int separated = (trial + i) % 2;

            double ms = run(
                cpus[0], cpus[1], separated
            );

            printf("%s: %.3f ms\n",
                   separated ? "Separate" : "Adjacent",
                   ms);
        }
    }

    return 0;
}
```

Run:

```bash
gcc -O3 -pthread false_sharing.c -o false_sharing
./false_sharing
```

This is a performance experiment on synthetic counters. It does not replace the synchronization required for real shared financial balances.

## **15.7 C# — reducing false sharing through local accumulation**

Instead of repeatedly updating a shared counter:

```csharp
Parallel.For(0, count, i =>
{
    Interlocked.Add(
        ref total,
        amounts[i]
    );
});
```

Use thread-local accumulation where the required business semantics allow it:

```csharp
using System;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;

long[] amounts = Enumerable
    .Range(0, 1_000_000)
    .Select(i => (long)(i % 1000))
    .ToArray();

long total = 0;

Parallel.For<long>(
    0,
    amounts.Length,
    () => 0L,
    (i, _, local) =>
    {
        return checked(local + amounts[i]);
    },
    local =>
    {
        Interlocked.Add(ref total, local);
    }
);

long expected = amounts.Sum();

if (total != expected)
    throw new Exception("Incorrect total");

Console.WriteLine(total);
```

This transforms many shared updates into a relatively small number of aggregated updates.

It primarily reduces true sharing of the aggregate counter. Per-worker memory separation may additionally reduce false sharing.

For the supplied bounded amounts, the aggregate is safe within `long`. General financial code must enforce its own aggregation and overflow semantics.

# **16. Complete Enterprise Banking Memory Performance Case Study**

## **16.1 Banking architecture**

Continue the architecture developed throughout Lessons 001–021.

Banking ClientsAPI GatewayLoad BalancerApplication InstancesProcess-local accountmetadata cacheDistributed cacheValidation and businessprocessingPrimary Banking DatabaseDatabase Buffer PoolPersistent StorageFinancial JournalAnalytical ProcessingTransactional OutboxMessage BrokerCPU caches and memoryresources

There are multiple distinct cache layers:

| Layer                       | Example cache unit                          |
| --------------------------- | ------------------------------------------- |
| CPU L1/L2/L3                | Hardware cache line                         |
| Operating system page cache | Memory pages                                |
| Application cache           | Account metadata objects                    |
| Distributed cache           | Serialized account or reference information |
| Database buffer pool        | Database pages                              |

These layers have different ownership, consistency guarantees, latencies and purposes.

Do not confuse a Redis cache hit rate with a CPU hardware-cache hit rate.

## **16.2 Reference workload**

We retain the Phase 02 and Lesson 021 workload assumptions.

| Operation       | Arrival rate | Mean CPU demand | Mean response time |
| --------------- | ------------ | --------------- | ------------------ |
| Balance inquiry | 1,400 RPS    | 2 ms            | 20 ms              |
| Transfer        | 400 RPS      | 8 ms            | 100 ms             |
| Statement       | 200 RPS      | 12 ms           | 200 ms             |

Total:

\\[ X=2000\text{ RPS} \\]

Weighted CPU demand:

\\[ D=4.2\text{ ms/request} \\]

Weighted response time:

\\[ R=54\text{ ms} \\]

Mean in-flight requests:

\\[ L=2000(0.054)=108 \\]

These values remain illustrative design inputs.

## **16.3 Account metadata cache memory estimation**

Suppose the application caches two million account metadata records.

Assumptions:

- 256 bytes logical metadata per record.
- A 1.5× factor for managed objects, keys, collection metadata, allocation overhead and other representation costs.

Logical payload:

\\[ V\_{\text{payload}}= 2000000(256) \\]

\\[ =512000000\text{ bytes} \\]

Estimated resident representation:

\\[ V\_{\text{cache}}=512000000(1.5) \\]

\\[ =768000000\text{ bytes} \\]

\\[ \boxed{V\_{\text{cache}}\approx0.715\text{ GiB}} \\]

If replicated independently across three application instances:

\\[ V\_{\text{fleet}}\approx2.146\text{ GiB} \\]

The amplification is intentional for local lookup performance but consumes memory on every application replica.

The chosen 1.5× factor is only a sizing assumption. Measure actual .NET object and collection overhead with representative keys, values and runtime settings.

## **16.4 In-flight transaction objects**

Assume each active request retains 64 KiB of temporary memory across its lifetime.

Using Little's Law:

\\[ M\_{\text{in-flight}}=L\times M\_{\text{request}} \\]

Normal operation:

\\[ M=108(64\text{ KiB}) \\]

\\[ \boxed{M=6.75\text{ MiB}} \\]

At 2,000 RPS with mean latency increasing to two seconds:

\\[ L=2000(2)=4000 \\]

\\[ M=4000(64\text{ KiB}) \\]

\\[ \boxed{M=250\text{ MiB}} \\]

| Mean latency | In-flight requests | Estimated retained request memory |
| ------------ | ------------------ | --------------------------------- |
| 54 ms        | 108                | 6.75 MiB                          |
| 300 ms       | 600                | 37.5 MiB                          |
| 1 second     | 2,000              | 125 MiB                           |
| 2 seconds    | 4,000              | 250 MiB                           |
| 5 seconds    | 10,000             | 625 MiB                           |

This model assumes stable averages. During unbounded overload, queue size and memory usage may continue to grow.

Memory pressure can therefore emerge from latency degradation, even when per-request allocation remains unchanged.

## **16.5 Application instance memory budget**

Suppose each instance is provisioned with 8 GiB of memory.

Illustrative steady-state budget:

| Component                                        | Estimated memory per instance |
| ------------------------------------------------ | ----------------------------- |
| Runtime, application and fixed working state     | 2.00 GiB                      |
| Account metadata cache                           | 0.715 GiB                     |
| Other collections, queues and buffers            | 1.00 GiB                      |
| Mean in-flight request state, evenly distributed | Approximately 0.0022 GiB      |
| **Estimated total**                              | **3.717 GiB**                 |

At a 70% planning target:

\\[ M\_{\text{target}}=8(0.7)=5.6\text{ GiB} \\]

Estimated remaining memory before the planning threshold:

\\[ 5.6-3.717=1.883\text{ GiB} \\]

The remaining space can accommodate variability, fragmentation, GC-related fluctuations and additional legitimate workload growth.

Under N−1 operation, local metadata copies may remain the same size, while request-dependent occupancy increases on surviving instances.

## **16.6 Interactive banking cache and request memory planner**

### **Banking application memory capacity planner**

Cached account records per instance

2.0 million

Logical bytes per record

256 B

Representation amplification

1.5×

Offered workload

2000 RPS

Mean response time

54 ms

Retained memory per request

64 KiB

Available application instances

3 instances2 instances1 instance

Cache footprint per instance

## **0.715 GiB**

Mean in-flight requests

## **108**

Fleet request memory

## **6.75 MiB**

Total estimated memory per instance

# **3.72 GiB**

0 GiB70% planning target8 GiB

Includes 3 GiB of assumed fixed and miscellaneous memory per instance. Assumes balanced requests and a stable workload.

## **16.7 JSON serialization and allocation costs**

A traditional request pipeline may involve:

```plaintext
Network bytes
    ↓
Decoded string
    ↓
JSON syntax representation
    ↓
DTO objects
    ↓
Domain objects
    ↓
Response objects
    ↓
Serialized response
```

Each stage may allocate or copy data.

Potential optimization approaches:

| Technique                      | Main advantage                        |
| ------------------------------ | ------------------------------------- |
| UTF-8 byte-oriented parsing    | Reduce unnecessary text conversion    |
| Source-generated serialization | Reduce selected runtime metadata work |
| Streaming serialization        | Reduce large temporary buffers        |
| `Span<T>` / `ReadOnlySpan<T>`  | Process slices without certain copies |
| Array pooling                  | Reuse selected buffers                |
| Bounded response sizes         | Prevent excessive allocations         |

Trade-offs include:

- Buffer ownership complexity.
- Retained pool memory.
- More complicated lifetimes.
- Potential exposure of sensitive data if reused buffers are mishandled.
- Correct disposal and exception handling requirements.

Memory pooling is not automatically beneficial for every allocation pattern.

## **16.8 Database buffer pool capacity**

Suppose a banking database server has 128 GiB RAM.

An illustrative memory allocation:

| Component                                    | Budget      |
| -------------------------------------------- | ----------- |
| Database buffer pool                         | 80 GiB      |
| Query workspaces and database runtime state  | 16 GiB      |
| Operating system and other processes         | 8 GiB       |
| Replication and connection-related resources | 8 GiB       |
| Reserved headroom                            | 16 GiB      |
| **Total**                                    | **128 GiB** |

Assuming an 8 KiB database-page representation:

\\[ N\_{\text{pages}}= \frac{80\times1024^3}{8192} \\]

\\[ \boxed{N\_{\text{pages}}=10485760} \\]

This is the theoretical number of page-sized data slots before accounting for engine-specific overhead and reserved space.

## **16.9 Database cache-hit sensitivity**

Suppose the database workload performs 50,000 logical page accesses per second.

Under a simple one-miss-to-one-read model:

\\[ IOPS\_{\text{read}}= X\_{\text{logical}}(1-h) \\]

| Buffer pool hit rate | Estimated physical read demand |
| -------------------- | ------------------------------ |
| 99.9%                | 50 IOPS                        |
| 99%                  | 500 IOPS                       |
| 98%                  | 1,000 IOPS                     |
| 95%                  | 2,500 IOPS                     |
| 90%                  | 5,000 IOPS                     |

A decrease from 99% to 98% hit rate doubles modeled physical read demand.

Actual database physical I/O also depends on prefetching, page clustering, operating-system caching, writes and engine behavior.

This is a separate illustrative read-demand model. It must not be added blindly to our previous total IOPS assumptions because some of that I/O may already be included.

## **16.10 Financial journal processing — actual data-layout experiment**

I implemented a native benchmark comparing:

### **Row-oriented journal records**

```c
typedef struct
{
    uint64_t id;
    uint64_t amount;
    uint64_t metadata[6];
} JournalRecord;
```

Structure size on the tested platform was modeled as 64 bytes, with eight 8-byte members.

### **Column-oriented amounts**

```c
uint64_t amounts[1000000];
```

Both kernels calculated the same sum of one million synthetic amounts.

The measured workload did not write, persist or reconcile actual banking transactions.

### **Actual benchmark results**

- Seven trials for each representation.
- Ten repeated scans per trial.
- GCC optimization enabled.
- Array construction excluded from measurement.
- Result equivalence assertion passed.

| Representation      | Data footprint being traversed | Median time per scan |
| ------------------- | ------------------------------ | -------------------- |
| Array of structures | 64 MB record array             | 1.569 ms             |
| Structure of arrays | 8 MB amount array              | 0.171 ms             |

0 ms0.45 ms0.9 ms1.35 ms1.8 msArray of structuresStructure of arrays

Measured speedup:

\\[ \frac{1.569}{0.171}\approx9.18 \\]

The compact representation was substantially faster.

Potential contributing factors include:

- Reduced relevant working-set size.
- Better cache residency.
- Increased spatial locality.
- Higher vectorization potential.
- Reduced memory traffic.

Because the arrays have different sizes and the compiler was allowed to optimize them, this experiment does not isolate any one mechanism.

It demonstrates why column-oriented processing can be valuable when calculations require only a subset of fields.

## **16.11 Combined CPU and memory bandwidth capacity**

Suppose memory traffic per banking request is:

| Request class | Estimated DRAM traffic |
| ------------- | ---------------------- |
| Balance       | 4 KiB                  |
| Transfer      | 64 KiB                 |
| Statement     | 256 KiB                |

These are illustrative traffic assumptions, not payload sizes or allocation measurements.

Weighted traffic:

\\[ B\_{\text{request}} = 0.7(4)+0.2(64)+0.1(256) \\]

\\[ \boxed{B\_{\text{request}}=41.2\text{ KiB}} \\]

At 2,000 RPS:

\\[ BW=2000(41.2)\text{ KiB/s} \\]

\\[ \boxed{BW\approx80.47\text{ MiB/s}} \\]

If the tier has an aggregate sustainable memory-bandwidth budget of 20 GB/s:

\\[ X\_{\max,\text{bandwidth}} = \frac{20\times10^9}{41.2\times1024} \\]

\\[ \boxed{X\_{\max,\text{bandwidth}}\approx474{,}060\text{ RPS}} \\]

This simple model indicates that aggregate memory bandwidth is unlikely to be the initial bottleneck for the assumed normal API workload.

However, it does not rule out:

- Dependent random-memory latency.
- Localized NUMA saturation.
- L3 capacity contention.
- Memory traffic from other workloads.
- Larger-than-assumed statement generation.
- GC and allocation overhead.

Memory latency and memory bandwidth must be analyzed separately.

## **16.12 Large analytical workload impact**

Suppose a statement-generation workload requires scanning 8 MiB of journal data per request.

At 200 statement requests per second:

\\[ BW\_{\text{statement}} = 200(8\text{ MiB}) \\]

\\[ \boxed{BW\_{\text{statement}}=1600\text{ MiB/s}} \\]

Only the statement class now produces a much greater memory-traffic demand than the original entire API workload model.

Background analytical processing can also:

- Displace hot cache contents.
- Increase DRAM traffic.
- Interfere with latency-sensitive transactions.
- Increase garbage collection pressure.

This is an architectural reason to consider resource isolation between OLTP and analytical workloads.

## **16.13 CPU demand change caused by memory locality**

Suppose a transfer performs 50,000 dependent memory accesses with exposed latency.

An initial design averages 15 ns per such access.

\\[ T\_{\text{memory}}=50000(15\text{ ns})=0.75\text{ ms} \\]

After restructuring the data layout, the corresponding exposed average becomes 8 ns:

\\[ T'\_{\text{memory}}=50000(8\text{ ns})=0.4\text{ ms} \\]

Saving:

\\[ \Delta D=0.35\text{ ms} \\]

Assuming this difference directly reduces previously measured CPU service demand:

\\[ D_T'=8-0.35=7.65\text{ ms} \\]

New weighted application CPU demand:

\\[ D'=0.7(2)+0.2(7.65)+0.1(12) \\]

\\[ \boxed{D'=4.13\text{ ms/request}} \\]

Comparison:

| Metric                                        | Baseline  | Optimized model |
| --------------------------------------------- | --------- | --------------- |
| Transfer CPU demand                           | 8 ms      | 7.65 ms         |
| Weighted CPU demand                           | 4.2 ms    | 4.13 ms         |
| Application CPU utilization at 2,000 RPS      | 35%       | 34.42%          |
| CPU theoretical capacity, 24 equivalent cores | 5,714 RPS | 5,811 RPS       |

This is a model of possible benefit, not an optimization measured against an actual bank API.

## **16.14 NUMA-aware banking deployment**

Suppose a large database server has two NUMA nodes, each with local memory and processing capacity.

Possible design decisions:

- Distribute database workers across nodes.
- Allow worker-owned memory to be initialized locally.
- Avoid unnecessarily migrating heavily active workers.
- Partition suitable in-memory structures.
- Monitor remote accesses and memory imbalance.
- Benchmark before applying restrictive affinity.

A potential deployment design:

Incoming banking requestsWorkload partitioningWorkers near NUMA node 0Workers near NUMA node 1Preferred local memoryPreferred local memoryRemote access when requiredRemote access when required

Partitioning must not break:

- Transaction atomicity.
- Account ownership semantics.
- Cross-account transfers.
- Financial journal consistency.
- Recovery and durability guarantees.

Hardware memory placement is an optimization boundary, not a substitute for domain and transaction design.

## **16.15 Banking memory engineering decisions**

| Area                        | Architectural recommendation                                          |
| --------------------------- | --------------------------------------------------------------------- |
| Process-local account cache | Bound size and measure representation overhead                        |
| Financial balances          | Preserve authoritative transaction semantics and freshness guarantees |
| JSON serialization          | Reduce unnecessary copies and allocations                             |
| Request queues              | Bound concurrency and retained memory                                 |
| Database buffer pool        | Size using workload and page-access evidence                          |
| Journal analytics           | Consider column-oriented representations                              |
| Shared counters             | Use suitable local or partitioned aggregation                         |
| NUMA                        | Measure locality before applying affinity                             |
| Horizontal scaling          | Account for duplication of local caches                               |
| OLTP and OLAP               | Isolate resource-intensive analytical processing where justified      |

# **17. Practical Laboratories**

## **Laboratory 022.1 — Inspect the memory hierarchy**

Run on a supported Linux environment:

```bash
lscpu -C
```

Or:

```bash
for cache in /sys/devices/system/cpu/cpu0/cache/index*
do
    echo "$cache"
    cat "$cache/level"
    cat "$cache/type"
    cat "$cache/size"
    cat "$cache/coherency_line_size"
    cat "$cache/ways_of_associativity"
done
```

Investigate:

- L1 instruction and data cache capacity.
- L2 capacity.
- L3 capacity.
- Associativity.
- Cache-line size.
- Sharing relationships.

Some information may be absent in containers or virtual machines.

## **Laboratory 022.2 — Cache simulator experiments**

Using the Python cache simulator:

| Experiment        | Cache geometry               | Access sequence                             |
| ----------------- | ---------------------------- | ------------------------------------------- |
| Spatial locality  | 256 B, 64 B lines            | 0, 8, 16, 24                                |
| Conflict misses   | Direct mapped                | 0, 256, 0, 256                              |
| Associativity     | Two-way                      | 0, 256, 0, 256                              |
| Capacity misses   | Four total lines             | Eight different lines                       |
| Temporal locality | Four total lines             | Repeatedly revisit one block                |
| Cache pollution   | Mixed reused blocks and scan | Hot-block accesses interrupted by cold data |

Extend the simulator with FIFO replacement and compare it with LRU.

## **Laboratory 022.3 — Cache-size sweep**

Run the pointer-chasing benchmark.

Modify working-set sizes to test around potential changes in behavior:

```plaintext
8 KiB
16 KiB
32 KiB
48 KiB
64 KiB
128 KiB
256 KiB
512 KiB
1 MiB
2 MiB
4 MiB
8 MiB
16 MiB
32 MiB
64 MiB
128 MiB
```

Plot median access time against working-set size.

Observe the changes, but do not automatically label every latency increase as a specific cache boundary. TLB behavior, prefetching and platform variability may also contribute.

## **Laboratory 022.4 — Cache-line stride investigation**

Construct a large array and scan using different strides.

```plaintext
1 element
2 elements
4 elements
8 elements
16 elements
32 elements
64 elements
```

For every experiment, calculate:

\\[ BW\_{\text{useful}} = \frac{N\_{\text{selected}}\times w} {T} \\]

Compare useful element throughput with the idealized fraction of each line actually used.

## **Laboratory 022.5 — Row-major versus column-major traversal**

Run the provided C# matrix benchmark.

Vary:

- Row count.
- Column count.
- Element width.
- Matrix size.

Then implement blocked traversal using small tiles:

```csharp
const int Tile = 32;

for (int row = 0; row < rows; row += Tile)
{
    for (int col = 0; col < columns; col += Tile)
    {
        for (
            int i = row;
            i < Math.Min(row + Tile, rows);
            i++)
        {
            for (
                int j = col;
                j < Math.Min(col + Tile, columns);
                j++)
            {
                total += matrix[i, j];
            }
        }
    }
}
```

Blocking is especially valuable for algorithms that repeatedly reuse portions of data, such as matrix multiplication. It need not improve a simple single-pass sum.

## **Laboratory 022.6 — Financial journal AoS versus SoA**

Construct a record:

```csharp
public struct JournalEntry
{
    public long JournalId;
    public long AccountId;
    public long AmountCents;
    public long Timestamp;
    public long Reference1;
    public long Reference2;
    public long Flags;
    public long CurrencyCode;
}
```

Create equivalent transaction data using:

1. An array of `JournalEntry`.
2. Separate arrays for each field.

Measure:

- Total amount aggregation.
- Account filtering.
- Full-record processing.
- Allocation and memory footprint.
- Result equivalence.

AoS may be preferable when all fields are required together. SoA may excel when a narrow subset is scanned.

## **Laboratory 022.7 — False sharing**

Run the native C false-sharing experiment.

Test counter separation distances:

```plaintext
8 bytes
16 bytes
32 bytes
64 bytes
128 bytes
256 bytes
```

Compare:

- Elapsed time.
- Atomic operations per second.
- Worker placement.
- Coherence-related counters, where available.

Ensure the benchmark retains required atomicity and verify every final counter.

## **Laboratory 022.8 — NUMA experiment**

On a machine with at least two authorized and available NUMA nodes:

```bash
numactl --hardware
```

Compare local allocation:

```bash
numactl \
  --cpunodebind=0 \
  --membind=0 \
  ./pointer_chase
```

With intentionally remote allocation:

```bash
numactl \
  --cpunodebind=0 \
  --membind=1 \
  ./pointer_chase
```

Collect memory latency and bandwidth measurements.

This experiment was not possible in the current environment, which exposed only memory node 0 in its allowed-node list.

## **Laboratory 022.9 — Banking combined resource capacity**

Evaluate different banking workload mixtures using:

\\[ D\_{\text{CPU}}=\sum_kw_kD_k \\]

\\[ B\_{\text{memory}}=\sum_kw_kB_k \\]

Compute:

\\[ X\_{\text{CPU}}= \frac{mU\_{\text{target}}}{D\_{\text{CPU}}} \\]

\\[ X\_{\text{memory}}= \frac{BW\_{\text{available}}}{B\_{\text{memory}}} \\]

Then include the other resource constraints:

\\[ X\_{\text{capacity}} \le \min( X\_{\text{CPU}}, X\_{\text{memory}}, X\_{\text{DB}}, X\_{\text{storage}}, X\_{\text{dependency}} ) \\]

This is how hardware-level memory engineering feeds into larger system design decisions.

# **18. Software Testing and Experimental Verification**

## **18.1 Cache simulator correctness tests**

The following tests verify the simplified software cache model.

```python
import unittest


class CacheTests(unittest.TestCase):

    def test_spatial_locality(self):
        cache = Cache(256, 64, 1)

        self.assertFalse(cache.access(0))
        self.assertTrue(cache.access(8))
        self.assertTrue(cache.access(16))

    def test_direct_mapped_conflict(self):
        cache = Cache(256, 64, 1)

        actual = [
            cache.access(x)
            for x in [0, 8, 256, 0]
        ]

        self.assertEqual(
            actual,
            [False, True, False, False]
        )

    def test_two_way_resolves_conflict(self):
        cache = Cache(256, 64, 2)

        actual = [
            cache.access(x)
            for x in [0, 256, 0, 256]
        ]

        self.assertEqual(
            actual,
            [False, False, True, True]
        )

    def test_capacity_limit(self):
        cache = Cache(256, 64, 4)

        for i in range(8):
            cache.access(i * 64)

        self.assertEqual(cache.misses, 8)

        self.assertFalse(cache.access(0))

    def test_conservation(self):
        cache = Cache(256, 64, 2)

        trace = [0, 8, 16, 256, 0]

        for address in trace:
            cache.access(address)

        self.assertEqual(
            cache.hits + cache.misses,
            len(trace)
        )

    def test_set_capacity(self):
        cache = Cache(256, 64, 2)

        for i in range(100):
            cache.access(i * 128)

        self.assertTrue(
            all(
                len(entries) <= cache.ways
                for entries in cache.sets
            )
        )


if __name__ == "__main__":
    unittest.main()
```

## **18.2 Important memory-model invariants**

### **Cache capacity invariant**

For every cache set \\(s\\):

\\[ 0\le N\_{\text{valid},s}\le A \\]

### **Hit/miss conservation**

\\[ N\_{\text{access}}=N\_{\text{hits}}+N\_{\text{misses}} \\]

### **Block placement invariant**

For the simple modulo mapping:

\\[ set(block)=block\bmod S \\]

### **Data-layout equivalence**

For equivalent financial journal representations:

\\[ \sum_i\text{AoS}[i].amount = \sum_i\text{SoA.amount}[i] \\]

### **Counter correctness**

For two workers each executing \\(N\\) increments:

\\[ C_A=C_B=N \\]

Performance measurements are meaningful only after verifying these correctness properties.

## **18.3 Actual verification record**

| Investigation                             | Actual status          |
| ----------------------------------------- | ---------------------- |
| CPU identification and reported line size | Inspected              |
| Available CPU and NUMA masks              | Inspected              |
| Hardware cache-miss counter               | Attempted; unavailable |
| Python cache simulation                   | Executed               |
| Direct-mapped conflict assertions         | Passed                 |
| Two-way cache assertions                  | Passed                 |
| Cache-size sweep, sequential chain        | Executed               |
| Cache-size sweep, randomized chain        | Executed               |
| Randomized cycle return-to-start check    | Passed                 |
| Native stride scan                        | Executed               |
| False-sharing experiment                  | Executed               |
| CPU affinity setup for two workers        | Successful             |
| Atomic counter result assertions          | Passed                 |
| Native journal AoS/SoA experiment         | Executed               |
| Journal aggregation equivalence assertion | Passed                 |
| Expanded Python unit-test suite           | Supplied; not executed |
| C# matrix and local-aggregation examples  | Supplied; not executed |
| Actual local-versus-remote NUMA benchmark | Not performed          |
| Full banking database performance test    | Not performed          |

## **18.4 Summary of actual measured experiments**

64 MiB pointer chasing

# **79.8×**

Random access slowdown versus sequential chain

Memory access stride

# **31.5×**

8-byte stride useful bandwidth versus 512-byte stride

Separated atomic counters

# **4.04×**

Speedup over adjacent counters

Compact amount column

# **9.18×**

Aggregation speedup over 64-byte records

These results apply to the executed synthetic workloads in the current virtualized environment.

They should not be interpreted as guaranteed speedups for production banking applications.

# **19. Best Practices, Engineering Trade-offs and Limitations**

## **19.1 Memory performance optimization methodology**

Follow this sequence:

1. Measure the system's customer-facing latency and successful throughput.
2. Measure CPU time and allocation rate.
3. Identify the active memory working set.
4. Determine whether memory capacity, latency or bandwidth is limiting.
5. Investigate memory access patterns.
6. Inspect hardware counters where available.
7. Reduce unnecessary allocations and copies.
8. Improve algorithmic locality.
9. Evaluate more compact data representations.
10. Reduce inappropriate shared writes.
11. Investigate NUMA placement.
12. Validate memory and CPU capacity together.
13. Verify correctness and financial invariants.
14. Run regression benchmarks.

## **19.2 Memory optimization decision matrix**

| Symptom                                       | Possible cause                               | Investigation                             |
| --------------------------------------------- | -------------------------------------------- | ----------------------------------------- |
| Low IPC and high CPU time                     | Memory stalls                                | PMU counters and hot-path profiling       |
| Random access slows with larger data          | Cache or TLB pressure                        | Pointer-chase working-set sweep           |
| Additional threads stop increasing throughput | Memory bandwidth saturation                  | Aggregate bandwidth scaling               |
| Independent worker counters scale poorly      | False sharing                                | Counter placement and coherence analysis  |
| Periodic latency spikes                       | GC, memory pressure or competing activity    | Allocation and runtime metrics            |
| High database IOPS after workload change      | Lower buffer pool hit rate                   | Database page and I/O metrics             |
| Uneven socket/node performance                | NUMA imbalance                               | Per-node allocation and access monitoring |
| Large resident memory                         | Object representation or cache amplification | Heap and working-set analysis             |
| Statement processing affects transfers        | Shared resource contention                   | Workload isolation benchmark              |

## **19.3 Common misconceptions**

| Misconception                                                       | Correct interpretation                                       |
| ------------------------------------------------------------------- | ------------------------------------------------------------ |
| More RAM always makes memory access faster                          | Capacity and latency are distinct                            |
| A cache miss always accesses DRAM                                   | It may be served by another cache level                      |
| Higher associativity eliminates all misses                          | It cannot eliminate compulsory or general capacity misses    |
| Cache lines contain only one variable                               | A line can contain several independent variables             |
| Different variables never contend                                   | They can exhibit false sharing                               |
| Cache coherence makes concurrent code safe                          | Synchronization and transaction correctness remain necessary |
| A 99% hit rate is always sufficient                                 | Miss penalty and workload objectives matter                  |
| High advertised DDR bandwidth guarantees high application bandwidth | Access patterns and controller behavior matter               |
| All cores access all memory at equal cost                           | NUMA systems can have different access costs                 |
| Padding always improves performance                                 | Padding increases memory footprint                           |
| Fewer allocations always reduce latency                             | Lifetime, locality and pooling behavior also matter          |
| Application cache hits and CPU cache hits are the same              | They occur at different abstraction levels                   |

## **19.4 Lessons for a solution architect**

The architectural implications extend beyond low-level code.

When designing a system, ask:

- How large is the active dataset?
- Which operations require small random lookups?
- Which operations scan large datasets?
- How many copies of data are retained?
- How much memory does each in-flight request retain?
- Which workloads compete for shared CPU caches?
- Is memory bandwidth sufficient during peak traffic?
- Does the deployment have multiple NUMA nodes?
- What happens after an application instance fails?
- Does horizontal scaling duplicate large caches?
- Are transaction correctness and security preserved by the proposed optimization?

This is the connection between computer architecture and enterprise system design.

# **20. Summary, Formula Reference and Next Lesson**

## **20.1 Memory engineering formula handbook**

| Concept                            | Formula                              |
| ---------------------------------- | ------------------------------------ |
| Cache data capacity                | \\(C=SAB\\)                          |
| Number of lines                    | \\(N=C/B\\)                          |
| Number of sets                     | \\(S=C/(AB)\\)                       |
| Block number                       | \\(\lfloor x/B\rfloor\\)             |
| Byte offset                        | \\(x\bmod B\\)                       |
| Set index                          | \\(\lfloor x/B\rfloor\bmod S\\)      |
| Tag                                | \\(\lfloor \text{block}/S\rfloor\\)  |
| Offset bits                        | \\(\log_2 B\\)                       |
| Index bits                         | \\(\log_2 S\\)                       |
| Tag bits                           | \\(P-\log_2B-\log_2S\\)              |
| Hit rate                           | \\(H/(H+M)\\)                        |
| Miss rate                          | \\(M/(H+M)\\)                        |
| Single-level AMAT                  | \\(t_h+mP_m\\)                       |
| Global multilevel miss probability | \\(\prod_i m_i\\)                    |
| Useful memory bandwidth            | \\(\text{Useful bytes}/T\\)          |
| Latency-limited bandwidth          | \\(MLP\times B/L\\)                  |
| Arithmetic intensity               | \\(\text{Operations}/\text{Bytes}\\) |
| NUMA average latency               | \\((1-r)L_l+rL_r\\)                  |
| In-flight memory                   | \\(XRM\_{\text{request}}\\)          |
| Request memory traffic             | \\(\sum_kw_kB_k\\)                   |
| Memory-bandwidth capacity          | \\(BW/B\_{\text{request}}\\)         |

### **Important formulas to remember**

Multilevel average memory access time:

\\[ \boxed{ AMAT=t_1+m_1t_2+m_1m_2t_3+m_1m_2m_3t_M } \\]

Memory-level parallelism bound:

\\[ \boxed{ BW\lesssim \min\left( BW\_{\max}, \frac{MLP\times B}{L} \right) } \\]

Combined CPU and memory capacity:

\\[ \boxed{ X\_{\max} \le \min\left( \frac{m}{D\_{\text{CPU}}}, \frac{BW}{B\_{\text{request}}} \right) } \\]

Other application and infrastructure constraints must also be included.

## **20.2 Integrated mental model**

Data representationMemory access patternTemporal and spatial localityCache hits and missesMemory latency and trafficInstruction dependenciesand MLPMulticore sharingCoherence trafficNUMA placementCPU service demandMemory bandwidthutilizationThroughput and latencyCapacity planningSystem design architecture

The key engineering principle:

> An efficient system does not simply execute fewer instructions. It also supplies the required data to those instructions efficiently.

## **20.3 Recommended reference books**

| Book                                             | Author(s)                          | Relevant subjects                                                   |
| ------------------------------------------------ | ---------------------------------- | ------------------------------------------------------------------- |
| *Computer Architecture: A Quantitative Approach* | John Hennessy and David Patterson  | Memory hierarchy, cache performance and multiprocessor architecture |
| *Computer Organization and Design*               | David Patterson and John Hennessy  | Cache organization and address mapping                              |
| *Computer Systems: A Programmer's Perspective*   | Randal Bryant and David O'Hallaron | Locality, memory hierarchy and code optimization                    |
| *Systems Performance, 2nd Edition*               | Brendan Gregg                      | Memory analysis, CPU caches, NUMA and performance methodology       |
| *Operating Systems: Three Easy Pieces*           | Remzi and Andrea Arpaci-Dusseau    | Memory systems, virtualization and concurrency                      |
| *Modern Operating Systems*                       | Andrew Tanenbaum and Herbert Bos   | Memory management and multiprocessor operating systems              |
| *Database Internals*                             | Alex Petrov                        | Storage engines, buffer management and data structures              |
| *Designing Data-Intensive Applications*          | Martin Kleppmann                   | Data representations and data-system architecture                   |

### **Research papers and technical resources**

- Samuel Williams, Andrew Waterman and David Patterson — *Roofline: An Insightful Visual Performance Model for Multicore Architectures*.
- Ulrich Drepper — *What Every Programmer Should Know About Memory*.
- [Intel Processor Optimization Resources](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html?utm_source=chatgpt.com).
- [AMD64 Architecture Programmer's Manual](https://docs.amd.com/api/khub/documents/68GKiN0gMEd6bMddsmhPwg/content?utm_source=chatgpt.com).
- [Linux NUMA Memory Policy Documentation](https://docs.kernel.org/admin-guide/mm/numa_memory_policy.html?utm_source=chatgpt.com).
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/?utm_source=chatgpt.com).
- [Brendan Gregg — Systems Performance](https://www.brendangregg.com/systems-performance-2nd-edition-book.html?utm_source=chatgpt.com).

## **20.4 Next lesson — Lesson 023**

According to our Master Roadmap, the next lesson is:

# **Lesson 023 — RAM, Virtual Memory, Paging and Allocation**

Lesson 022 explained how hardware retrieves data through the memory hierarchy.

Lesson 023 will explain how operating systems and managed runtimes determine:

- Where memory is allocated.
- How virtual addresses become physical addresses.
- How memory pages are mapped.
- What happens during a page fault.
- Why memory fragmentation occurs.
- How applications can consume more virtual memory than physical RAM.
- How memory pressure, swapping and allocation affect production systems.

### **Next lesson prompt**

```plaintext
Start Lesson 023 — RAM, Virtual Memory, Paging
and Allocation.

Continue Phase 03 — Computer Architecture, OS and
Runtime of our System Design Engineering Master
Roadmap and follow our established 20-section
learning standard.

Teach me in full technical detail, including physical
memory, virtual memory, virtual address spaces,
physical addresses, process memory isolation,
memory protection, memory management units (MMU),
address translation, paging, page sizes, page frames,
page tables, page table entries (PTE), hierarchical
page tables, x86-64 address translation, four-level
and five-level paging, translation lookaside buffers
(TLB), instruction and data TLBs, TLB misses,
hardware page-table walks, page-walk caches,
huge pages, transparent huge pages, minor page
faults, major page faults, demand paging, first-touch
allocation, anonymous memory, file-backed memory,
memory-mapped files, mmap, shared memory,
copy-on-write, resident set size (RSS), proportional
set size (PSS), virtual memory size (VMS), committed
memory, working sets, memory overcommit, page
replacement, FIFO, LRU, Clock algorithms, file-system
page cache, memory reclamation, swapping, memory
thrashing, out-of-memory handling, Linux OOM killer,
memory cgroups, memory limits, memory allocation,
stack allocation, heap allocation, malloc and free,
allocator internals, free lists, slab allocation,
buddy allocation, arenas, internal fragmentation,
external fragmentation, memory alignment, .NET
managed heap fundamentals, allocation pressure,
large object heap and introductory garbage
collection behavior.

Include detailed mathematical derivations, internal
MMU and page-table architecture diagrams, address
translation timelines, interactive virtual-address
translation, TLB and fragmentation calculators,
standalone C#/.NET and Python implementations,
native controlled memory-allocation experiments,
page-fault measurement, page-size experiments,
memory-mapped file experiments, working-set
experiments, allocation and fragmentation
investigation where supported, enterprise banking
scenarios and practical laboratories.

Include a complete enterprise banking virtual-memory
and RAM capacity case study covering application
processes, managed heap consumption, account cache
allocation, concurrent request objects, database
buffer pools, database page caching, memory-mapped
financial data, connection memory, memory limits,
container memory pressure, allocation rate, page
faults, huge pages, swapping, memory fragmentation,
out-of-memory failures and combined CPU-memory
capacity planning.

Distinguish actual execution results from theoretical
models and illustrative assumptions.

No introductory metadata card, cumulative engineering
project, ZIP files or knowledge assessment.
```

**Lesson 022 establishes the hardware memory-performance foundation. Lesson 023 will build the operating-system memory-management foundation on top of it.**
