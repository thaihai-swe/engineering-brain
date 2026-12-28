# **Lesson 64 — .NET Garbage Collection**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension      | Scope                                          |
| ----------------------- | ---------------------------------------------- |
| Lesson                  | 64 of 104                                      |
| Phase                   | 05 of 08                                       |
| Phase milestone         | 06 of 16                                       |
| Previous implementation | BankPerf v0.5                                  |
| Target implementation   | BankPerf v0.6                                  |
| Engineering level       | Advanced managed-memory engineering            |
| Technologies            | CoreCLR, C#, GC, SOH, LOH, POH, EventPipe, SOS |
| Learning standard       | 16 sections                                    |
| Knowledge assessment    | None                                           |

In Lesson 63, we investigated how the CLR represents objects, loads types, compiles CIL and executes native instructions.

We now examine how the runtime allocates, tracks, promotes, relocates and reclaims managed objects—and how those mechanisms influence application throughput, CPU utilization, memory consumption and tail latency.

The most important principle of this lesson is:

**Garbage collection performance is determined not only by how much memory an application allocates, but also by object lifetime, reachability, reference topology, fragmentation and the cost of maintaining the live object graph.**

## **1. Fundamental theory of garbage collection**

### **1.1 Position within the application architecture**

The garbage collector is responsible for reclaiming managed memory that is no longer reachable according to runtime reachability rules.

It does not automatically manage every resource associated with an application.

| Resource                    | Primary lifecycle mechanism          |
| --------------------------- | ------------------------------------ |
| Managed object memory       | Garbage collector                    |
| Database connections        | Disposal and connection pooling      |
| File descriptors            | Explicit disposal / SafeHandle       |
| Network sockets             | Explicit disposal                    |
| Unmanaged memory            | Explicit release or native ownership |
| Database transactions       | Commit, rollback and disposal        |
| Pooled buffers              | Return to the owning pool            |
| Financial transaction state | Authoritative business protocol      |

A garbage collector cannot determine whether a payment has committed, whether a connection should be returned to a pool or whether a financial operation should be retried.

### **1.2 Reachability versus reference counting**

A tracing collector determines which objects are reachable from a set of roots.

Objects E and F reference each other, but neither is reachable from a root.

A tracing collector can reclaim both despite the cyclic reference.

### **1.3 Formal object graph**

Represent the managed heap as a directed graph:

\\[ G=(V,E) \\]

Where:

- \\(V\\) represents managed objects.
- \\(E\\) represents references between objects.
- \\(R\subseteq V\\) represents root-referenced objects.

The live set is the transitive reachability closure:

\\[ L=\operatorname{Reachable}(R) \\]

In the simplest tracing model, reclaimable objects are:

\\[ D=V\setminus L \\]

Actual CLR collection semantics additionally account for finalization, weak references, dependent handles, pinned objects and other special runtime relationships.

### **1.4 GC roots**

| Root category              | Example                                   |
| -------------------------- | ----------------------------------------- |
| Managed stack references   | Live local variables                      |
| CPU register references    | References identified by JIT metadata     |
| Static fields              | Global caches and singleton services      |
| Strong GC handles          | Explicit runtime handles                  |
| Pinned handles             | Objects held at stable addresses          |
| Runtime structures         | Internal references maintained by the CLR |
| Finalization-related roots | Objects awaiting finalization             |

A variable being lexically in scope does not necessarily mean that it remains a live GC root.

The JIT can determine that a reference is no longer needed before the end of its source-level scope.

`GC.KeepAlive(obj)` can explicitly extend reachability to a particular program point when required, especially during native interoperability.

### **1.5 Managed-memory leaks**

Garbage collection prevents many forms of manual-memory-management errors, but it does not prevent logical memory leaks.

```csharp
public static class PaymentHistory
{
    private static readonly List<Payment> Payments = new();

    public static void Record(Payment payment)
    {
        Payments.Add(payment);
    }
}
```

Every payment remains reachable through the static list.

The collector cannot reclaim those payments simply because the business application no longer needs them.

**Unwanted reachability is the fundamental cause of many managed-memory leaks.**

## **2. Mathematical foundations of GC performance**

### **2.1 Allocation rate**

Let:

- \\(\lambda\\) be the validated operation rate.
- \\(a\\) be the average managed allocation per operation.
- \\(A\\) be the total managed allocation rate.

\\[ A=\lambda a \\]

For a payment service processing 50,000 transactions per second:

| Allocation per transaction | Allocation rate | Cumulative allocation per hour |
| -------------------------- | --------------- | ------------------------------ |
| 256 B                      | 12.8 MB/s       | 46.08 GB                       |
| 1 KiB                      | 51.2 MB/s       | 184.32 GB                      |
| 4 KiB                      | 204.8 MB/s      | 737.28 GB                      |
| 16 KiB                     | 819.2 MB/s      | 2,949.12 GB                    |

These are cumulative allocation volumes, not simultaneous physical-memory requirements.

### **2.2 Object survival probability**

The generational hypothesis states that many objects become unreachable relatively soon after allocation.

Define:

\\[ S(t)=P(T\_{lifetime}>t) \\]

This survival function describes the probability that an object remains alive beyond age \\(t\\).

Short-lived workloadRetention-heavy workload

0%30%60%90%120%Allocation1 ms10 ms100 ms1 s10 s60 s

This is an illustrative survival model, not an observed CoreCLR workload.

### **2.3 Live-set size and Little's Law**

For a stationary workload with finite average object lifetime:

\\[ L\_{bytes}=A E[T\_{lifetime}] \\]

More precisely, the lifetime expectation must be weighted appropriately by allocated bytes.

If a workload allocates 200 MB/s and allocated bytes remain live for an average of 50 ms:

\\[ L\_{bytes}=200\times0.05=10MB \\]

If the average lifetime increases to five seconds:

\\[ L\_{bytes}=200\times5=1000MB \\]

The allocation rate is unchanged, but the modeled live set grows by a factor of 100.

### **2.4 Collection frequency**

A simplified allocation-budget model is:

\\[ f_0\approx\frac{A_0}{B_0} \\]

Where \\(A_0\\) is the allocation rate consuming the young-generation budget and \\(B_0\\) is the effective Gen 0 allocation budget.

For a hypothetical 16 MiB budget and 256 MiB/s of relevant allocation:

\\[ f_0\approx16\ collections/s \\]

Actual CoreCLR budgets are adaptive. Collections can also be triggered by other conditions, and large or pinned allocations do not necessarily follow the same allocation path.

### **2.5 Promotion rate**

Assuming a byte-weighted survival probability \\(s_0\\):

\\[ P\_{0\rightarrow1}\approx A_0s_0 \\]

For 200 MB/s of young allocation:

| Gen 0 survival | Modeled promotion rate |
| -------------- | ---------------------- |
| 1%             | 2 MB/s                 |
| 5%             | 10 MB/s                |
| 20%            | 40 MB/s                |
| 60%            | 120 MB/s               |

High survival can place additional pressure on older generations.

Reducing unnecessary retention can therefore be more valuable than reducing the allocation rate alone.

### **2.6 Fragmentation ratio**

For a defined heap accounting boundary:

\\[ F=\frac{FragmentedBytes}{HeapSizeBytes} \\]

Suppose a GC snapshot reports a heap size of 800 MB and fragmented bytes of 160 MB.

\\[ F=20\\% \\]

This does not imply that 20% of process RSS is fragmented. The denominator is the reported managed heap size, not total process memory.

### **2.7 GC CPU demand**

\\[ D\_{GC}=\frac{CPUSeconds\_{GC}}{CompletedOperations} \\]

Assume an eight-core service consumes 480 CPU seconds during a 60-second interval, of which 72 CPU seconds are attributed to GC.

\\[ GC\_{CPUShare}=\frac{72}{480}=15\\% \\]

At 3 million completed transactions:

\\[ D\_{GC}=24\mu s/transaction \\]

GC CPU time and GC suspension time are different measurements.

Background GC can consume CPU while application threads continue executing.

### **2.8 Pause budget**

For nonoverlapping stop-the-world intervals:

\\[ PauseFraction=\frac{\sum_i p_i}{T} \\]

If the total suspension duration is 300 ms over 60 seconds:

\\[ PauseFraction=0.5\\% \\]

A low average pause fraction does not guarantee acceptable p99 or p99.9 latency.

One long suspension can affect many concurrent requests.

### **2.9 Queue amplification after a pause**

Assume a payment service normally receives 20,000 requests/s and has a maximum processing capacity of 25,000 requests/s.

A 100 ms global application pause can produce approximately:

\\[ Backlog=20000\times0.1=2000 \\]

After execution resumes:

\\[ DrainRate=25000-20000=5000/s \\]

\\[ DrainTime=\frac{2000}{5000}=0.4s \\]

The system may therefore experience approximately 500 ms of disturbance from a 100 ms pause.

This connects GC performance to queueing, saturation and backpressure from Lesson 59.

### **2.10 Interactive GC capacity model**

### **Allocation, retention and promotion model**

Operations per second

**50,000**

Allocated bytes per operation

**2,048 B**

Average byte lifetime

**100 ms**

Young-generation survival

**5%**

Hypothetical young allocation budget

**16 MiB**

Allocation rate

# **102.40 MB/s**

Modeled live bytes

# **10.24 MB**

Modeled promotion rate

# **5.12 MB/s**

Budget-driven collections

# **6.10/s**

Analytical approximation assuming stationary allocation and a fixed budget. Actual CoreCLR collection behavior is adaptive.

## **3. Managed heap architecture**

### **3.1 Logical heap organization**

This is a logical representation, not a literal map of contiguous physical addresses.

CoreCLR can organize heap storage using segments or regions depending on the runtime version, architecture and configuration.

### **3.2 Small Object Heap**

The SOH normally contains ordinary small managed objects.

Examples include payment DTOs, short strings, small arrays, boxed numeric values and application state objects.

Most ordinary new SOH objects initially belong to Gen 0.

### **3.3 Generations**

| Generation | Typical role                     |
| ---------- | -------------------------------- |
| Gen 0      | Recently allocated small objects |
| Gen 1      | Intermediate survivors           |
| Gen 2      | Older, longer-lived objects      |

A Gen 0 collection targets the youngest generation. A Gen 1 collection includes younger generations. A Gen 2 collection covers the full generational heap, including collection of large and pinned-object heaps as applicable.

### **3.4 Promotion**

Promotion is a logical change in generation membership. It need not imply that every promoted object is physically copied.

### **3.5 Ephemeral generations and segments**

Gen 0 and Gen 1 are commonly called ephemeral generations.

In traditional segment-based descriptions, they occupy portions of an ephemeral segment.

Modern region-based implementations can manage memory more flexibly. Do not assume a universal segment size or a permanently fixed physical boundary between generations.

### **3.6 Large Object Heap**

The default large-object allocation threshold is approximately 85,000 bytes of object size.

```csharp
byte[] payload = new byte[100_000];
```

Such an array normally belongs to the LOH.

Large objects are expensive to allocate partly because memory must be initialized. Moving them can also require substantial memory bandwidth.

The LOH is ordinarily swept rather than compacted during routine collections, although compaction can be requested and collector behavior can vary.

The threshold is configurable in supported runtimes.

### **3.7 Pinned Object Heap**

The POH provides storage for supported explicitly pinned allocations.

```csharp
byte[] buffer =
    GC.AllocateArray<byte>(
        4096,
        pinned: true);
```

This is useful for certain long-lived native I/O buffers.

However, pinning an existing ordinary array using `fixed` or a pinned `GCHandle` does not automatically move that array into the POH.

Pinned objects remain at stable addresses while pinned, which restricts relocation.

### **3.8 Frozen objects**

Modern .NET implementations can use frozen object storage for certain runtime-managed objects with stable lifetime and representation.

These objects can be excluded from ordinary relocation and reclamation work under appropriate runtime guarantees.

Frozen object storage should not be confused with:

- `readonly` C# fields.
- Immutable collections.
- `FrozenDictionary<TKey,TValue>`.
- Arbitrarily pinned managed objects.

The exact implementation is runtime-version-dependent.

### **3.9 Reserved, committed, resident and live memory**

| Measurement             | Meaning                                                   |
| ----------------------- | --------------------------------------------------------- |
| Reserved virtual memory | Address ranges set aside for possible use                 |
| Committed GC memory     | Memory committed for GC purposes                          |
| Heap size               | Collector-reported managed heap size                      |
| Live bytes              | Reachable managed object data under a defined measurement |
| Fragmented bytes        | Collector-reported fragmentation                          |
| RSS / working set       | Process pages currently resident under OS accounting      |
| Allocation traffic      | Cumulative bytes allocated during an interval             |

RSS is not simply another nested managed-heap metric. It also includes resident native allocations, stacks, code and other mappings, while some committed memory may not be resident.

On Linux, virtual-memory commitment and overcommit semantics also differ from Windows.

## **4. Allocation internals and allocation contexts**

### **4.1 Bump-pointer allocation**

Ordinary small-object allocation can be extremely inexpensive when sufficient space is available in a thread's allocation context.

Conceptually, the fast path resembles:

```plaintext
size = align(requested_object_size)

current = allocation_context.alloc_ptr
next = current + size

if next <= allocation_context.alloc_limit:
    allocation_context.alloc_ptr = next
    initialize_object(current)
    return current

return allocation_slow_path(size)
```

This is explanatory pseudocode, not copied CoreCLR source.

The actual allocation path must also preserve object initialization, GC visibility, type metadata and runtime invariants.

### **4.2 Thread allocation contexts**

Without local allocation contexts, every object allocation could require synchronization on a shared heap pointer.

Thread-associated allocation contexts allow many allocations to proceed without acquiring a global heap lock.

\#chatgpt-mermaid-\_r_5om\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5om\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5om\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5om\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5om\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5om\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5om\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5om\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5om\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5om\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5om\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5om\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5om\_ p{margin:0;}#chatgpt-mermaid-\_r_5om\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5om\_ .label text,#chatgpt-mermaid-\_r_5om\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ .node rect,#chatgpt-mermaid-\_r_5om\_ .node circle,#chatgpt-mermaid-\_r_5om\_ .node ellipse,#chatgpt-mermaid-\_r_5om\_ .node polygon,#chatgpt-mermaid-\_r_5om\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ .rough-node .label text,#chatgpt-mermaid-\_r_5om\_ .node .label text,#chatgpt-mermaid-\_r_5om\_ .image-shape .label,#chatgpt-mermaid-\_r_5om\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5om\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ .rough-node .label,#chatgpt-mermaid-\_r_5om\_ .node .label,#chatgpt-mermaid-\_r_5om\_ .image-shape .label,#chatgpt-mermaid-\_r_5om\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5om\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5om\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5om\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5om\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5om\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5om\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5om\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5om\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5om\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5om\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5om\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5om\_ .icon-shape,#chatgpt-mermaid-\_r_5om\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5om\_ .icon-shape p,#chatgpt-mermaid-\_r_5om\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5om\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5om\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5om\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5om\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5om\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5om\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5om\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5om\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5om\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5om\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5om\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5om\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5om\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5om\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5om\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5om\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ .node rect,#chatgpt-mermaid-\_r_5om\_ .node circle,#chatgpt-mermaid-\_r_5om\_ .node ellipse,#chatgpt-mermaid-\_r_5om\_ .node polygon,#chatgpt-mermaid-\_r_5om\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5om\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5om\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5om\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5om\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5om\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Managed thread AAllocation context AManaged thread BAllocation context BManaged thread CAllocation context CGC heap allocatorAvailable regions orsegments

When an allocation context is exhausted, the runtime may refill it, obtain additional heap space or trigger collection according to collector policy.

The LOH and POH can use different allocation paths.

### **4.3 Allocation fast path versus slow path**

| Fast path                    | Slow path                                |
| ---------------------------- | ---------------------------------------- |
| Available allocation context | Context exhausted                        |
| Pointer arithmetic           | Obtain additional allocation space       |
| Limited synchronization      | Potential allocator synchronization      |
| Predictable common path      | Potential collection or memory expansion |
| Small local operation        | Potentially substantial latency          |

This distinction explains why allocating an individual object may be cheap while sustained allocation pressure remains expensive.

### **4.4 Object alignment**

A simplified object-size model is:

\\[ Size\_{allocated}= \operatorname{alignUp}(Header+Fields+Padding,a) \\]

Where \\(a\\) is the applicable alignment requirement.

For a representative 64-bit object containing a single `long`:

\\[ 16+8=24\ bytes \\]

The exact layout depends on runtime implementation and architecture.

An array also requires array-specific metadata, including length information.

### **4.5 Allocation and memory initialization**

Managed object fields are initialized to their required default values.

For large arrays, initialization can consume significant memory bandwidth.

```csharp
byte[] buffer = new byte[1_000_000];
```

This requests approximately one megabyte of payload, excluding array overhead.

Where supported and safe, `GC.AllocateUninitializedArray<T>` may avoid some initialization work. It must not be used in a way that exposes uninitialized or previously sensitive data.

### **4.6 Allocation is not necessarily the bottleneck**

Consider two workloads:

| Workload | Allocation rate | Survival rate |
| -------- | --------------- | ------------- |
| A        | 500 MB/s        | 0.5%          |
| B        | 100 MB/s        | 80%           |

Under a simplified young-generation model, A promotes approximately 2.5 MB/s while B promotes approximately 80 MB/s.

Workload B may impose more pressure on older generations despite allocating five times less memory.

Actual GC behavior requires measurement, but the example illustrates why allocation rate alone is insufficient.

## **5. Garbage collection algorithms and execution internals**

### **5.1 Collection lifecycle**

\#chatgpt-mermaid-\_r_5p2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5p2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5p2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5p2\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5p2\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5p2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5p2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5p2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5p2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5p2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5p2\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5p2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5p2\_ p{margin:0;}#chatgpt-mermaid-\_r_5p2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5p2\_ .label text,#chatgpt-mermaid-\_r_5p2\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ .node rect,#chatgpt-mermaid-\_r_5p2\_ .node circle,#chatgpt-mermaid-\_r_5p2\_ .node ellipse,#chatgpt-mermaid-\_r_5p2\_ .node polygon,#chatgpt-mermaid-\_r_5p2\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ .rough-node .label text,#chatgpt-mermaid-\_r_5p2\_ .node .label text,#chatgpt-mermaid-\_r_5p2\_ .image-shape .label,#chatgpt-mermaid-\_r_5p2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5p2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ .rough-node .label,#chatgpt-mermaid-\_r_5p2\_ .node .label,#chatgpt-mermaid-\_r_5p2\_ .image-shape .label,#chatgpt-mermaid-\_r_5p2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5p2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5p2\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5p2\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5p2\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5p2\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5p2\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5p2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5p2\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5p2\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5p2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5p2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5p2\_ .icon-shape,#chatgpt-mermaid-\_r_5p2\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5p2\_ .icon-shape p,#chatgpt-mermaid-\_r_5p2\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5p2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5p2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5p2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5p2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5p2\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5p2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5p2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5p2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5p2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5p2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5p2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5p2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5p2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5p2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ .node rect,#chatgpt-mermaid-\_r_5p2\_ .node circle,#chatgpt-mermaid-\_r_5p2\_ .node ellipse,#chatgpt-mermaid-\_r_5p2\_ .node polygon,#chatgpt-mermaid-\_r_5p2\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5p2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5p2\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5p2\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5p2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5p2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Allocation pressure orcollection triggerSelect collection scopeCoordinate managed threadsuspensionEnumerate rootsTrace reachable objectsProcess special handles andfinalizationPlan reclamation andrelocationCompacting collection?Update references andrelocate objectsSweep reclaimable spaceUpdate heap metadata andbudgetsResume suspendedexecutionYesNo

This represents a simplified blocking collection. Background collections divide and overlap some phases differently.

### **5.2 Marking**

A conceptual graph traversal:

```python
def mark(roots, references):
    live = set()
    pending = list(roots)

    while pending:
        obj = pending.pop()

        if obj in live:
            continue

        live.add(obj)
        pending.extend(references.get(obj, ()))

    return live
```

For a simple graph:

\\[ T\_{mark}=O(|V\_{live}|+|E\_{live}|) \\]

Root enumeration and remembered-set scanning add further work.

CoreCLR uses specialized data structures and algorithms rather than Python sets and lists.

### **5.3 Mark-sweep**

A mark-sweep collector identifies unreachable objects and makes their storage available for future allocations.

Sweeping avoids moving live objects, but can leave free spaces between them.

### **5.4 Mark-compact**

Compaction attempts to consolidate surviving objects and create larger contiguous free areas.

Compaction can improve allocation efficiency and sometimes locality, but moving live objects consumes memory bandwidth and requires reference updates.

### **5.5 Forwarding information**

If object B moves from address `0x2000` to `0x1800`, references to B must be updated.

A conceptual relocation mapping is:

```plaintext
Old address    New address
0x1000         0x1000
0x2000         0x1800
0x5000         0x2000
```

Actual CoreCLR compaction uses implementation-specific relocation planning and metadata. It should not be assumed to maintain a simple dictionary of every moved object.

### **5.6 Fragmentation and pinned objects**

The presence of pinned objects can prevent complete consolidation of free space.

A workload may therefore experience heap expansion even when considerable free memory exists in fragmented form.

### **5.7 Root enumeration and stack maps**

The GC cannot safely treat every machine word as an object reference.

RyuJIT emits metadata describing the locations of managed references at relevant execution points.

These locations may include CPU registers and stack slots.

```plaintext
Instruction location: illustrative offset 0x42

Register RAX: managed reference
Register RBX: integer
Stack slot -16: managed reference
Stack slot -24: non-reference value
```

The GC uses this information to identify live references and update them if objects move.

### **5.8 GC-safe points and interruptibility**

A safe point is an execution location at which the runtime can reliably identify managed references and coordinate collection.

CoreCLR distinguishes interruptible and partially interruptible execution using JIT-generated GC information and runtime coordination mechanisms.

Managed threads may cooperate with suspension through polling, call boundaries and other runtime mechanisms.

Not every arbitrary native instruction is a valid managed GC suspension point.

### **5.9 Cooperative and preemptive GC modes**

CoreCLR threads can transition between execution modes relevant to garbage collection.

Managed execution commonly operates in cooperative mode, where the thread must cooperate with GC suspension.

During appropriate native execution, a thread can enter preemptive mode, allowing the GC to proceed without treating arbitrary unmanaged code as ordinary managed execution.

These GC modes are not equivalent to operating-system preemptive scheduling.

### **5.10 Collection cost model**

A useful conceptual model is:

\\[ T\_{GC}\approx T\_{suspend}+T\_{roots}+T\_{mark} +T\_{plan}+T\_{relocate}+T\_{sweep}+T\_{resume} \\]

Not every collection executes all phases in the same manner.

Background phases may overlap application execution, and parallel GC workers can perform work concurrently.

## **6. Generational GC, write barriers and concurrency**

### **6.1 The old-to-young reference problem**

Suppose a Gen 2 object references a newly allocated Gen 0 object.

If the GC collects only Gen 0, it must still discover relevant references originating from older objects.

Scanning the entire Gen 2 heap during every Gen 0 collection would undermine generational collection efficiency.

### **6.2 Generational invariant**

For a collected generation \\(Y\\) and uncollected older objects \\(O\\):

\\[ \forall(o,y)\in E,\quad o\in O,\ y\in Y \\]

Every relevant old-to-young reference must be discoverable during collection.

Remembered-set mechanisms preserve this invariant.

### **6.3 Write barriers**

Consider:

```csharp
account.LastPayment = new Payment();
```

The JIT may generate a reference store accompanied by a GC write barrier.

Conceptual pseudocode:

```plaintext
store_reference(destination, value)

if reference_requires_tracking(destination, value):
    mark_card_containing(destination)
```

A write barrier records information needed by the collector.

It is not necessarily equivalent to a CPU memory fence, although particular implementations may require ordering guarantees.

### **6.4 Card tables**

A card table represents heap address ranges using compact metadata.

A dirty card indicates that a range requires examination. It does not identify one exact reference.

Actual card size, metadata layout and barrier implementation are architecture- and runtime-dependent.

### **6.5 Write barrier overhead**

Reference-heavy data structures can generate substantial write-barrier traffic.

```csharp
Payment[] payments = new Payment[100_000];

for (int i = 0; i < payments.Length; i++)
{
    payments[i] = new Payment();
}
```

This involves both object allocation and managed-reference stores.

A reference-free numeric value-type array does not require the same reference-store tracking.

However, structs containing managed references still require appropriate GC tracking.

### **6.6 Concurrent marking**

Concurrent marking allows some tracing work to overlap application execution.

The difficulty is that application threads can mutate the object graph while marking proceeds.

A collector must preserve correctness despite references being created, overwritten or removed during tracing.

The classic tri-color model is useful for understanding this:

| Color | Conceptual state                 |
| ----- | -------------------------------- |
| White | Not yet discovered               |
| Grey  | Discovered but not fully scanned |
| Black | Scanned                          |

Concurrent collectors use appropriate barrier and rescan strategies to prevent reachable objects from being incorrectly reclaimed.

This is a general theoretical model, not a claim that CoreCLR uses one particular textbook tri-color implementation unchanged.

### **6.7 Blocking versus background GC**

Background GC primarily allows portions of Gen 2 collection to execute concurrently with application threads.

It does not eliminate all suspension intervals.

Foreground young-generation collections may occur while a background Gen 2 collection is in progress.

### **6.8 Workstation GC versus server GC**

| Dimension           | Workstation GC                      | Server GC                        |
| ------------------- | ----------------------------------- | -------------------------------- |
| Primary orientation | General and client workloads        | High-throughput server workloads |
| Heap organization   | Generally one managed GC heap       | Multiple heaps where applicable  |
| Collection workers  | Workstation collection architecture | Parallel server GC workers       |
| Memory footprint    | Often smaller                       | Can be larger                    |
| CPU scaling         | Suitable for many workloads         | Designed for greater parallelism |
| Background GC       | Supported configurations            | Supported configurations         |
| Best choice         | Workload dependent                  | Workload dependent               |

Server GC is not automatically superior for every ASP.NET Core service.

A container with limited CPU quota and memory may perform better with a different configuration.

### **6.9 Server GC heap balancing**

\#chatgpt-mermaid-\_r_5q5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5q5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5q5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5q5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5q5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5q5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5q5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5q5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5q5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5q5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5q5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5q5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5q5\_ p{margin:0;}#chatgpt-mermaid-\_r_5q5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5q5\_ .label text,#chatgpt-mermaid-\_r_5q5\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ .node rect,#chatgpt-mermaid-\_r_5q5\_ .node circle,#chatgpt-mermaid-\_r_5q5\_ .node ellipse,#chatgpt-mermaid-\_r_5q5\_ .node polygon,#chatgpt-mermaid-\_r_5q5\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ .rough-node .label text,#chatgpt-mermaid-\_r_5q5\_ .node .label text,#chatgpt-mermaid-\_r_5q5\_ .image-shape .label,#chatgpt-mermaid-\_r_5q5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5q5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ .rough-node .label,#chatgpt-mermaid-\_r_5q5\_ .node .label,#chatgpt-mermaid-\_r_5q5\_ .image-shape .label,#chatgpt-mermaid-\_r_5q5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5q5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5q5\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5q5\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5q5\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5q5\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5q5\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5q5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5q5\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5q5\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5q5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5q5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5q5\_ .icon-shape,#chatgpt-mermaid-\_r_5q5\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5q5\_ .icon-shape p,#chatgpt-mermaid-\_r_5q5\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5q5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5q5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5q5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5q5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5q5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5q5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5q5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5q5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5q5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5q5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5q5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5q5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ .node rect,#chatgpt-mermaid-\_r_5q5\_ .node circle,#chatgpt-mermaid-\_r_5q5\_ .node ellipse,#chatgpt-mermaid-\_r_5q5\_ .node polygon,#chatgpt-mermaid-\_r_5q5\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5q5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5q5\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5q5\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5q5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5q5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application threadsServer GC heap 0Server GC heap 1Server GC heap NGC worker 0GC worker 1GC worker NCollection coordination

Server GC can distribute allocation and collection work across multiple heaps.

The runtime may balance allocation pressure and adjust heap organization based on available processors, memory limits and implementation policy.

Do not assume that the number of GC heaps always equals the number of physical CPU cores.

## **7. Object lifetime, resource ownership and memory-efficient C#**

### **7.1 Finalization**

A finalizer provides a runtime-managed fallback mechanism for certain cleanup requirements.

```csharp
class NativeResource
{
    ~NativeResource()
    {
        // Fallback cleanup.
    }
}
```

Finalizable objects require additional lifecycle handling.

\#chatgpt-mermaid-\_r_5qb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5qb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5qb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5qb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5qb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5qb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5qb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5qb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5qb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5qb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5qb\_ p{margin:0;}#chatgpt-mermaid-\_r_5qb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5qb\_ .label text,#chatgpt-mermaid-\_r_5qb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ .node rect,#chatgpt-mermaid-\_r_5qb\_ .node circle,#chatgpt-mermaid-\_r_5qb\_ .node ellipse,#chatgpt-mermaid-\_r_5qb\_ .node polygon,#chatgpt-mermaid-\_r_5qb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ .rough-node .label text,#chatgpt-mermaid-\_r_5qb\_ .node .label text,#chatgpt-mermaid-\_r_5qb\_ .image-shape .label,#chatgpt-mermaid-\_r_5qb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5qb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ .rough-node .label,#chatgpt-mermaid-\_r_5qb\_ .node .label,#chatgpt-mermaid-\_r_5qb\_ .image-shape .label,#chatgpt-mermaid-\_r_5qb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5qb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5qb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5qb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5qb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5qb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5qb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5qb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5qb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5qb\_ .icon-shape,#chatgpt-mermaid-\_r_5qb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5qb\_ .icon-shape p,#chatgpt-mermaid-\_r_5qb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5qb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5qb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5qb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5qb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5qb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5qb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5qb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5qb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5qb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5qb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ .node rect,#chatgpt-mermaid-\_r_5qb\_ .node circle,#chatgpt-mermaid-\_r_5qb\_ .node ellipse,#chatgpt-mermaid-\_r_5qb\_ .node polygon,#chatgpt-mermaid-\_r_5qb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5qb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5qb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5qb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5qb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Allocate finalizable objectRegister for finalizationObject becomes otherwiseunreachableGC identifies finalizationrequirementObject made reachable forfinalizationFinalizer thread executescleanupObject resurrected?Eligible for later reclamationObject remains reachableNoYes

Finalization is nondeterministic. A finalizer is not guaranteed to execute promptly or during every process-termination scenario.

### **7.2 Finalization queues**

Conceptually, the runtime tracks finalizable objects and makes objects requiring finalization available to the finalizer thread.

An otherwise unreachable finalizable object can survive collection until its finalizer has executed and subsequent reclamation becomes possible.

This can increase object lifetime and promotion pressure.

Avoid implementing finalizers directly when an appropriate `SafeHandle` can encapsulate the unmanaged resource.

### **7.3 Resurrection**

```csharp
class Resurrectable
{
    public static Resurrectable? Saved;

    ~Resurrectable()
    {
        Saved = this;
    }
}
```

The finalizer makes the object reachable again through a static field.

This is called resurrection.

It complicates object lifetime and resource state. A resurrected object does not ordinarily receive another finalization automatically unless re-registered.

Resurrection is generally inappropriate for ordinary banking application objects.

### **7.4 IDisposable**

```csharp
using var connection = new SqlConnection(
    connectionString);

await connection.OpenAsync(cancellationToken);

// Execute authorized database operations.
```

`Dispose` provides deterministic resource-lifecycle behavior when correctly invoked.

For a pooled database connection, disposal typically returns the underlying connection to its pool rather than requiring immediate physical socket closure.

The managed connection object itself remains subject to garbage collection.

### **7.5 IAsyncDisposable**

```csharp
await using var transaction =
    await connection.BeginTransactionAsync(
        cancellationToken);

// Execute transaction work.

await transaction.CommitAsync(
    cancellationToken);
```

`IAsyncDisposable` allows asynchronous cleanup.

Disposal must not be confused with successful financial commit. Transaction outcome must be determined using the appropriate database and business semantics.

### **7.6 SafeHandle**

`SafeHandle` encapsulates native handles with controlled release behavior.

It is particularly useful for:

| Resource                     | Ownership requirement                         |
| ---------------------------- | --------------------------------------------- |
| Native file handle           | Close exactly once                            |
| Native cryptographic context | Release through correct native API            |
| Unmanaged library handle     | Respect library lifetime                      |
| OS synchronization handle    | Release safely                                |
| Native memory ownership      | Use matching allocation and release mechanism |

Prefer existing framework-provided safe handle types where available.

### **7.7 GC handles**

| Handle type           | Behavior                                               |
| --------------------- | ------------------------------------------------------ |
| Normal                | Keeps target strongly reachable                        |
| Pinned                | Keeps target reachable and prevents relocation         |
| Weak                  | Does not ordinarily keep target alive                  |
| WeakTrackResurrection | Can track target through finalization-related lifetime |
| Dependent handle      | Conditional reachability relationship                  |

Example:

```csharp
using System.Runtime.InteropServices;

GCHandle handle = GCHandle.Alloc(
    buffer,
    GCHandleType.Pinned);

try
{
    IntPtr address = handle.AddrOfPinnedObject();

    // Use address within its valid lifetime.
}
finally
{
    handle.Free();
}
```

Failing to free a strong or pinned handle can cause a managed-memory leak.

### **7.8 Weak references**

```csharp
var reference = new WeakReference<Payment>(
    payment);

if (reference.TryGetTarget(out Payment? target))
{
    Process(target);
}
```

A weak reference allows access to an object without independently keeping it alive.

Weak references are not a substitute for explicit cache capacity, expiration or financial consistency policies.

### **7.9 Dependent handles and ConditionalWeakTable**

```csharp
using System.Runtime.CompilerServices;

var metadata =
    new ConditionalWeakTable<Payment, PaymentMetadata>();
```

A conditional weak table associates metadata with an object without ordinarily extending the key's lifetime merely because it is present in the table.

Dependent-handle semantics are more subtle than ordinary weak references because the value's reachability depends on the key's reachability.

### **7.10 Unmanaged memory pressure**

```csharp
IntPtr pointer = Marshal.AllocHGlobal(bytes);

GC.AddMemoryPressure(bytes);

try
{
    // Use native memory.
}
finally
{
    Marshal.FreeHGlobal(pointer);
    GC.RemoveMemoryPressure(bytes);
}
```

Memory-pressure APIs inform the GC about significant unmanaged memory associated with managed objects.

They do not allocate or free that native memory.

Calls must accurately represent the unmanaged ownership lifecycle. They should not be added indiscriminately to ordinary managed allocations.

### **7.11 ArrayPool**

```csharp
using System.Buffers;

byte[] buffer =
    ArrayPool<byte>.Shared.Rent(16_384);

try
{
    Span<byte> payload =
        buffer.AsSpan(0, 16_384);

    ProcessPaymentPayload(payload);
}
finally
{
    ArrayPool<byte>.Shared.Return(
        buffer,
        clearArray: true);
}
```

Pooling changes the allocation pattern.

A pool may retain buffers after the application returns them.

Consequently, reduced allocation rate does not necessarily imply reduced RSS.

### **7.12 MemoryPool and asynchronous ownership**

```csharp
using IMemoryOwner<byte> owner =
    MemoryPool<byte>.Shared.Rent(4096);

Memory<byte> buffer = owner.Memory[..4096];

await stream.ReadExactlyAsync(
    buffer,
    cancellationToken);

Process(buffer.Span);
```

The owner must remain valid until every consumer finishes accessing the memory.

For asynchronous socket operations, premature buffer return can cause corruption or cross-request information disclosure.

### **7.13 Span and stackalloc**

```csharp
Span<byte> header = stackalloc byte[32];

header.Clear();

EncodeHeader(header);
```

Small bounded stack allocations can avoid managed heap allocation.

They do not eliminate stack-memory consumption.

Never use an unbounded externally supplied size for `stackalloc`, and avoid repeated large stack allocations inside loops.

### **7.14 Common managed-memory leak patterns**

| Pattern                     | Retaining reference                              |
| --------------------------- | ------------------------------------------------ |
| Unbounded cache             | Singleton dictionary                             |
| Event subscription leak     | Long-lived publisher                             |
| Timer leak                  | Timer callback and captured state                |
| Background task leak        | Task or continuation graph                       |
| Unbounded message queue     | Queued payloads                                  |
| Database result retention   | Materialized collections                         |
| Dependency injection misuse | Singleton retaining scoped state                 |
| GCHandle leak               | Runtime handle table                             |
| Buffer pool misuse          | Outstanding owner or excessive retained capacity |
| Assembly unload failure     | References into collectible load context         |

The diagnostic question is not simply "What allocated this object?"

It is also **"What is keeping this object alive?"**

## **8. GC configuration, latency modes and cross-platform comparison**

### **8.1 GC latency modes**

`System.Runtime.GCSettings.LatencyMode` exposes supported GC latency policies.

| Mode                | General objective                                                   |
| ------------------- | ------------------------------------------------------------------- |
| Batch               | Favor throughput-oriented collection behavior                       |
| Interactive         | Balance responsiveness and throughput                               |
| LowLatency          | Temporarily reduce certain intrusive collections                    |
| SustainedLowLatency | Longer periods of reduced blocking full collections where supported |
| NoGCRegion          | Represents an active no-GC region                                   |

Availability and behavior depend on the collector configuration.

Low-latency modes do not guarantee that collections or application pauses will never occur.

### **8.2 Sustained low latency**

```csharp
using System.Runtime;

GCLatencyMode previous =
    GCSettings.LatencyMode;

try
{
    GCSettings.LatencyMode =
        GCLatencyMode.SustainedLowLatency;

    ExecuteBoundedCriticalWork();
}
finally
{
    GCSettings.LatencyMode = previous;
}
```

Latency-mode changes affect the process's GC behavior rather than just one request.

Do not repeatedly change process-wide GC policy independently from concurrent payment handlers.

### **8.3 No-GC regions**

```csharp
bool entered =
    GC.TryStartNoGCRegion(
        16 * 1024 * 1024,
        disallowFullBlockingGC: true);

if (entered)
{
    try
    {
        ExecuteBoundedWork();
    }
    finally
    {
        GC.EndNoGCRegion();
    }
}
```

A no-GC region requires sufficient memory and disciplined allocation.

Starting one can fail. Exceeding its constraints or otherwise ending the region unexpectedly can make `EndNoGCRegion` throw.

Production code must coordinate ownership and handle these outcomes.

A no-GC region does not prevent operating-system scheduling delays, network waiting, database blocking or native-memory pressure.

### **8.4 Explicit collection**

```csharp
GC.Collect(
    2,
    GCCollectionMode.Forced,
    blocking: true,
    compacting: true);
```

Explicit full collection can be useful in controlled experiments.

It is usually inappropriate to invoke it after every payment request or database query.

The collector normally has better visibility into allocation budgets and collection policy than an arbitrary application-level timer.

### **8.5 LOH compaction**

```csharp
using System.Runtime;

GCSettings.LargeObjectHeapCompactionMode =
    GCLargeObjectHeapCompactionMode.CompactOnce;

GC.Collect(
    2,
    GCCollectionMode.Forced,
    blocking: true,
    compacting: true);
```

This requests LOH compaction at an appropriate full blocking collection.

Potential benefits must be weighed against the cost of moving large live objects.

### **8.6 Runtime configuration**

Representative `runtimeconfig.json` configuration:

```json
{
  "runtimeOptions": {
    "configProperties": {
      "System.GC.Server": true,
      "System.GC.Concurrent": true,
      "System.GC.HeapHardLimitPercent": 60
    }
  }
}
```

Representative environment variables:

```bash
DOTNET_gcServer=1
DOTNET_gcConcurrent=1
DOTNET_GCHeapHardLimit=10000000
```

The final value is hexadecimal and represents 256 MiB.

For GC settings involving numeric environment variables, verify the documented number format. JSON runtime configuration and environment variables do not necessarily use identical numeric representations.

### **8.7 Requested versus effective configuration**

```csharp
Console.WriteLine(
    GCSettings.IsServerGC);

Console.WriteLine(
    GCSettings.LatencyMode);

var info = GC.GetGCMemoryInfo();

Console.WriteLine(
    info.TotalAvailableMemoryBytes);
```

These APIs expose useful observed runtime information.

However:

- `IsServerGC` verifies the effective server/workstation mode.
- `LatencyMode` exposes the current latency policy.
- `GCMemoryInfo.Concurrent` describes the reported collection, not a universal background-GC configuration flag.
- `TotalAvailableMemoryBytes` provides the collector's reported available-memory value, not independent proof of every configured limit.

### **8.8 Container memory limits**

A GC heap hard limit is not a total process memory limit.

**Illustrative 1 GiB container memory budget**

600 MiB

200

GC heap budget

600 MiB

Native allocations and libraries

200 MiB

Stacks, code and other memory

100 MiB

Operational headroom

124 MiB

Illustrative capacity budget, not a direct decomposition of measured RSS or cgroup memory.

A useful engineering constraint is:

\\[ M\_{GC}+M\_{native}+M\_{other}+M\_{headroom} \leq M\_{container} \\]

Actual cgroup accounting can include page cache and other charged memory. Measure the relevant operating-system metrics rather than relying exclusively on this simplified equation.

### **8.9 CPU quotas and GC**

A container may see many logical processors while being constrained by a much smaller CPU quota.

Parallel GC workers compete with application threads for available execution capacity.

Potential consequences include:

| Constraint               | Possible impact                       |
| ------------------------ | ------------------------------------- |
| Small CPU quota          | Longer collection duration            |
| CPU throttling           | Delayed GC and application execution  |
| Too many active heaps    | Higher memory footprint               |
| Large live set           | Increased tracing and relocation work |
| High allocation pressure | Frequent collection                   |
| Low memory headroom      | Increased collection pressure or OOM  |

### **8.10 NUMA interactions**

On a NUMA system, accessing memory attached to a remote NUMA node can cost more than accessing local memory.

Server GC heap placement, worker affinity and application allocation patterns can influence memory locality.

Moving objects or scanning large cross-node object graphs can consume interconnect bandwidth.

These effects must be verified using the actual host topology and runtime configuration.

### **8.11 Cross-runtime memory management**

| System         | Primary memory-management mechanism                  | Main optimization objective                           |
| -------------- | ---------------------------------------------------- | ----------------------------------------------------- |
| CoreCLR        | Generational tracing GC                              | Managed allocation, reclamation and execution balance |
| JVM G1         | Region-based generational collection                 | Balanced throughput and pause targets                 |
| JVM ZGC        | Highly concurrent tracing and relocation             | Low collection pause times                            |
| JVM Shenandoah | Concurrent collection and compaction                 | Reduced pause duration                                |
| CPython        | Reference counting plus cyclic GC in standard builds | Object lifetime management                            |
| C/C++          | Explicit ownership, RAII and allocators              | Predictable resource ownership and memory control     |
| SQL Server     | Memory managers, caches, buffer pools and grants     | Database workload execution                           |
| PostgreSQL     | Memory contexts and shared buffers                   | Query/session memory lifecycle and data caching       |

Database buffer pools are not equivalent to tracing garbage collectors.

A database buffer manager can evict an unpinned page even when its contents remain logically part of a database. A tracing GC reclaims managed objects based on runtime reachability and special lifetime rules.

### **8.12 Correlation with Lessons 59–63**

| Previous lesson             | GC connection                                          |
| --------------------------- | ------------------------------------------------------ |
| 59 — End-to-end performance | GC CPU demand, pauses and queue amplification          |
| 60 — Operating system       | Virtual memory, page faults, RSS and CPU scheduling    |
| 61 — CPU and memory         | Cache locality, memory bandwidth and NUMA              |
| 62 — Network                | Pinned buffers, pooled memory and socket ownership     |
| 63 — CLR internals          | Object layout, boxing, JIT metadata and write barriers |

GC engineering is therefore a cross-layer discipline rather than an isolated memory-management topic.

## **9. Build from scratch — BankPerf v0.6**

### **9.1 Actual implementation and verification**

The actual BankPerf v0.5 archive was available and extracted. Its complete inherited regression suite was executed before implementation.

## **BankPerf v0.6**

Managed garbage-collection laboratory

Download complete BankPerf v0.6 source package

Inherited regression

# **46/46**

1.896 seconds

Complete regression

# **60/60**

2.823 seconds

Inherited files preserved

# **35/35**

Executed managed GC trials

# **0**

.NET unavailable

**Environment blocker:** the current execution environment still has no discoverable `dotnet` executable. The inherited RuntimeLab project and the new GcLab project therefore remain uncompiled and unexecuted.

The Python orchestration, capability detection, actual subprocess tests and complete regression suite were executed successfully.

No CLR or GC benchmark measurements have been fabricated.

### **9.2 Implementation architecture**

\#chatgpt-mermaid-\_r_5u3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5u3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5u3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5u3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5u3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5u3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5u3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5u3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5u3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5u3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5u3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5u3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5u3\_ p{margin:0;}#chatgpt-mermaid-\_r_5u3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5u3\_ .label text,#chatgpt-mermaid-\_r_5u3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ .node rect,#chatgpt-mermaid-\_r_5u3\_ .node circle,#chatgpt-mermaid-\_r_5u3\_ .node ellipse,#chatgpt-mermaid-\_r_5u3\_ .node polygon,#chatgpt-mermaid-\_r_5u3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ .rough-node .label text,#chatgpt-mermaid-\_r_5u3\_ .node .label text,#chatgpt-mermaid-\_r_5u3\_ .image-shape .label,#chatgpt-mermaid-\_r_5u3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5u3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ .rough-node .label,#chatgpt-mermaid-\_r_5u3\_ .node .label,#chatgpt-mermaid-\_r_5u3\_ .image-shape .label,#chatgpt-mermaid-\_r_5u3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5u3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5u3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5u3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5u3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5u3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5u3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5u3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5u3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5u3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5u3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5u3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5u3\_ .icon-shape,#chatgpt-mermaid-\_r_5u3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5u3\_ .icon-shape p,#chatgpt-mermaid-\_r_5u3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5u3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5u3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5u3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5u3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5u3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5u3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5u3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5u3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5u3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5u3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5u3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5u3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5u3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5u3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ .node rect,#chatgpt-mermaid-\_r_5u3\_ .node circle,#chatgpt-mermaid-\_r_5u3\_ .node ellipse,#chatgpt-mermaid-\_r_5u3\_ .node polygon,#chatgpt-mermaid-\_r_5u3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5u3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5u3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5u3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5u3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5u3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Actual BankPerf v0.5BankPerf v0.6Inherited runtime capabilitycollectorNew GC orchestratorC# GcLab projectdotnet available?Explicit unavailable reportAttempt inheritedRuntimeLab validationBuild GcLabFresh managed benchmarkprocessesStructured GC and memorymeasurementsIndependent validationBenchmark reportNoYes

### **9.3 New package files**

The archive contains 43 files: 35 unchanged inherited files and eight new files.

| File                 | Responsibility                                |
| -------------------- | --------------------------------------------- |
| `gc_lab.py`          | GC experiment orchestration and validation    |
| `GcLab/GcLab.csproj` | .NET 8 project                                |
| `GcLab/Program.cs`   | Managed allocation and GC workloads           |
| `test_gc_lab.py`     | Fourteen new regression tests                 |
| `gc-benchmarks.json` | Actual capability and execution-status report |
| `baseline-v06.txt`   | Inherited regression evidence                 |
| `regression-v06.txt` | Complete regression evidence                  |
| `README-v06.md`      | Reproduction instructions and limitations     |

### **9.4 Implemented benchmark modes**

| Mode        | Workload                                          | Investigation                  |
| ----------- | ------------------------------------------------- | ------------------------------ |
| `short`     | Repeated short-lived byte arrays                  | Allocation pressure            |
| `retained`  | Retain every allocated array                      | Live-set growth                |
| `mixed`     | Retain every tenth array                          | Mixed lifetimes                |
| `reference` | Escaping reference records                        | Reference-type allocation      |
| `value`     | Numeric value records                             | Value-type processing          |
| `boxed`     | Escaping boxed integers                           | Boxing allocation              |
| `large`     | Arrays of at least 85,000 payload bytes           | LOH-oriented allocation        |
| `pinned`    | Explicitly pinned arrays                          | POH-oriented allocation        |
| `pool`      | Rent, use and clear-return buffers                | Allocation reduction and reuse |
| `collect`   | Array workload followed by forced full collection | Controlled collection          |

All ten modes exist in the supplied C# source.

The `reference`, `value` and `boxed` cases operate on numeric records and do not use the configurable array payload size.

### **9.5 Workload bounds**

| Parameter                        | Limit           |
| -------------------------------- | --------------- |
| Operations per process           | 1–100,000       |
| Requested payload size           | 1–131,072 bytes |
| Cumulative modeled payload bound | 128 MiB         |
| Repetitions                      | 1–5             |
| Default repetitions              | 3               |
| Build timeout                    | 120 seconds     |
| Trial timeout                    | 30 seconds      |

The 128 MiB payload bound is not a guarantee of maximum process memory. Object headers, collection structures, list capacity, pool retention and native runtime memory add overhead.

### **9.6 Actual Python configuration validation**

```python
def validate(mode, n, size):
    if (
        mode not in MODES
        or type(n) is not int
        or type(size) is not int
        or not 1 <= n <= 100000
        or not 1 <= size <= 131072
        or n * (
            max(size, 85000)
            if mode == "large"
            else size
        ) > 134217728
    ):
        raise ValueError("bounds")
```

The validator rejects oversized workloads, invalid modes and invalid numeric types.

The C# program independently enforces corresponding bounds.

### **9.7 Actual managed workload logic**

The following is a formatted excerpt of the implemented allocation loop.

```csharp
for (int i = 0; i < n; i++)
{
    byte x = (byte)(i % 251 + 1);

    long result;

    if (mode == "value")
    {
        var row = new ValueRow(x);
        result = row.Amount;
    }
    else if (mode == "reference")
    {
        var row = new RefRow(x);
        sink = row;
        result = row.Amount;
    }
    else if (mode == "boxed")
    {
        object box = (long)x;
        sink = box;
        result = (long)box;
    }
    else if (mode == "pool")
    {
        byte[] b =
            ArrayPool<byte>.Shared.Rent(length);

        try
        {
            b[0] = x;
            result = b[0];
        }
        finally
        {
            ArrayPool<byte>.Shared.Return(
                b, true);
        }
    }
    else
    {
        byte[] b = mode == "pinned"
            ? GC.AllocateArray<byte>(
                length, pinned: true)
            : new byte[length];

        b[0] = x;
        result = b[0];

        sink = b;

        if (
            mode == "retained"
            || (mode == "mixed" && i % 10 == 0)
        )
        {
            retained.Add(b);
        }
    }

    sum = checked(sum + result);
}
```

The static `sink` retains the latest escaping object. This reduces the likelihood of complete allocation elimination.

The retained and mixed cases additionally maintain references in a list.

### **9.8 Object lifetime differences**

The actual mixed workload retains one array out of every ten.

It is a deterministic retention pattern, not a statistically calibrated production object-lifetime distribution.

### **9.9 Independent checksum**

The numeric sequence repeats integers from 1 through 251.

For:

\\[ n=251q+r \\]

The expected checksum is:

\\[ S(n)=q\frac{251(252)}{2} +\frac{r(r+1)}{2} \\]

The Python orchestrator reuses the independent checksum implementation from BankPerf v0.5.

For the default 1,000-operation cases:

\\[ q=3,\quad r=247 \\]

\\[ S=3(31626)+30628 \\]

\\[ S=125506 \\]

All successful default trials must produce this value.

The checksum validates numeric work, not object lifetime, actual collection behavior or financial transaction durability.

### **9.10 Retention validation**

The expected retained-object count is:

\\[ R(n)= \begin{cases} n & \text{retained}\\\ \lceil n/10\rceil & \text{mixed}\\\ 0 & \text{other modes} \end{cases} \\]

For 1,000 operations:

| Mode        | Expected retained list entries |
| ----------- | ------------------------------ |
| Short-lived | 0                              |
| Retained    | 1,000                          |
| Mixed       | 100                            |

This count excludes the static sink and runtime or pool-held references.

### **9.11 Actual allocation measurement**

```csharp
long allocated =
    GC.GetAllocatedBytesForCurrentThread();

long start = Stopwatch.GetTimestamp();

// Execute measured workload.

long end = Stopwatch.GetTimestamp();

long bytes =
    GC.GetAllocatedBytesForCurrentThread()
    - allocated;
```

This measures managed allocation attributed to the executing thread.

It does not measure:

- Total allocation across all threads.
- Unmanaged allocation.
- Current live heap.
- Physical memory usage.
- Exact allocation cost of each individual object.

### **9.12 Collection-count measurement**

```csharp
int[] before = Enumerable.Range(0, 3)
    .Select(GC.CollectionCount)
    .ToArray();

// Execute measured workload.

int[] counts = Enumerable.Range(0, 3)
    .Select(g =>
        GC.CollectionCount(g) - before[g])
    .ToArray();
```

Generation counts overlap.

A full collection also includes younger generations. Therefore, adding Gen 0, Gen 1 and Gen 2 counts does not produce the number of distinct GC events.

### **9.13 GCMemoryInfo measurements**

```csharp
var info = GC.GetGCMemoryInfo();
```

The implementation records:

| Output field             | Runtime source                      |
| ------------------------ | ----------------------------------- |
| `heap_bytes`             | `HeapSizeBytes`                     |
| `fragmented_bytes`       | `FragmentedBytes`                   |
| `committed_bytes`        | `TotalCommittedBytes`               |
| `gc_index`               | `Index`                             |
| `promoted_bytes`         | `PromotedBytes`                     |
| `pinned_objects`         | `PinnedObjectsCount`                |
| `concurrent`             | `Concurrent`                        |
| `available_bytes`        | `TotalAvailableMemoryBytes`         |
| `managed_estimate_bytes` | `GC.GetTotalMemory(false)`          |
| `rss_before`             | Process working set before workload |
| `rss_after`              | Process working set after workload  |

`GCMemoryInfo` describes the relevant reported GC snapshot. That snapshot can predate the measured workload, especially if no collection occurred during it.

The reported pinned-object count is not a count of every pinned allocation performed by the benchmark.

### **9.14 Explicit collection experiment**

The `collect` mode executes:

```csharp
GC.Collect(
    2,
    GCCollectionMode.Forced,
    true,
    true);
```

The measured elapsed time includes this collection.

This provides a controlled workload-plus-collection experiment, not an isolated GC pause benchmark.

### **9.15 Measurement boundaries**

The current project uses fresh processes and does not perform an explicit warm-up phase.

Consequently, eventual measurements can include first-use JIT and initialization costs.

### **9.16 Structured result validation**

The Python parser validates:

| Validation          | Requirement                           |
| ------------------- | ------------------------------------- |
| Workload identity   | Expected mode and input configuration |
| Operation count     | Exact expected integer count          |
| Checksum            | Independent expected result           |
| Retained count      | Expected deterministic list count     |
| Timing              | Finite and positive                   |
| Allocation          | Nonnegative integer                   |
| Collection counters | Three nonnegative integers            |
| Memory fields       | Nonnegative integers                  |
| Fragmentation       | Cannot exceed reported heap size      |
| Runtime mode fields | Appropriate boolean and string types  |

These validations prevent malformed or inconsistent results from being accepted as successful managed measurements.

They do not independently prove the runtime's reported internal behavior.

## **10. Controlled garbage-collection experiments**

### **10.1 Actual capability detection**

The environment collector was executed during this lesson.

| Capability                     | Actual result     |
| ------------------------------ | ----------------- |
| Operating system               | Linux             |
| Kernel                         | 6.18.64           |
| Architecture                   | x86-64            |
| Python                         | 3.13.5            |
| `dotnet` executable            | Not found         |
| SDK enumeration                | Unavailable       |
| Runtime enumeration            | Unavailable       |
| Targeting-pack verification    | Unavailable       |
| dotnet-counters                | Not found on PATH |
| dotnet-trace                   | Not found on PATH |
| dotnet-dump                    | Not found on PATH |
| perf                           | Not found on PATH |
| Inherited RuntimeLab execution | Unavailable       |
| New GcLab execution            | Unavailable       |

The actual report is available here: gc-benchmarks.json.

Its execution status is:

```json
{
  "measurements": [],
  "repeats": 3,
  "status": "unavailable",
  "reason": "dotnet executable not found",
  "inherited_runtime_status": "unavailable"
}
```

### **10.2 Planned experiment matrix**

The default harness contains ten benchmark modes and three additional allocation-size configurations.

It requests four GC configurations:

| Configuration | Server GC | Background GC | Requested heap limit   |
| ------------- | --------- | ------------- | ---------------------- |
| A             | Disabled  | Enabled       | No additional override |
| B             | Enabled   | Enabled       | No additional override |
| C             | Disabled  | Disabled      | No additional override |
| D             | Disabled  | Enabled       | 256 MiB                |

The default matrix attempts:

\\[ 13\times4\times3=156\ trials \\]

These are planned managed trials, not completed trials.

Existing environment variables can affect the effective configuration. The report records requested settings and available observed runtime information.

### **10.3 Experiment A — short-lived versus retained objects**

Default array payload:

\\[ 1000\times256=256000\ bytes \\]

| Mode        | Cumulative payload requested | Retained-list payload |
| ----------- | ---------------------------- | --------------------- |
| Short-lived | 256,000 B                    | 0 B                   |
| Mixed       | 256,000 B                    | 25,600 B              |
| Retained    | 256,000 B                    | 256,000 B             |

The table excludes object headers, list overhead and the static sink.

These are exact workload-design calculations, not measured heap occupancy.

Requested payload

Retained-list payload

0 KB70 KB140 KB210 KB280 KBShort-livedMixedRetained

The intended experiment investigates how identical requested allocation volumes can produce different live sets and promotion behavior.

### **10.4 Experiment B — allocation-volume sweep**

| Operations | Payload per array | Total requested payload |
| ---------- | ----------------- | ----------------------- |
| 10,000     | 64 B              | 0.64 MB                 |
| 10,000     | 1,024 B           | 10.24 MB                |
| 10,000     | 4,096 B           | 40.96 MB                |

The harness varies allocation volume by changing payload size.

It does not impose a fixed operations-per-second rate. Actual allocation rate would be derived from measured elapsed time.

\\[ AllocationRate= \frac{MeasuredAllocatedBytes}{ElapsedSeconds} \\]

A future open-loop experiment should independently control offered allocation rate.

### **10.5 Experiment C — reference, value and boxing**

The `reference`, `value` and `boxed` cases produce equivalent numeric results.

They investigate:

| Mode      | Expected behavior requiring measurement        |
| --------- | ---------------------------------------------- |
| Reference | Managed object allocation and reference access |
| Value     | Potentially allocation-free numeric processing |
| Boxed     | Allocation of boxed numeric values             |

For a hypothetical 24-byte boxed object and 1,000 operations:

\\[ 1000\times24=24000\ bytes \\]

This is an illustrative allocation estimate. The actual value must come from the runtime.

### **10.6 Experiment D — Large Object Heap**

The large-object case allocates arrays of at least 85,000 payload bytes.

At the default 1,000 operations:

\\[ 1000\times85000=85MB \\]

This produces approximately 85 MB of cumulative requested payload.

It does not retain all 85 MB simultaneously.

Investigate eventual measured allocation, collection counts, fragmentation and committed memory.

The default workload assumes the ordinary LOH threshold. A runtime with a changed threshold may classify allocations differently.

### **10.7 Experiment E — pinned allocation**

```csharp
GC.AllocateArray<byte>(
    length,
    pinned: true);
```

The experiment exercises explicitly pinned allocation.

It does not implement long-lived pinning of many ordinary SOH objects, nor does it reproduce actual asynchronous network I/O.

Only the latest allocated array is deliberately retained through the static sink.

A future laboratory should compare transient pinning, long-lived SOH pinning and long-lived POH allocation under matched workloads.

### **10.8 Experiment F — pooling**

The pool case rents an array, writes and reads one byte, and returns the array with clearing enabled.

Potential benefits include reduced repeated allocation.

Potential costs include:

| Cost                 | Explanation                               |
| -------------------- | ----------------------------------------- |
| Pool synchronization | Rent and return bookkeeping               |
| Memory clearing      | Clearing returned arrays                  |
| Retained memory      | Pool keeps reusable arrays                |
| Larger capacity      | Rented array may exceed requested size    |
| Ownership complexity | Consumers must stop using returned memory |

The experiment intentionally includes clearing costs because sensitive-data handling matters in banking workloads.

It is not a pure comparison of allocator instruction costs.

### **10.9 Experiment G — workstation versus server GC**

Compare actual reported:

```plaintext
server_gc
elapsed_ns
allocated_bytes
collections
heap_bytes
committed_bytes
rss_after
```

A requested server-GC configuration must not be treated as active unless `server_gc` confirms it.

Small, short-running workloads may not provide sufficient pressure to distinguish meaningful collector behavior.

### **10.10 Experiment H — background collection**

Compare requested background-enabled and background-disabled configurations.

The supplied harness records whether the reported GC snapshot describes a concurrent collection.

It does not collect a complete event stream or independently verify effective background-GC configuration.

A valid background-GC comparison requires sustained workloads and collection events.

### **10.11 Experiment I — memory limits**

The harness requests a 256 MiB GC heap hard limit for one configuration.

The purpose is to investigate memory-constrained collection behavior.

A small workload may never approach the limit. An unchanged benchmark result would not prove that the limit is ineffective.

More rigorous memory-limit experiments should vary retained live bytes and collect actual runtime and cgroup telemetry.

### **10.12 Experiment execution status**

| Experiment                       | Implemented     | Executed                |
| -------------------------------- | --------------- | ----------------------- |
| Capability detection             | Yes             | Yes                     |
| Workload validation              | Yes             | Yes                     |
| Subprocess failure handling      | Yes             | Yes                     |
| Subprocess timeout               | Yes             | Yes                     |
| Checksum validation              | Yes             | Yes                     |
| GC result parsing                | Yes             | Yes, synthetic fixtures |
| Inherited RuntimeLab compilation | Existing        | No                      |
| GcLab compilation                | Source supplied | No                      |
| Managed allocation measurement   | Yes             | No                      |
| Object retention experiments     | Yes             | No                      |
| LOH and POH experiments          | Yes             | No                      |
| Pooling experiment               | Yes             | No                      |
| GC configuration comparison      | Yes             | No                      |
| Actual pause distribution        | Proposed        | No                      |
| EventPipe collection             | Proposed        | No                      |
| Container OOM experiment         | Proposed        | No                      |

## **11. CoreCLR source investigation and GC observability**

### **11.1 Representative source architecture**

The primary source repository is [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com).

| Source area                          | Investigation focus                               |
| ------------------------------------ | ------------------------------------------------- |
| `src/coreclr/gc/gc.cpp`              | Major GC algorithms and collection implementation |
| `src/coreclr/gc/gcpriv.h`            | Internal collector structures                     |
| `src/coreclr/gc/gc.h`                | GC definitions                                    |
| `src/coreclr/gc/gcinterface.h`       | Runtime/collector interface                       |
| `src/coreclr/gc/gchandletable.cpp`   | GC handle-table implementation                    |
| `src/coreclr/gc/gcconfig.h`          | GC configuration definitions                      |
| `src/coreclr/vm/gcenv.ee.cpp`        | Execution-engine integration                      |
| `src/coreclr/vm/gchelpers.cpp`       | Runtime allocation and GC helpers                 |
| `src/coreclr/vm/threadsuspend.cpp`   | Runtime suspension coordination                   |
| `src/coreclr/vm/finalizerthread.cpp` | Finalizer-thread implementation                   |
| `src/coreclr/jit/`                   | GC metadata and reference-store generation        |

These are representative source-reading entry points. No upstream source checkout or live inspection was performed in this lesson.

Pin a specific runtime release or commit when conducting detailed source investigation.

### **11.2 Suggested source investigation workflow**

```bash
git clone --depth 1 \
  https://github.com/dotnet/runtime.git

cd runtime

git rev-parse HEAD
```

Search representative implementation concepts:

```bash
rg -n 'allocation_context|alloc_ptr|alloc_limit' \
  src/coreclr/gc src/coreclr/vm
```

```bash
rg -n 'mark_phase|plan_phase|relocate_phase|compact_phase' \
  src/coreclr/gc
```

```bash
rg -n 'card_table|write_barrier' \
  src/coreclr/gc src/coreclr/vm src/coreclr/jit
```

These commands are proposed local source laboratories. Symbol names and locations may differ between runtime versions.

### **11.3 GC observability architecture**

\#chatgpt-mermaid-\_r_60m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_60m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60m\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_60m\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_60m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_60m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_60m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_60m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_60m\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60m\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_60m\_ p{margin:0;}#chatgpt-mermaid-\_r_60m\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_60m\_ .label text,#chatgpt-mermaid-\_r_60m\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ .node rect,#chatgpt-mermaid-\_r_60m\_ .node circle,#chatgpt-mermaid-\_r_60m\_ .node ellipse,#chatgpt-mermaid-\_r_60m\_ .node polygon,#chatgpt-mermaid-\_r_60m\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ .rough-node .label text,#chatgpt-mermaid-\_r_60m\_ .node .label text,#chatgpt-mermaid-\_r_60m\_ .image-shape .label,#chatgpt-mermaid-\_r_60m\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_60m\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ .rough-node .label,#chatgpt-mermaid-\_r_60m\_ .node .label,#chatgpt-mermaid-\_r_60m\_ .image-shape .label,#chatgpt-mermaid-\_r_60m\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_60m\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_60m\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60m\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60m\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_60m\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60m\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60m\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60m\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_60m\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_60m\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60m\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_60m\_ .icon-shape,#chatgpt-mermaid-\_r_60m\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60m\_ .icon-shape p,#chatgpt-mermaid-\_r_60m\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_60m\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_60m\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60m\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_60m\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_60m\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_60m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_60m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_60m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_60m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_60m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60m\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60m\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60m\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_60m\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_60m\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ .node rect,#chatgpt-mermaid-\_r_60m\_ .node circle,#chatgpt-mermaid-\_r_60m\_ .node ellipse,#chatgpt-mermaid-\_r_60m\_ .node polygon,#chatgpt-mermaid-\_r_60m\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60m\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_60m\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_60m\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_60m\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application requestsApplication telemetryCLR executionGC events and countersManaged heapOperating-system memoryEventPipe / ETWSOS / Heap dumpOS and container metricsCorrelated incident timeline

No single diagnostic tool provides every relevant memory measurement.

### **11.4 dotnet-counters**

```bash
dotnet tool install --global dotnet-counters
```

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime
```

Important indicators include allocation rate, managed heap size, collection activity, fragmentation, working set, CPU utilization and time associated with GC.

Exact metric names depend on the runtime and diagnostic-tool version.

### **11.5 dotnet-trace**

```bash
dotnet tool install --global dotnet-trace
```

A representative GC-focused trace:

```bash
dotnet-trace collect \
  --process-id <PID> \
  --profile gc-verbose \
  --duration 00:00:30
```

Verify supported profiles using the installed tool's help.

Verbose allocation tracing can introduce overhead. Use bounded collection windows and appropriate production authorization.

### **11.6 GC event interpretation**

| Event family              | Diagnostic purpose                       |
| ------------------------- | ---------------------------------------- |
| GCStart / GCEnd           | Collection boundaries and classification |
| GCSuspendEE / GCRestartEE | Execution suspension and restart         |
| GCHeapStats               | Heap statistics following collection     |
| GCAllocationTick          | Sampled allocation information           |
| GCPerHeapHistory          | Per-heap collection details              |
| GCGlobalHeapHistory       | Global collection policy information     |
| GCHandle events           | Handle activity where enabled            |
| Finalization events       | Finalizer-related behavior               |

Event names and payloads can differ by runtime and tracing configuration.

Allocation-tick events should not automatically be interpreted as one event per allocated object.

### **11.7 Collection duration versus suspension duration**

This distinction is critical for latency investigation.

Collection counts alone cannot establish p99 pause duration.

### **11.8 dotnet-gcdump**

```bash
dotnet tool install --global dotnet-gcdump
```

```bash
dotnet-gcdump collect \
  --process-id <PID> \
  --output payment-heap.gcdump
```

A GC dump provides information about the managed heap and object relationships.

Collection can trigger a GC and affect the target process. It is not a zero-overhead observation.

### **11.9 dotnet-dump and SOS**

```bash
dotnet-dump collect --process-id <PID>
```

```bash
dotnet-dump analyze <dump-file>
```

Representative SOS commands:

```plaintext
dumpheap -stat
dumpheap -type Payment
dumpheap -type System.Byte[]
gcroot <object-address>
eeheap -gc
gchandles
finalizequeue
clrstack
threads
```

| Command          | Investigation                              |
| ---------------- | ------------------------------------------ |
| `dumpheap -stat` | Object types, counts and aggregate sizes   |
| `gcroot`         | Why a particular object remains reachable  |
| `eeheap -gc`     | GC heap organization                       |
| `gchandles`      | Strong, weak and pinned handle information |
| `finalizequeue`  | Finalization-related state                 |
| `clrstack`       | Managed thread execution                   |

Heap dumps can contain credentials, tokens, payment details and other sensitive information. Treat them as restricted production data.

### **11.10 PerfView and ETW**

On supported Windows systems, [PerfView](https://github.com/microsoft/perfview?utm_source=chatgpt.com) can help investigate:

- GC pause distributions.
- Allocation call stacks.
- Generation survival and promotion.
- Managed heap composition.
- CPU sampling.
- Runtime and operating-system event correlation.

For production incidents, correlate GC events with request traces, thread scheduling and CPU availability.

### **11.11 Linux operating-system diagnostics**

```bash
cat /proc/<PID>/status
```

```bash
cat /proc/<PID>/smaps_rollup
```

```bash
cat /proc/<PID>/maps
```

For cgroup v2, inspect the files corresponding to the process's actual cgroup:

```bash
cat memory.current
cat memory.max
cat memory.events
cat cpu.stat
```

Relevant indicators include anonymous resident memory, file-backed memory, memory-limit events, OOM kills and CPU throttling.

The correct cgroup directory must be established before interpreting these values.

### **11.12 macOS diagnostics**

On a macOS development machine:

```bash
vmmap <PID>
```

```bash
footprint <PID>
```

```bash
sample <PID> 10
```

Apple Instruments can provide allocation, CPU and memory-related observations.

On Apple Silicon, distinguish native Arm64 execution from translated x64 execution when comparing performance.

### **11.13 BenchmarkDotNet allocation laboratory**

```csharp
using System.Buffers;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

[MemoryDiagnoser]
public class BufferBenchmarks
{
    [Params(256, 4096, 100000)]
    public int Size { get; set; }

    [Benchmark(Baseline = true)]
    public int Allocate()
    {
        byte[] buffer = new byte[Size];

        buffer[0] = 42;

        return buffer[0];
    }

    [Benchmark]
    public int Pool()
    {
        byte[] buffer =
            ArrayPool<byte>.Shared.Rent(Size);

        try
        {
            buffer[0] = 42;
            return buffer[0];
        }
        finally
        {
            ArrayPool<byte>.Shared.Return(
                buffer, true);
        }
    }
}
```

Entry point:

```csharp
BenchmarkRunner.Run<BufferBenchmarks>();
```

BenchmarkDotNet provides more sophisticated warm-up and statistical infrastructure than the current BankPerf harness.

This proposed example was not compiled or executed.

## **12. Enterprise banking memory-performance engineering**

### **12.1 Payment processing allocation path**

\#chatgpt-mermaid-\_r_64c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_64c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_64c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_64c\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_64c\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_64c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_64c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_64c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_64c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_64c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64c\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_64c\_ p{margin:0;}#chatgpt-mermaid-\_r_64c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_64c\_ .label text,#chatgpt-mermaid-\_r_64c\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ .node rect,#chatgpt-mermaid-\_r_64c\_ .node circle,#chatgpt-mermaid-\_r_64c\_ .node ellipse,#chatgpt-mermaid-\_r_64c\_ .node polygon,#chatgpt-mermaid-\_r_64c\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ .rough-node .label text,#chatgpt-mermaid-\_r_64c\_ .node .label text,#chatgpt-mermaid-\_r_64c\_ .image-shape .label,#chatgpt-mermaid-\_r_64c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_64c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ .rough-node .label,#chatgpt-mermaid-\_r_64c\_ .node .label,#chatgpt-mermaid-\_r_64c\_ .image-shape .label,#chatgpt-mermaid-\_r_64c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_64c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_64c\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64c\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64c\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_64c\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_64c\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_64c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_64c\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_64c\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_64c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_64c\_ .icon-shape,#chatgpt-mermaid-\_r_64c\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_64c\_ .icon-shape p,#chatgpt-mermaid-\_r_64c\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_64c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_64c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_64c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_64c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_64c\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_64c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_64c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_64c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_64c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_64c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_64c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_64c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_64c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_64c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ .node rect,#chatgpt-mermaid-\_r_64c\_ .node circle,#chatgpt-mermaid-\_r_64c\_ .node ellipse,#chatgpt-mermaid-\_r_64c\_ .node polygon,#chatgpt-mermaid-\_r_64c\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_64c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_64c\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_64c\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_64c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming payment requestHTTP and TLS buffersJSON parsing and DTOcreationAuthentication andauthorizationFinancial validationDatabase parameters andcommandAuthoritative transactionResponse materializationSerialization and networkoutput

Each stage may allocate objects.

Optimizing only the business-validation method can leave serialization, database materialization and networking as dominant allocation sources.

### **12.2 Payment API allocation reduction**

Assume a service processes 40,000 validated transactions per second.

Before optimization:

\\[ a\_{before}=6144\ bytes \\]

After optimization:

\\[ a\_{after}=1536\ bytes \\]

Before

# **245.76 MB/s**

Modeled allocation rate

After

# **61.44 MB/s**

Modeled allocation rate

Before

After

The modeled reduction is 75%.

Actual improvement in GC CPU consumption and tail latency depends on the changed object lifetimes, heap topology and workload behavior.

### **12.3 Database result materialization**

Consider a settlement service retrieving five million rows.

Assume an average materialized representation of 200 bytes per row.

\\[ M=5,000,000\times200=1GB \\]

An eager materialization approach can retain the entire result.

```csharp
var transactions =
    await query.ToListAsync(cancellationToken);
```

A streaming approach can reduce simultaneous retention:

```csharp
await foreach (
    var transaction in query
        .AsAsyncEnumerable()
        .WithCancellation(cancellationToken))
{
    Process(transaction);
}
```

However, streaming can hold database connections and readers open longer.

EF Core tracking, provider buffering and application-level retention can also affect memory usage.

This creates a trade-off between managed heap size, database connection occupancy and downstream processing throughput.

### **12.4 Bounded settlement batches**

A more controlled architecture is:

\#chatgpt-mermaid-\_r_651\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_651\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_651\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_651\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_651\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_651\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_651\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_651\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_651\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_651\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_651\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_651\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_651\_ p{margin:0;}#chatgpt-mermaid-\_r_651\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_651\_ .label text,#chatgpt-mermaid-\_r_651\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ .node rect,#chatgpt-mermaid-\_r_651\_ .node circle,#chatgpt-mermaid-\_r_651\_ .node ellipse,#chatgpt-mermaid-\_r_651\_ .node polygon,#chatgpt-mermaid-\_r_651\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ .rough-node .label text,#chatgpt-mermaid-\_r_651\_ .node .label text,#chatgpt-mermaid-\_r_651\_ .image-shape .label,#chatgpt-mermaid-\_r_651\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_651\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ .rough-node .label,#chatgpt-mermaid-\_r_651\_ .node .label,#chatgpt-mermaid-\_r_651\_ .image-shape .label,#chatgpt-mermaid-\_r_651\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_651\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_651\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_651\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_651\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_651\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_651\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_651\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_651\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_651\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_651\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_651\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_651\_ .icon-shape,#chatgpt-mermaid-\_r_651\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_651\_ .icon-shape p,#chatgpt-mermaid-\_r_651\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_651\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_651\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_651\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_651\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_651\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_651\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_651\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_651\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_651\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_651\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_651\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_651\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_651\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_651\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_651\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_651\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_651\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_651\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ .node rect,#chatgpt-mermaid-\_r_651\_ .node circle,#chatgpt-mermaid-\_r_651\_ .node ellipse,#chatgpt-mermaid-\_r_651\_ .node polygon,#chatgpt-mermaid-\_r_651\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_651\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_651\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_651\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_651\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_651\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database keyset batchBounded processingValidate financial totalsDurable checkpointRelease batch

Suppose each batch contains 10,000 rows at an estimated 200 bytes per row:

\\[ M\_{batch}=2MB \\]

The application avoids intentionally retaining the entire 1 GB result.

Correctness still requires stable ordering, appropriate snapshot semantics, idempotency and durable progress tracking.

### **12.5 Sensitive-data pooling**

A payment service may rent buffers containing account identifiers or transaction payloads.

The buffer lifecycle must satisfy:

```plaintext
Rent
  ↓
Write authorized data
  ↓
Process
  ↓
Finish all asynchronous consumers
  ↓
Clear according to security policy
  ↓
Return to pool
```

Memory pooling does not automatically provide secure erasure guarantees for every copy of sensitive data.

Avoid unnecessary copies and apply appropriate data-lifecycle controls.

### **12.6 Allocation-driven latency incident**

Consider an illustrative deployment regression:

| Metric            | Before   | After    |
| ----------------- | -------- | -------- |
| Validated goodput | 20,000/s | 18,000/s |
| Allocation rate   | 80 MB/s  | 300 MB/s |
| CPU utilization   | 55%      | 95%      |
| GC CPU share      | 8%       | 27%      |
| Request p99       | 45 ms    | 240 ms   |
| Managed heap      | 350 MB   | 600 MB   |

These values are hypothetical.

The evidence suggests investigating allocation changes and GC CPU demand, but it does not establish that GC is the only cause.

Potential causes include new serialization behavior, excessive boxing, changed database projections or longer object retention caused by downstream latency.

### **12.7 Feedback loop between GC and queues**

\#chatgpt-mermaid-\_r_65c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_65c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65c\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_65c\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_65c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_65c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_65c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_65c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_65c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65c\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_65c\_ p{margin:0;}#chatgpt-mermaid-\_r_65c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_65c\_ .label text,#chatgpt-mermaid-\_r_65c\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ .node rect,#chatgpt-mermaid-\_r_65c\_ .node circle,#chatgpt-mermaid-\_r_65c\_ .node ellipse,#chatgpt-mermaid-\_r_65c\_ .node polygon,#chatgpt-mermaid-\_r_65c\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ .rough-node .label text,#chatgpt-mermaid-\_r_65c\_ .node .label text,#chatgpt-mermaid-\_r_65c\_ .image-shape .label,#chatgpt-mermaid-\_r_65c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_65c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ .rough-node .label,#chatgpt-mermaid-\_r_65c\_ .node .label,#chatgpt-mermaid-\_r_65c\_ .image-shape .label,#chatgpt-mermaid-\_r_65c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_65c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_65c\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65c\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65c\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_65c\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_65c\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_65c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_65c\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_65c\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_65c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_65c\_ .icon-shape,#chatgpt-mermaid-\_r_65c\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_65c\_ .icon-shape p,#chatgpt-mermaid-\_r_65c\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_65c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_65c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_65c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_65c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_65c\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_65c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_65c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_65c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_65c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_65c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_65c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_65c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_65c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_65c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ .node rect,#chatgpt-mermaid-\_r_65c\_ .node circle,#chatgpt-mermaid-\_r_65c\_ .node ellipse,#chatgpt-mermaid-\_r_65c\_ .node polygon,#chatgpt-mermaid-\_r_65c\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_65c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_65c\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_65c\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_65c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Allocation or retentionincreasesGC pressure increasesAvailable application CPUdecreasesRequest processing slowsQueue and concurrencyincreaseMore request objects remainreachable

This positive feedback loop can turn a moderate allocation regression into a severe service-capacity incident.

Bounded queues, admission control and downstream concurrency limits can help break the loop.

### **12.8 Container memory-pressure incident**

Suppose a payment service has a 2 GiB container limit.

| Memory component             | Illustrative budget |
| ---------------------------- | ------------------- |
| GC memory                    | 1,200 MiB           |
| Native memory and networking | 350 MiB             |
| Other runtime memory         | 200 MiB             |
| Headroom                     | 298 MiB             |

A sudden 400 MiB increase in native memory can exceed the planned headroom even if the managed heap remains unchanged.

Reducing managed allocation alone may not resolve the incident.

Inspect cgroup accounting, native buffers, memory mappings and working-set changes.

### **12.9 Failover and cold-start pressure**

When many replacement service instances start simultaneously, they may allocate configuration objects, initialize dependency graphs, load assemblies and establish connection pools.

This can produce simultaneous memory and CPU pressure across a node.

Controlled deployment staggering and readiness gates should account for both runtime warm-up and authoritative financial recovery.

### **12.10 Illustrative banking memory dashboard**

### **Payment service — GC profile**

Illustrative

Allocation rate

# **300 MB/s**

Managed heap

# **600 MB**

GC CPU share

# **27%**

Request p99

# **240 ms**

Fragmented heap bytes

# **90 MB**

Process working set

# **1.3 GiB**

Hypothetical allocation-source distribution

Serialization

40%

Database rows

25%

Request DTOs

15%

Buffers

12%

Other

8%

These values demonstrate a diagnostic dashboard design. They are not BankPerf benchmark results.

## **13. Practical laboratories and regression testing**

### **13.1 Lab A — reproduce BankPerf v0.6**

Download the BankPerf v0.6 complete source package.

```bash
unzip bankperf_v06.zip -d bankperf_v06

cd bankperf_v06

python3 -m unittest -v
```

Execute the GC benchmark orchestrator:

```bash
python3 gc_lab.py > gc-local.json
```

The Python implementation requires only the standard library.

Managed execution requires a compatible .NET SDK, targeting pack and runtime.

### **13.2 Lab B — verify the local runtime environment**

```bash
uname -m

command -v dotnet

dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

For your macOS development environment, verify that the process architecture matches the intended execution architecture.

The supplied managed projects target `net8.0`.

A newer SDK does not necessarily imply that every required .NET 8 targeting pack and runtime is already installed.

### **13.3 Lab C — resolve inherited managed-execution debt**

Before investigating the new GC laboratory, validate the inherited RuntimeLab project from Lesson 63.

```bash
dotnet build RuntimeLab -c Release
```

```bash
dotnet RuntimeLab/bin/Release/net8.0/RuntimeLab.dll \
  scalar 10000 100
```

Execute the complete inherited managed benchmark matrix:

```bash
python3 runtime_lab.py > runtime-local.json
```

This resolves part of the outstanding managed-validation requirement only if compilation, execution and checksum validation succeed.

### **13.4 Lab D — compile the new GcLab project**

```bash
dotnet build GcLab -c Release
```

Execute the short-lived allocation case:

```bash
dotnet GcLab/bin/Release/net8.0/GcLab.dll \
  short 1000 256
```

Execute the retained-object case:

```bash
dotnet GcLab/bin/Release/net8.0/GcLab.dll \
  retained 1000 256
```

Execute the mixed-lifetime case:

```bash
dotnet GcLab/bin/Release/net8.0/GcLab.dll \
  mixed 1000 256
```

All three cases should produce:

```plaintext
operations: 1000
checksum: 125506
```

Expected retained-list counts:

| Mode        | Count |
| ----------- | ----- |
| Short-lived | 0     |
| Retained    | 1,000 |
| Mixed       | 100   |

Actual timing, allocation and collection measurements will depend on the runtime environment.

### **13.5 Lab E — execute all managed cases**

```bash
for mode in short retained mixed reference \
    value boxed large pinned pool collect
do
    dotnet GcLab/bin/Release/net8.0/GcLab.dll \
      "$mode" 1000 256
done
```

Compare:

\\[ ns/op=\frac{elapsed\\\_ns}{operations} \\]

\\[ AllocatedBytes/op= \frac{allocated\\\_bytes}{operations} \\]

\\[ AllocationRate= \frac{allocated\\\_bytes\times10^9}{elapsed\\\_ns} \\]

These measurements describe different performance characteristics.

### **13.6 Lab F — observe generational promotion**

Create a separate managed console laboratory:

```csharp
object survivor = new byte[1024];

Console.WriteLine(
    GC.GetGeneration(survivor));

GC.Collect(
    0,
    GCCollectionMode.Forced,
    blocking: true);

Console.WriteLine(
    GC.GetGeneration(survivor));

GC.Collect(
    1,
    GCCollectionMode.Forced,
    blocking: true);

Console.WriteLine(
    GC.GetGeneration(survivor));

GC.KeepAlive(survivor);
```

Investigate how the reported generation changes.

Do not assume every runtime configuration must produce exactly the same promotion sequence.

### **13.7 Lab G — inspect large and pinned allocations**

```csharp
byte[] small = new byte[4096];

byte[] large = new byte[100000];

byte[] pinned =
    GC.AllocateArray<byte>(
        4096,
        pinned: true);

Console.WriteLine(
    GC.GetGeneration(small));

Console.WriteLine(
    GC.GetGeneration(large));

Console.WriteLine(
    GC.GetGeneration(pinned));

GC.KeepAlive(small);
GC.KeepAlive(large);
GC.KeepAlive(pinned);
```

Generation reporting alone does not reliably distinguish all internal heap categories.

Use SOS or suitable runtime diagnostics for detailed heap classification.

### **13.8 Lab H — GC configuration comparison**

Workstation configuration:

```bash
DOTNET_gcServer=0 \
DOTNET_gcConcurrent=1 \
dotnet GcLab/bin/Release/net8.0/GcLab.dll \
  short 10000 4096
```

Server configuration:

```bash
DOTNET_gcServer=1 \
DOTNET_gcConcurrent=1 \
dotnet GcLab/bin/Release/net8.0/GcLab.dll \
  short 10000 4096
```

Memory-constrained configuration:

```bash
DOTNET_GCHeapHardLimit=10000000 \
dotnet GcLab/bin/Release/net8.0/GcLab.dll \
  short 10000 4096
```

Verify effective server GC using the reported `server_gc` field.

For rigorous comparisons, extend the workload duration, repeat trials, verify effective settings and collect runtime events.

### **13.9 Lab I — analyze actual benchmark reports**

```python
import json
from statistics import median

with open("gc-local.json") as f:
    report = json.load(f)

print("Execution status:", report["status"])

groups = {}

for row in report["measurements"]:
    if "managed" not in row:
        continue

    m = row["managed"]

    key = (
        row["mode"],
        row["n"],
        row["size"],
        row["requested_server"],
        row["requested_background"],
        row["requested_limit_hex"]
    )

    groups.setdefault(key, []).append({
        "ns_op":
            m["elapsed_ns"] / m["operations"],

        "bytes_op":
            m["allocated_bytes"] / m["operations"],

        "allocation_mb_s":
            m["allocated_bytes"]
            * 1000 / m["elapsed_ns"],

        "fragmentation":
            m["fragmented_bytes"]
            / max(1, m["heap_bytes"])
    })

for key, values in groups.items():
    print(
        key,
        "valid_trials:", len(values),
        "median_ns_op:",
        median(v["ns_op"] for v in values),
        "median_bytes_op:",
        median(v["bytes_op"] for v in values)
    )
```

Always report failed and invalid trials separately.

Do not silently discard failures when calculating production capacity.

### **13.10 Lab J — investigate a managed-memory leak**

Create a bounded laboratory that deliberately retains objects:

```csharp
static readonly List<byte[]> Retained = new();

static void AllocateBatch()
{
    for (int i = 0; i < 1000; i++)
    {
        Retained.Add(new byte[4096]);
    }
}
```

Execute several bounded batches and inspect the managed heap.

Then release the retaining references:

```csharp
Retained.Clear();
```

Investigate whether the objects become eligible for reclamation.

Remember that reclaiming objects does not necessarily cause an immediate equivalent reduction in process RSS.

### **13.11 Lab K — finalization pressure**

Create a separate laboratory containing a finalizable object:

```csharp
sealed class FinalizablePayment
{
    public byte[] Payload =
        new byte[4096];

    ~FinalizablePayment()
    {
        // Deliberately empty laboratory finalizer.
    }
}
```

Compare its lifetime with a corresponding nonfinalizable type.

For controlled laboratory cleanup:

```csharp
GC.Collect();

GC.WaitForPendingFinalizers();

GC.Collect();
```

This sequence is useful for investigation, not routine application request processing.

### **13.12 Lab L — capture GC pause evidence**

On a compatible runtime, collect an EventPipe or ETW trace while executing a sustained managed workload.

Correlate:

| Measurement        | Investigation                        |
| ------------------ | ------------------------------------ |
| GC start/end       | Collection duration                  |
| Suspension/restart | Application pause intervals          |
| Allocation events  | Allocation sources                   |
| Heap statistics    | Generation and heap changes          |
| CPU samples        | Collector and application CPU        |
| Request latency    | Customer-visible effect              |
| OS scheduling      | CPU throttling and scheduling delays |

The current BankPerf implementation does not collect this event stream automatically.

### **13.13 Actual inherited regression baseline**

The inherited BankPerf v0.5 archive was extracted and tested before the new implementation was added.

```plaintext
----------------------------------------------------------------------
Ran 46 tests in 1.896s

OK
```

All 35 inherited files were subsequently verified byte-for-byte against the original archive.

Inherited baseline evidence

### **13.14 New regression tests**

| Test                 | Verified behavior                      | Result |
| -------------------- | -------------------------------------- | ------ |
| `test_valid`         | Accept valid structured result fixture | Pass   |
| `test_bounds`        | Reject invalid workload configurations | Pass   |
| `test_checksum`      | Reject incorrect numeric result        | Pass   |
| `test_counts`        | Reject invalid collection counters     | Pass   |
| `test_memory`        | Validate memory-accounting fields      | Pass   |
| `test_retention`     | Validate retained-list count           | Pass   |
| `test_time`          | Reject nonfinite timing                | Pass   |
| `test_settings`      | Validate runtime-mode field types      | Pass   |
| `test_missing`       | Explicit missing-runtime handling      | Pass   |
| `test_capability`    | Execute capability collector           | Pass   |
| `test_failure`       | Handle actual child-process failure    | Pass   |
| `test_timeout`       | Handle actual subprocess timeout       | Pass   |
| `test_repeats`       | Reject invalid repetition count        | Pass   |
| `test_build_failure` | Handle mocked managed-build failure    | Pass   |

The parser tests use synthetic fixtures. The subprocess failure and timeout tests execute actual Python child processes.

None of these tests should be interpreted as actual CLR validation.

### **13.15 Complete regression result**

```plaintext
----------------------------------------------------------------------
Ran 60 tests in 2.823s

OK
```

&#x20;Complete Python regression passed

**60/60**

46 inherited tests

14 new tests

Managed compilation and GC benchmark execution remain pending.

Complete regression evidence · New regression test source

### **13.16 Implementation verification**

| Verification                  | Actual result |
| ----------------------------- | ------------- |
| Previous archive inspected    | Passed        |
| Inherited regression baseline | 46/46         |
| Inherited file preservation   | 35/35         |
| New Python regression tests   | 14/14         |
| Complete Python regression    | 60/60         |
| Actual capability report      | Generated     |
| New C# project                | Implemented   |
| Inherited managed compilation | Unavailable   |
| New managed compilation       | Unavailable   |
| Actual managed GC trials      | 0             |
| Archive integrity             | Passed        |
| Archive contents              | 43 files      |

## **14. Production readiness and incident runbooks**

### **14.1 End-to-end memory investigation**

\#chatgpt-mermaid-\_r_6ap\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6ap\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ap\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ap\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6ap\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6ap\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6ap\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6ap\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6ap\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6ap\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ap\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ap\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6ap\_ p{margin:0;}#chatgpt-mermaid-\_r_6ap\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6ap\_ .label text,#chatgpt-mermaid-\_r_6ap\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ .node rect,#chatgpt-mermaid-\_r_6ap\_ .node circle,#chatgpt-mermaid-\_r_6ap\_ .node ellipse,#chatgpt-mermaid-\_r_6ap\_ .node polygon,#chatgpt-mermaid-\_r_6ap\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ .rough-node .label text,#chatgpt-mermaid-\_r_6ap\_ .node .label text,#chatgpt-mermaid-\_r_6ap\_ .image-shape .label,#chatgpt-mermaid-\_r_6ap\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6ap\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ .rough-node .label,#chatgpt-mermaid-\_r_6ap\_ .node .label,#chatgpt-mermaid-\_r_6ap\_ .image-shape .label,#chatgpt-mermaid-\_r_6ap\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6ap\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6ap\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ap\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ap\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6ap\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6ap\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ap\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ap\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6ap\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6ap\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ap\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6ap\_ .icon-shape,#chatgpt-mermaid-\_r_6ap\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6ap\_ .icon-shape p,#chatgpt-mermaid-\_r_6ap\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6ap\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6ap\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ap\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6ap\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6ap\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6ap\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6ap\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6ap\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6ap\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ap\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6ap\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ap\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6ap\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6ap\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6ap\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6ap\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ .node rect,#chatgpt-mermaid-\_r_6ap\_ .node circle,#chatgpt-mermaid-\_r_6ap\_ .node ellipse,#chatgpt-mermaid-\_r_6ap\_ .node polygon,#chatgpt-mermaid-\_r_6ap\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6ap\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6ap\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6ap\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6ap\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ap\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Memory or latency incidentValidate business goodputInspect process andcontainer memoryDominant symptomHigh allocation rateGrowing managed live setNative memory growthGC pauses or CPU pressureAllocation profilingHeap dump and root analysisNative memory diagnosticsGC event and schedulingcorrelationControlled remediationCorrectness andperformance validation

### **14.2 Runbook — high allocation rate**

| Step | Investigation                                              |
| ---- | ---------------------------------------------------------- |
| 1    | Confirm the increase in allocation per validated operation |
| 2    | Identify affected endpoints and workloads                  |
| 3    | Correlate the change with deployments                      |
| 4    | Collect allocation call stacks                             |
| 5    | Identify dominant allocated types                          |
| 6    | Inspect boxing, serialization and materialization          |
| 7    | Investigate object survival and promotion                  |
| 8    | Apply targeted allocation reduction                        |
| 9    | Verify business correctness                                |
| 10   | Compare CPU, latency, goodput and memory                   |

Do not assume that the largest allocation source is automatically the most important optimization target.

### **14.3 Runbook — steadily growing managed heap**

A growing managed heap may indicate increasing workload concurrency, cache growth, delayed processing or unintended retention.

| Observation                       | Candidate explanation                    |
| --------------------------------- | ---------------------------------------- |
| Increasing `Payment` object count | Unbounded payment history                |
| Increasing `byte[]` retention     | Buffer ownership or pooling problem      |
| Increasing task objects           | Backlogged asynchronous work             |
| Growing dictionary capacity       | Unbounded cache                          |
| Increasing finalizable objects    | Delayed finalization or disposal problem |
| Large retained DTO graphs         | Database materialization or tracking     |

Collect comparable heap snapshots and inspect retaining roots.

Object counts should be normalized against workload volume and concurrency.

### **14.4 Runbook — high RSS with stable managed heap**

Investigate:

| Memory source          | Diagnostic approach                   |
| ---------------------- | ------------------------------------- |
| Native libraries       | Native allocation profiling           |
| Thread stacks          | Thread count and stack mappings       |
| JIT-generated code     | Runtime code-heap diagnostics         |
| Memory-mapped files    | OS memory mappings                    |
| Socket-related buffers | Application and OS networking metrics |
| GC committed memory    | GCMemoryInfo and heap diagnostics     |
| Native memory pools    | Allocator-specific statistics         |

A stable managed heap does not rule out process memory growth.

Likewise, a large RSS does not independently prove a managed-memory leak.

### **14.5 Runbook — GC-induced tail latency**

\#chatgpt-mermaid-\_r_6aq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6aq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6aq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6aq\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6aq\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6aq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6aq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6aq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6aq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6aq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6aq\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6aq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6aq\_ p{margin:0;}#chatgpt-mermaid-\_r_6aq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6aq\_ .label text,#chatgpt-mermaid-\_r_6aq\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ .node rect,#chatgpt-mermaid-\_r_6aq\_ .node circle,#chatgpt-mermaid-\_r_6aq\_ .node ellipse,#chatgpt-mermaid-\_r_6aq\_ .node polygon,#chatgpt-mermaid-\_r_6aq\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ .rough-node .label text,#chatgpt-mermaid-\_r_6aq\_ .node .label text,#chatgpt-mermaid-\_r_6aq\_ .image-shape .label,#chatgpt-mermaid-\_r_6aq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6aq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ .rough-node .label,#chatgpt-mermaid-\_r_6aq\_ .node .label,#chatgpt-mermaid-\_r_6aq\_ .image-shape .label,#chatgpt-mermaid-\_r_6aq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6aq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6aq\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6aq\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6aq\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6aq\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6aq\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6aq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6aq\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6aq\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6aq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6aq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6aq\_ .icon-shape,#chatgpt-mermaid-\_r_6aq\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6aq\_ .icon-shape p,#chatgpt-mermaid-\_r_6aq\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6aq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6aq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6aq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6aq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6aq\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6aq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6aq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6aq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6aq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6aq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6aq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6aq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ .node rect,#chatgpt-mermaid-\_r_6aq\_ .node circle,#chatgpt-mermaid-\_r_6aq\_ .node ellipse,#chatgpt-mermaid-\_r_6aq\_ .node polygon,#chatgpt-mermaid-\_r_6aq\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6aq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6aq\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6aq\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6aq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6aq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request p99 regressionAlign request and GCtimelinesPause correlation?Inspect suspension durationsInspect GC CPU and otherbottlenecksCollection scope and live-setsizePromotion, fragmentationand pinningCPU throttling, database andnetworkControlled optimizationRepeat workload andcompare tailsYesNo

Investigate both direct suspension and indirect CPU contention.

A request can suffer GC-related latency even when it does not directly overlap a stop-the-world interval.

### **14.6 Runbook — LOH fragmentation**

Potential causes include variable-sized large arrays, repeated large result materialization and long-lived large objects.

Candidate mitigations:

| Cause                           | Candidate action                   |
| ------------------------------- | ---------------------------------- |
| Repeated temporary large arrays | Bounded buffer pooling             |
| Large database results          | Streaming or bounded batches       |
| Variable payload sizes          | Suitable size classes              |
| Long-lived large buffers        | Explicit ownership and reuse       |
| Severe fragmentation            | Evaluate controlled LOH compaction |

LOH compaction should be justified by evidence and tested against pause budgets.

### **14.7 Runbook — container OOM**

Determine whether the failure was a managed `OutOfMemoryException`, native allocation failure or operating-system/container OOM termination.

Inspect:

| Evidence                 | Purpose                     |
| ------------------------ | --------------------------- |
| Container memory limit   | Actual enforcement boundary |
| `memory.events`          | Limit and OOM activity      |
| Process working set      | Resident process memory     |
| GC committed memory      | Managed collector memory    |
| Allocation and retention | Workload pressure           |
| CPU throttling           | Reduced collector capacity  |
| Restart logs             | Failure classification      |

Do not automatically increase the GC heap hard limit. Doing so may leave insufficient memory for native resources.

### **14.8 Runbook — finalizer backlog**

Inspect finalization queues, retained finalizable objects and finalizer-thread execution.

Common remediation includes deterministic disposal, replacing custom finalizers with appropriate safe handles and avoiding blocking cleanup work in finalizers.

For database and network resources, correct lifecycle management is usually more important than forcing collections.

### **14.9 Production acceptance criteria**

A GC optimization should satisfy the following engineering gates:

| Gate                  | Required evidence                           |
| --------------------- | ------------------------------------------- |
| Financial correctness | Equivalent validated business results       |
| Allocation efficiency | Bytes per operation                         |
| Retention control     | Bounded live-set behavior                   |
| Latency               | Acceptable p95, p99 and p99.9               |
| Throughput            | Validated goodput                           |
| CPU                   | Application and GC demand                   |
| Memory                | Managed, native and container headroom      |
| Resource ownership    | Correct disposal and buffer lifecycle       |
| Recovery              | Stable behavior after overload and failover |
| Reproducibility       | Controlled before-and-after measurements    |

## **15. Engineering decisions, risk register and technical debt**

### **15.1 GC optimization decision matrix**

| Workload characteristic    | Candidate optimization                 | Main trade-off                   |
| -------------------------- | -------------------------------------- | -------------------------------- |
| High temporary allocation  | Span, compact representation           | Lifetime and API constraints     |
| Repeated numeric boxing    | Strongly typed generics                | Potential code specialization    |
| Large temporary arrays     | ArrayPool                              | Retention and ownership          |
| Long-lived object graphs   | Reduce unintended references           | Architecture changes             |
| Large database results     | Streaming or bounded batches           | Connection occupancy             |
| High Gen 2 pressure        | Reduce promotion and retention         | Workload redesign                |
| LOH fragmentation          | Reuse buffers or controlled compaction | Memory retention or pauses       |
| Long-lived pinning         | Evaluate POH                           | Nonmoving memory footprint       |
| High GC CPU                | Reduce allocation or live-set cost     | Implementation complexity        |
| Cold-start memory pressure | Controlled warm-up                     | Deployment duration              |
| Tight container limit      | Heap budget and admission control      | Lower maximum concurrency        |
| High-throughput server     | Evaluate server GC                     | Increased memory demand          |
| Pause-sensitive workload   | Evaluate latency policies              | Throughput and memory trade-offs |
| Native-resource leak       | SafeHandle and deterministic disposal  | Explicit ownership               |
| Excessive finalization     | Remove unnecessary finalizers          | Cleanup redesign                 |

### **15.2 Architecture decision records**

Continuing from ADR-PERF-072 in Lesson 63:

| ADR          | Decision                                              |
| ------------ | ----------------------------------------------------- |
| ADR-PERF-073 | Extend the actual BankPerf v0.5 archive               |
| ADR-PERF-074 | Preserve all 35 inherited files unchanged             |
| ADR-PERF-075 | Execute the complete inherited baseline               |
| ADR-PERF-076 | Reuse inherited runtime capability detection          |
| ADR-PERF-077 | Carry forward unresolved RuntimeLab validation        |
| ADR-PERF-078 | Use a separate managed GcLab project                  |
| ADR-PERF-079 | Retain the .NET 8 target framework                    |
| ADR-PERF-080 | Bound operation count and requested payload volume    |
| ADR-PERF-081 | Use deterministic equivalent numeric workloads        |
| ADR-PERF-082 | Validate checksums independently                      |
| ADR-PERF-083 | Validate retained-list counts                         |
| ADR-PERF-084 | Measure current-thread managed allocation             |
| ADR-PERF-085 | Record generation-specific collection-count deltas    |
| ADR-PERF-086 | Separate GC snapshot metrics from process working set |
| ADR-PERF-087 | Record requested and observable runtime settings      |
| ADR-PERF-088 | Clear returned pooled buffers                         |
| ADR-PERF-089 | Use fresh subprocesses for benchmark trials           |
| ADR-PERF-090 | Report unavailable managed measurements explicitly    |

### **15.3 Risk register**

| Risk                                        | Severity | Engineering control                         |
| ------------------------------------------- | -------- | ------------------------------------------- |
| Financial data corruption from buffer reuse | Critical | Explicit ownership and completion tracking  |
| Sensitive-data leakage                      | Critical | Clearing and secure memory-lifecycle policy |
| Container OOM                               | Critical | Memory headroom and admission control       |
| Native handle leak                          | High     | SafeHandle and disposal                     |
| Unbounded managed retention                 | High     | Bounded caches and queues                   |
| Excessive finalization                      | High     | Deterministic resource management           |
| Long-lived SOH pinning                      | High     | Evaluate POH and native ownership           |
| GC-induced latency amplification            | High     | Event correlation and capacity headroom     |
| Excessive forced collections                | High     | Evidence-based collection policy            |
| Incorrect generation-counter interpretation | Medium   | Recognize overlapping collection scopes     |
| Treating heap size as RSS                   | High     | Separate accounting boundaries              |
| Treating requested GC settings as effective | High     | Runtime verification                        |
| Fabricated managed benchmark results        | High     | Explicit unavailable status                 |
| Production heap-dump disclosure             | Critical | Authorization and secure retention          |

### **15.4 New technical debt**

Continuing from PERF-TD131:

| ID         | Outstanding capability                                  |
| ---------- | ------------------------------------------------------- |
| PERF-TD132 | Actual GcLab compilation and execution                  |
| PERF-TD133 | Complete inherited RuntimeLab managed validation        |
| PERF-TD134 | Targeting-pack discovery and compatibility verification |
| PERF-TD135 | Effective background-GC configuration verification      |
| PERF-TD136 | Independent heap hard-limit verification                |
| PERF-TD137 | Explicit benchmark warm-up                              |
| PERF-TD138 | Steady-state allocation-rate control                    |
| PERF-TD139 | Open-loop allocation workload generator                 |
| PERF-TD140 | Configurable object survival distributions              |
| PERF-TD141 | Multi-threaded allocation experiments                   |
| PERF-TD142 | Process-wide managed allocation accounting              |
| PERF-TD143 | Peak working-set measurement                            |
| PERF-TD144 | Child-process CPU accounting                            |
| PERF-TD145 | EventPipe GC event collection                           |
| PERF-TD146 | GC pause percentile calculation                         |
| PERF-TD147 | Per-generation size and promotion analysis              |
| PERF-TD148 | Allocation call-stack attribution                       |
| PERF-TD149 | Long-lived pinned-object experiments                    |
| PERF-TD150 | SOH pinning versus POH comparison                       |
| PERF-TD151 | Controlled LOH fragmentation experiment                 |
| PERF-TD152 | LOH compaction cost measurement                         |
| PERF-TD153 | Finalization workload implementation                    |
| PERF-TD154 | Weak and dependent-handle experiments                   |
| PERF-TD155 | Unmanaged-memory pressure experiment                    |
| PERF-TD156 | No-GC-region workload validation                        |
| PERF-TD157 | Sustained low-latency experiments                       |
| PERF-TD158 | Container memory and CPU quota experiments              |
| PERF-TD159 | NUMA-aware GC experiments                               |
| PERF-TD160 | Pool retention and clearing-cost isolation              |
| PERF-TD161 | BenchmarkDotNet integration                             |
| PERF-TD162 | Automated heap-dump analysis                            |
| PERF-TD163 | Managed allocation regression thresholds                |
| PERF-TD164 | Statistical confidence intervals                        |
| PERF-TD165 | End-to-end payment API GC correlation                   |

### **15.5 Implementation limitations and engineering disclosures**

BankPerf v0.6 contains a tested Python orchestration layer and a reproducible but uncompiled C# garbage-collection laboratory.

The remaining limitations are significant:

- No discoverable .NET executable was available. Neither the inherited RuntimeLab nor the new GcLab project was compiled or executed.
- All 60 passing regression tests are Python tests. Synthetic parser fixtures are not managed-runtime measurements.
- The actual GC report contains zero managed benchmark trials.
- The target framework, workload modes, payload bounds, retention pattern, GC configuration matrix and repetition counts were engineering choices made for this lesson.
- The allocation-volume sweep varies payload size rather than enforcing a target allocation rate.
- The default workloads are short and do not guarantee sufficient pressure to trigger meaningful collections.
- The benchmark uses fresh processes without explicit warm-up, so first-use JIT and initialization can affect eventual measurements.
- The retained-list count excludes the static sink, pool-held objects and runtime references.
- The pinned case does not reproduce sustained pinning of many live objects.
- The reference, value and boxing cases do not use the configured array payload size.
- The payload bound is not a process memory limit.
- Collection counters overlap by generation and cannot establish pause distributions.
- GC snapshot fields can describe a collection that occurred before the measured interval.
- Background-GC and heap-limit settings are requested but not independently verified as effective.
- The inherited subprocess-output and process-tree timeout limitations remain.
- No upstream CoreCLR source checkout, EventPipe trace, native memory profiling or container impairment experiment was executed.

The implementation is therefore suitable as an educational foundation, not yet as a validated production GC benchmark suite.

## **16. References, engineering summary and next milestone**

### **16.1 Foundational literature**

| Reference                                    | Focus                                                      |
| -------------------------------------------- | ---------------------------------------------------------- |
| Pro .NET Memory Management                   | CLR memory management and GC internals                     |
| The Garbage Collection Handbook              | Tracing, generational and concurrent collection algorithms |
| CLR via C#                                   | CLR fundamentals and managed object lifetime               |
| Writing High-Performance .NET Code           | Managed application performance                            |
| Systems Performance                          | OS memory, CPU and observability                           |
| Computer Systems: A Programmer's Perspective | Memory hierarchy and machine execution                     |

### **16.2 Official documentation**

| Resource                  | Reference                                                                                                                                         |
| ------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| GC fundamentals           | [Microsoft GC fundamentals](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/fundamentals?utm_source=chatgpt.com)             |
| Workstation and server GC | [GC modes](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/workstation-server-gc?utm_source=chatgpt.com)                     |
| Background GC             | [Background garbage collection](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/background-gc?utm_source=chatgpt.com)        |
| Large Object Heap         | [LOH documentation](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/large-object-heap?utm_source=chatgpt.com)                |
| Runtime GC configuration  | [GC runtime settings](https://learn.microsoft.com/en-us/dotnet/core/runtime-config/garbage-collector?utm_source=chatgpt.com)                      |
| Latency modes             | [GC latency modes](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/latency?utm_source=chatgpt.com)                           |
| GC performance            | [GC performance guidance](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/performance?utm_source=chatgpt.com)                |
| Resource disposal         | [Dispose pattern](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/implementing-dispose?utm_source=chatgpt.com)               |
| Memory ownership          | [Memory and Span guidelines](https://learn.microsoft.com/en-us/dotnet/standard/memory-and-spans/memory-t-usage-guidelines?utm_source=chatgpt.com) |
| Runtime source            | [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                        |
| Runtime design            | [Book of the Runtime](https://github.com/dotnet/runtime/tree/main/docs/design/coreclr/botr?utm_source=chatgpt.com)                                |
| Diagnostics               | [.NET diagnostics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/?utm_source=chatgpt.com)                                             |
| EventPipe                 | [EventPipe documentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/eventpipe?utm_source=chatgpt.com)                             |
| PerfView                  | [Microsoft PerfView](https://github.com/microsoft/perfview?utm_source=chatgpt.com)                                                                |
| Microbenchmarking         | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                            |
| Container memory          | [Linux cgroup v2 documentation](https://docs.kernel.org/admin-guide/cgroup-v2.html?utm_source=chatgpt.com)                                        |

These references are further-study entry points and were not live-verified during this lesson.

### **16.3 Essential GC engineering principles**

| Principle                                            | Engineering implication                         |
| ---------------------------------------------------- | ----------------------------------------------- |
| Reachability determines managed lifetime             | Investigate retaining roots                     |
| Allocation rate differs from live-set size           | Measure both                                    |
| Object survival influences promotion                 | Avoid unnecessary retention                     |
| Gen 0 allocation is often inexpensive                | Sustained allocation still has downstream costs |
| Generational GC requires reference tracking          | Understand write barriers                       |
| Compaction moves objects                             | Pinning constrains relocation                   |
| LOH differs from SOH                                 | Investigate large allocation patterns           |
| POH does not eliminate every pinning problem         | Manage ownership and lifetime                   |
| Background GC still has pauses                       | Measure suspension events                       |
| Server GC is not universally superior                | Evaluate actual CPU and memory constraints      |
| Collection duration differs from pause duration      | Use appropriate runtime events                  |
| Collection counts do not establish pause percentiles | Collect actual pause evidence                   |
| Managed allocation differs from RSS                  | Maintain distinct accounting boundaries         |
| Pooling trades allocation for retention              | Bound pools and protect sensitive data          |
| Disposal differs from garbage collection             | Release external resources deterministically    |
| GC heap limits differ from process limits            | Reserve native-memory headroom                  |
| Performance cannot override financial correctness    | Preserve business invariants                    |
| Unavailable measurements must remain unavailable     | Never fabricate execution evidence              |

### **16.4 BankPerf implementation evolution**

**BankPerf v0.1**

Lesson 59 — End-to-End Performance Engineering

11 tests

**BankPerf v0.2**

Lesson 60 — Operating System Performance

19 tests

**BankPerf v0.3**

Lesson 61 — CPU & Memory Performance

25 tests

**BankPerf v0.4**

Lesson 62 — Network Performance Engineering

35 tests

**BankPerf v0.5**

Lesson 63 — .NET Runtime & CLR Internals

46 tests

**BankPerf v0.6**

Lesson 64 — .NET Garbage Collection

60 tests

v0.5 and v0.6 test counts represent Python regression coverage. Actual managed execution remains pending.

**BankPerf v0.7 — Next**

C# Async/Await & Thread Pool Internals

### **16.5 Phase 05 development roadmap**

| Lesson | Topic                                  | BankPerf | Status                    |
| ------ | -------------------------------------- | -------- | ------------------------- |
| 59     | End-to-End Performance Engineering     | v0.1     | Completed                 |
| 60     | Operating System Performance           | v0.2     | Completed                 |
| 61     | CPU & Memory Performance               | v0.3     | Completed                 |
| 62     | Network Performance Engineering        | v0.4     | Completed                 |
| 63     | .NET Runtime & CLR Internals           | v0.5     | Managed execution pending |
| 64     | .NET Garbage Collection                | v0.6     | Managed execution pending |
| 65     | C# Async/Await & Thread Pool Internals | v0.7     | Next                      |
| 66     | ASP.NET Core Performance               | v0.8     | Pending                   |
| 67     | EF Core Performance Engineering        | v0.9     | Pending                   |
| 68     | ADO.NET & Connection Pooling           | v0.10    | Pending                   |
| 69     | Redis Performance Engineering          | v0.11    | Pending                   |
| 70     | Messaging Performance Engineering      | v0.12    | Pending                   |
| 71     | API & Microservices Performance        | v0.13    | Pending                   |
| 72     | Container & Kubernetes Performance     | v0.14    | Pending                   |
| 73     | Distributed Tracing & Profiling        | v0.15    | Pending                   |
| 74     | End-to-End Performance Capstone        | v1.0     | Pending                   |

### **16.6 Master curriculum progress**

Overall curriculum coverage

# **61.54%**

64 of 104 lessons

Phase 05 coverage

# **37.50%**

6 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

6/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

40 lessons remaining. Progress represents curriculum coverage, not independently assessed mastery or completion of every managed laboratory.

# **Next lesson — Lesson 65: C# Async/Await & Thread Pool Internals**

We have now investigated CLR execution, managed object representation, allocation and garbage collection.

The next lesson will connect these mechanisms to asynchronous programming, operating-system I/O completion, thread scheduling, continuation execution and high-concurrency application performance.

### **Proposed BankPerf v0.7 architecture**

\#chatgpt-mermaid-\_r_6ed\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6ed\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ed\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ed\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6ed\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6ed\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6ed\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6ed\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6ed\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6ed\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ed\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ed\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6ed\_ p{margin:0;}#chatgpt-mermaid-\_r_6ed\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6ed\_ .label text,#chatgpt-mermaid-\_r_6ed\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ .node rect,#chatgpt-mermaid-\_r_6ed\_ .node circle,#chatgpt-mermaid-\_r_6ed\_ .node ellipse,#chatgpt-mermaid-\_r_6ed\_ .node polygon,#chatgpt-mermaid-\_r_6ed\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ .rough-node .label text,#chatgpt-mermaid-\_r_6ed\_ .node .label text,#chatgpt-mermaid-\_r_6ed\_ .image-shape .label,#chatgpt-mermaid-\_r_6ed\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6ed\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ .rough-node .label,#chatgpt-mermaid-\_r_6ed\_ .node .label,#chatgpt-mermaid-\_r_6ed\_ .image-shape .label,#chatgpt-mermaid-\_r_6ed\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6ed\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6ed\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ed\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ed\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6ed\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6ed\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ed\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ed\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6ed\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6ed\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ed\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6ed\_ .icon-shape,#chatgpt-mermaid-\_r_6ed\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6ed\_ .icon-shape p,#chatgpt-mermaid-\_r_6ed\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6ed\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6ed\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ed\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6ed\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6ed\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6ed\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6ed\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6ed\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6ed\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ed\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6ed\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ed\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6ed\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6ed\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6ed\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6ed\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ .node rect,#chatgpt-mermaid-\_r_6ed\_ .node circle,#chatgpt-mermaid-\_r_6ed\_ .node ellipse,#chatgpt-mermaid-\_r_6ed\_ .node polygon,#chatgpt-mermaid-\_r_6ed\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6ed\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6ed\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6ed\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6ed\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ed\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf v0.6Async execution laboratoryAsync state-machineexperimentsThread pool diagnosticsBlocking versusasynchronous I/OBounded concurrencyCancellation and deadlinesStarvation and recoveryTask allocation and GCcorrelationStructured performancereport

### **Complete Lesson 65 prompt**

Start Lesson 65 — C# Async/Await & Thread Pool Internals.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include concurrency versus parallelism, synchronous versus asynchronous execution, blocking versus nonblocking I/O, managed threads, operating-system threads, Task, Task\<T>, ValueTask\<T>, IValueTaskSource\<T>, TaskCompletionSource\<T>, awaiters, awaitable patterns, compiler-generated async state machines, AsyncTaskMethodBuilder, continuation registration, state-machine suspension and resumption, synchronous completion, exception propagation and asynchronous allocation.

Include SynchronizationContext, TaskScheduler, ExecutionContext, AsyncLocal\<T>, ConfigureAwait, context propagation, continuation scheduling, RunContinuationsAsynchronously, inline continuations, reentrancy, sync-over-async, deadlocks, thread-pool starvation and asynchronous resource ownership.

Include .NET thread-pool architecture, worker threads, I/O completion processing, global queues, local work-stealing queues, scheduling fairness, hill-climbing, starvation detection, thread injection, blocking compensation, minimum and maximum thread settings, CPU saturation, oversubscription, context switching and runtime-version-specific implementation differences.

Include Windows IOCP, Linux epoll and relevant asynchronous I/O mechanisms, macOS kqueue, socket asynchronous execution, timers, database asynchronous operations and the distinction between true asynchronous I/O and work delegated to blocking worker threads.

Include Task.WhenAll, Task.WhenAny, Parallel.ForEachAsync, SemaphoreSlim, Channel\<T>, bounded queues, producer-consumer pipelines, backpressure, concurrency limiting, rate limiting, CancellationToken, cancellation propagation, timeout versus cancellation, linked cancellation tokens, absolute deadlines, graceful shutdown and structured ownership of outstanding work.

Include mathematical models for concurrency, throughput, Little's Law, service demand, queueing, worker utilization, starvation, thread injection, outstanding I/O, fan-out amplification, tail latency, cancellation overhead, context propagation and managed allocation.

Correlate asynchronous execution with Lessons 59–64, including end-to-end latency, operating-system scheduling, CPU caches, networking, CLR compilation, object lifetime, task allocation, GC pressure, pinned buffers and pooled memory ownership.

Compare .NET asynchronous execution with Java virtual threads, Go goroutines, Python asyncio, JavaScript event loops and native asynchronous I/O where technically relevant.

Implement BankPerf v0.6 to v0.7 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward the unresolved managed compilation and execution limitations from Lessons 63 and 64. Detect actual .NET SDK, runtime, targeting-pack and diagnostic capabilities. Where compatible execution is available, compile and validate inherited RuntimeLab and GcLab projects before claiming managed compatibility.

Implement a bounded C# asynchronous performance laboratory covering synchronous blocking, Task.Run around blocking work, asynchronous waiting, synchronous task completion, Task versus ValueTask, bounded concurrency, asynchronous channels, producer-consumer pipelines, cancellation, deadlines, thread-pool queueing, controlled starvation and recovery.

Where feasible, include actual loopback asynchronous TCP experiments that distinguish timer-based simulated waiting from real socket I/O.

Measure validated operation counts, checksums, elapsed time, throughput, queueing delay, service time, latency percentiles, managed allocation, collection-count deltas, available thread-pool threads, thread count, pending work items, completed work items and process resource consumption.

Clearly distinguish process-wide counters, current-thread measurements and asynchronous work that migrates across threads. Do not misuse GC.GetAllocatedBytesForCurrentThread across await suspension points as a complete asynchronous allocation measurement.

Use bounded workloads, deterministic inputs, independent correctness checks, cancellation-safe resource ownership, explicit timeouts and structured failure reporting. Do not intentionally create uncontrolled starvation or unbounded task accumulation.

If a suitable .NET SDK is unavailable, provide the complete reproducible C# project and execute the Python orchestration, capability detection and regression tests. Explicitly report unavailable managed measurements. Do not fabricate .NET, thread-pool or asynchronous benchmark results.

Implement meaningful regression tests covering configuration validation, checksum validation, latency accounting, concurrency bounds, cancellation-result validation, subprocess failure handling, timeout handling, unavailable runtime handling and inherited compatibility.

Execute the complete inherited and new regression suite.

Include representative CoreCLR and .NET library source-code investigation, async state-machine transformations, IL examples, internal scheduling diagrams, work-stealing diagrams, continuation execution diagrams, C# implementations, BenchmarkDotNet examples, dotnet-counters, dotnet-trace, dotnet-dump, EventPipe, SOS, PerfView and operating-system scheduling diagnostics.

Include enterprise banking scenarios for payment APIs, concurrent transaction validation, database connection-pool exhaustion, downstream service saturation, retry storms, message consumers, settlement pipelines, asynchronous buffer ownership, unknown transaction outcomes, cancellation and financial correctness.

Include practical laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit limitations.

Provide downloadable BankPerf v0.7 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 65 — C# Async/Await & Thread Pool Internals&#x20;

**Lesson 64 completed at the curriculum level.** BankPerf v0.6 was implemented using the actual previous package, all 35 inherited files were preserved, all 60 Python regression tests passed, and archive integrity was verified.

Actual .NET compilation, GC measurements and managed performance validation remain outstanding because the execution environment lacks the .NET SDK. These limitations will carry forward explicitly into Lesson 65.
