# **Lesson 023 — RAM, Virtual Memory, Paging and Allocation**

# **1. Introduction and Engineering Motivation**

In Lesson 022, we investigated how processors access data through registers, CPU caches, memory controllers and DRAM.

We now move one abstraction level higher: **how operating systems and application runtimes manage memory, translate addresses, isolate processes and allocate physical resources.**

Consider a banking server running:

- ASP.NET Core banking APIs.
- SQL Server or PostgreSQL.
- Redis.
- Background payment-processing workers.
- Financial journal reconciliation services.
- Monitoring and security agents.

Each process behaves as though it has its own address space. Multiple processes can even use the same numerical memory address without accessing the same physical memory.

The operating system and processor cooperate to provide this abstraction through virtual memory.

Different virtual address spaces can map identical numerical addresses to different physical frames, or intentionally share physical frames.

Virtual memory is not merely a mechanism for extending RAM using disk storage. It is a fundamental abstraction supporting:

- Process isolation and memory protection.
- Efficient physical-memory allocation.
- Shared libraries and shared memory.
- Demand paging.
- Memory-mapped files.
- Copy-on-write.
- Large and sparse address spaces.
- Controlled memory reclamation.

For a solution architect, these mechanisms directly influence application density, database capacity, container memory limits, latency, scalability and production reliability.

# **2. Prerequisites and Learning Objectives**

This lesson builds on our previous performance, CPU architecture, cache hierarchy and NUMA lessons.

The primary objective is to understand the complete memory lifecycle:

```plaintext
Application allocation
        ↓
Virtual address reservation
        ↓
Operating-system memory mapping
        ↓
Physical page allocation
        ↓
MMU address translation
        ↓
TLB and CPU cache access
        ↓
Physical memory access
        ↓
Reclamation or deallocation
```

By the end of the lesson, the engineering scope includes:

| Area              | Required understanding                                 |
| ----------------- | ------------------------------------------------------ |
| Hardware          | MMU, TLB, physical addresses, page-table walks         |
| Operating system  | Virtual memory, demand paging, reclamation, swapping   |
| Memory allocation | Stack, heap, arenas, fragmentation, allocators         |
| Managed runtime   | .NET managed heap, allocation pressure, GC             |
| Performance       | Page faults, TLB misses, working sets, memory pressure |
| Reliability       | OOM failures, cgroup limits, memory isolation          |
| Architecture      | Application and database RAM capacity planning         |

The detailed garbage collector and managed-runtime internals will be extended in Lesson 029.

# **3. Physical Memory and Virtual Memory Fundamentals**

## **3.1 Physical memory**

Physical memory refers to the hardware-backed memory resources available to the system.

Ordinary RAM is typically implemented using DRAM.

A physical address identifies a location within the system's physical address space. Not every physical address necessarily corresponds to installed DRAM; portions may be reserved for devices and memory-mapped I/O.

If a system has 64 GiB of installed RAM:

\\[ 64\times2^{30}=68,719,476,736\text{ bytes} \\]

The number of bits required to identify that many byte positions in a contiguous range is:

\\[ \log_2(64\times2^{30})=36 \\]

Actual physical address widths and memory maps are processor- and platform-dependent.

## **3.2 Virtual memory**

Virtual memory provides an address-space abstraction that separates the addresses used by programs from physical memory locations.

Suppose two processes access virtual address `0x4000`.

| Process        | Virtual address | Physical address |
| -------------- | --------------- | ---------------- |
| Banking API    | `0x4000`        | `0x12000`        |
| Payment worker | `0x4000`        | `0x87000`        |

The same virtual address can refer to different physical memory.

Conversely, two different virtual addresses may intentionally refer to the same physical memory.

## **3.3 Virtual address space versus physical RAM**

| Property   | Virtual address space                     | Physical RAM                   |
| ---------- | ----------------------------------------- | ------------------------------ |
| Represents | Logical address ranges                    | Hardware memory                |
| Scope      | Typically process-specific                | System-wide                    |
| Size       | Architecture and OS dependent             | Installed and available memory |
| Allocation | Can be sparse or reserved                 | Requires physical backing      |
| Isolation  | Enforced through mappings and permissions | Managed by the OS              |
| Sharing    | Through explicit mappings                 | Physical frames can be shared  |

A process reserving 100 GiB of virtual address space does not necessarily consume 100 GiB of physical RAM.

Reservation, commitment, residency and active usage are different concepts.

## **3.4 Essential terminology**

| Term          | Definition                                                             |
| ------------- | ---------------------------------------------------------------------- |
| Page          | Fixed-size unit of virtual memory                                      |
| Page frame    | Corresponding fixed-size physical-memory unit                          |
| VPN           | Virtual page number                                                    |
| PFN           | Physical frame number                                                  |
| PTE           | Page table entry                                                       |
| MMU           | Memory management unit                                                 |
| TLB           | Translation lookaside buffer                                           |
| VMA           | Virtual memory area, in Linux terminology                              |
| Page fault    | Exception caused by an access requiring memory-management intervention |
| Resident page | Page currently backed by physical memory                               |
| Dirty page    | Page containing modifications relevant to its backing or reclamation   |
| Working set   | Pages actively referenced during a specified interval                  |
| Swap          | Backing storage used for eligible memory pages                         |

# **4. Process Address Spaces and Memory Protection**

## **4.1 Typical process memory layout**

Conceptual process layout. Actual mappings are affected by ASLR, runtime allocation strategies, thread creation and operating-system design.

### **Text segment**

Contains executable machine instructions, commonly mapped with read and execute permissions.

### **Data segment**

Contains initialized static and global variables.

### **BSS**

Contains zero-initialized static storage.

### **Heap**

Contains dynamically allocated objects and allocator-managed regions.

Modern allocators may obtain multiple independent memory mappings rather than using a single contiguous heap.

### **Stack**

Contains function-call state, local variables, return addresses and other execution state, depending on compiler and runtime behavior.

Each thread normally has its own stack.

### **Memory-mapped regions**

Can contain shared libraries, mapped files, anonymous allocations and shared-memory regions.

## **4.2 Memory protection**

Page-table entries carry protection information.

Typical permissions include:

| Permission      | Purpose                               |
| --------------- | ------------------------------------- |
| Read            | Permit reading                        |
| Write           | Permit modification                   |
| Execute         | Permit instruction execution          |
| User/supervisor | Restrict privilege-level access       |
| Present         | Indicate a valid hardware translation |

On x86-64, the precise representation includes read/write, user/supervisor and execute-disable bits rather than three completely independent ordinary read/write/execute bits.

A write to a read-only mapping can generate a page fault. The OS may resolve it through copy-on-write or reject it as an invalid access.

## **4.3 Process isolation**

Process A virtual addressProcess A page tablesProcess B virtual addressProcess B page tablesPhysical frame 1Physical frame 2Shared read-only frame

The operating system controls page tables. Ordinary application code cannot simply choose arbitrary physical frames to access.

This protects one banking process from accidentally reading or modifying another process's private memory.

However, process isolation does not eliminate application vulnerabilities, authorized shared-memory access or hardware side channels.

# **5. Mathematical Foundations of Paging**

## **5.1 Page size and address decomposition**

Let:

- \\(V\\): virtual address.
- \\(P\\): page size in bytes.
- \\(VPN\\): virtual page number.
- \\(d\\): offset within the page.

Then:

\\[ \boxed{VPN=\left\lfloor\frac{V}{P}\right\rfloor} \\]

\\[ \boxed{d=V\bmod P} \\]

The original address can be reconstructed:

\\[ V=VPN\times P+d \\]

After looking up the physical frame number:

\\[ \boxed{PA=PFN\times P+d} \\]

The page offset is preserved during translation.

## **5.2 Offset bits**

For a power-of-two page size:

\\[ P=2^b \\]

The number of offset bits is:

\\[ \boxed{b=\log_2P} \\]

| Page size | Offset bits |
| --------- | ----------- |
| 4 KiB     | 12          |
| 16 KiB    | 14          |
| 64 KiB    | 16          |
| 2 MiB     | 21          |
| 1 GiB     | 30          |

Not every processor or operating system supports every listed page size.

## **5.3 Worked address translation**

Suppose:

```plaintext
Virtual address:       0x12345
Page size:             0x1000 (4096 bytes)
Mapped physical frame: 0xABC
```

Then:

\\[ VPN=\lfloor74565/4096\rfloor=18 \\]

In hexadecimal:

```plaintext
VPN:    0x12
Offset: 0x345
PFN:    0xABC
```

Physical address:

\\[ PA=2748(4096)+837 \\]

\\[ \boxed{PA=11,256,645=0xABC345} \\]

## **5.4 Number of physical page frames**

For physical memory capacity \\(M\\):

\\[ \boxed{N\_{\text{frames}}=\left\lfloor\frac{M}{P}\right\rfloor} \\]

For 64 GiB of RAM and 4 KiB pages:

\\[ N\_{\text{frames}}=\frac{2^{36}}{2^{12}} \\]

\\[ \boxed{N\_{\text{frames}}=16,777,216} \\]

For 2 MiB pages:

\\[ N\_{\text{frames}}=\frac{2^{36}}{2^{21}}=32768 \\]

These are theoretical counts before accounting for reserved or unavailable physical memory.

## **5.5 Flat page-table size**

For a virtual address width \\(v\\), page offset width \\(b\\), and PTE size \\(e\\):

\\[ N\_{\text{virtual pages}}=2^{v-b} \\]

\\[ \boxed{M\_{\text{table}}=2^{v-b}e} \\]

Assume:

- 48-bit virtual addressing.
- 4 KiB pages.
- 8-byte entries.

\\[ M\_{\text{table}}=2^{48-12}(8) \\]

\\[ =2^{39}\text{ bytes} \\]

\\[ \boxed{M\_{\text{table}}=512\text{ GiB}} \\]

A fully allocated flat page table would be extremely expensive for each process.

Hierarchical page tables solve this problem by allocating lower-level tables only for relevant address ranges.

# **6. MMU, Page Tables and x86-64 Address Translation**

## **6.1 Memory management unit**

The MMU is processor hardware responsible for address translation and memory-access protection.

Conceptually:

CPU generates virtualaddressTranslation lookaside bufferPhysical address andpermissionsHardware page-table walkerPage-table hierarchyFill TLBPage-fault handlerSignal or exceptionCache and physical memoryhierarchyHitMissValid mappingMissing or prohibited mappingResolvedInvalid access

The diagram represents the logical dependency. Actual processors may overlap parts of translation and cache lookup.

## **6.2 Page table entries**

A conceptual PTE contains:

```plaintext
+----------------------+------------------------+
| Physical frame number| Protection/status bits |
+----------------------+------------------------+
```

Important x86-64 entry fields include:

- Present.
- Read/write.
- User/supervisor.
- Accessed.
- Dirty, for relevant leaf entries.
- Page-size indication at supported levels.
- Execute-disable.
- Physical-address bits.
- Cache-control attributes.

The exact interpretation depends on the paging level, processor features and whether the entry is present.

The OS may also use non-present entries to encode software-managed state.

## **6.3 Four-level x86-64 paging**

Traditional four-level x86-64 paging uses 48-bit canonical virtual addresses.

For ordinary 4 KiB pages:

Each table contains:

\\[ 2^9=512\text{ entries} \\]

At eight bytes per entry:

\\[ 512(8)=4096\text{ bytes} \\]

Each ordinary page-table structure therefore occupies 4 KiB.

| Level | Name                         | Coverage per entry |
| ----- | ---------------------------- | ------------------ |
| 4     | PML4                         | 512 GiB            |
| 3     | Page-directory-pointer table | 1 GiB              |
| 2     | Page directory               | 2 MiB              |
| 1     | Page table                   | 4 KiB              |

## **6.4 Internal page-table walk**

Each selected non-leaf entry identifies the next table. A leaf entry identifies the physical mapping.

Without cached translations or cached page-table entries, a four-level walk may require four dependent page-table memory accesses before the actual data access.

## **6.5 Five-level paging**

Five-level paging adds a PML5 level.

The significant address width becomes 57 bits:

\\[ 9+9+9+9+9+12=57 \\]

| Feature                                  | Four-level | Five-level |
| ---------------------------------------- | ---------- | ---------- |
| Significant virtual-address bits         | 48         | 57         |
| Page-table levels                        | 4          | 5          |
| Theoretical canonical address-space size | 256 TiB    | 128 PiB    |
| Typical lower canonical half             | 128 TiB    | 64 PiB     |
| Maximum ordinary walk depth              | 4          | 5          |

Five-level paging requires hardware and OS support.

Canonical addressing requires upper address bits to follow the architecture's sign-extension rules. A 64-bit pointer does not imply that every possible 64-bit numerical address is valid.

## **6.6 Hierarchical page-table memory calculation**

Consider a contiguous, appropriately aligned 1 GiB mapping using 4 KiB pages.

Number of leaf mappings:

\\[ \frac{2^{30}}{2^{12}}=262144 \\]

Number of leaf page-table pages:

\\[ \frac{262144}{512}=512 \\]

Leaf page-table memory:

\\[ 512(4096)=2\text{ MiB} \\]

For a newly constructed isolated four-level hierarchy, an additional root, PDPT and page-directory page may be needed:

\\[ M\_{\text{total}}=2\text{ MiB}+12\text{ KiB} \\]

Existing tables may be reused, and unaligned mappings can require additional tables.

Using one supported, aligned 1 GiB huge-page mapping eliminates the ordinary leaf page tables for that region.

# **7. Translation Lookaside Buffers (TLB)**

## **7.1 Why the TLB is necessary**

Without a translation cache, every memory reference could require several additional memory accesses to traverse page tables.

For a four-level page-table hierarchy, the worst-case logical sequence is:

```plaintext
Read PML4 entry
Read PDPT entry
Read page-directory entry
Read page-table entry
Read requested data
```

This would impose considerable overhead on ordinary instruction execution.

The TLB solves this problem by caching recently used address translations.

A TLB entry conceptually contains:

```plaintext
Virtual page number
Physical frame number
Address-space identifier
Page size
Access permissions
Additional translation attributes
```

## **7.2 Internal TLB hierarchy**

Modern processors may implement multiple translation caches.

Illustrative translation hierarchy. Actual TLB levels, sharing arrangements and capacities depend on the processor.

| Component        | Responsibility                            |
| ---------------- | ----------------------------------------- |
| ITLB             | Instruction-address translations          |
| DTLB             | Data load/store translations              |
| Second-level TLB | Additional cached translations            |
| Page-walk cache  | Intermediate paging-structure information |
| Hardware walker  | Resolve translations missing from the TLB |

## **7.3 TLB hit versus TLB miss**

A TLB hit provides the necessary cached translation.

A TLB miss requires obtaining the translation through another translation-cache level or a page-table walk.

**A TLB miss is not a page fault.**

| Event            | Meaning                                              | OS intervention normally required? |
| ---------------- | ---------------------------------------------------- | ---------------------------------- |
| TLB hit          | Translation cached                                   | No                                 |
| TLB miss         | Translation not cached at that level                 | No                                 |
| CPU cache miss   | Requested data absent from a cache level             | No                                 |
| Minor page fault | Mapping requires OS intervention without storage I/O | Yes                                |
| Major page fault | Fault requires storage-related I/O                   | Yes                                |
| Invalid access   | Mapping or permission violation cannot be resolved   | Yes                                |

A resident physical page can experience many TLB misses without generating a single page fault.

## **7.4 TLB reach**

TLB reach is the theoretical amount of virtual memory that a collection of translation entries can cover.

For \\(E\\) entries and page size \\(P\\):

\\[ \boxed{R\_{\text{TLB}}=EP} \\]

Assume an illustrative TLB containing 64 usable entries for a particular page size.

| Page size | Entries | Theoretical reach |
| --------- | ------- | ----------------- |
| 4 KiB     | 64      | 256 KiB           |
| 16 KiB    | 64      | 1 MiB             |
| 64 KiB    | 64      | 4 MiB             |
| 2 MiB     | 64      | 128 MiB           |
| 1 GiB     | 64      | 64 GiB            |

Actual processors may have different entry counts for different page sizes. Associativity and access patterns can also reduce effective reach.

## **7.5 TLB invalidation and shootdowns**

When the operating system changes a mapping, stale cached translations may need to be invalidated.

Examples include:

- Unmapping memory.
- Changing page permissions.
- Migrating physical pages.
- Reclaiming mapped memory.
- Changing copy-on-write mappings.

If multiple cores have cached the affected translation, the OS may need to coordinate invalidation across those cores.

This is called a TLB shootdown.

Core 1Core 0Page tablesOperating systemCore 1Core 0Page tablesOperating systemModify mappingInvalidate affected translationInvalidate affected translationAcknowledgeAcknowledgeComplete required synchronization

Frequent mapping changes in heavily multithreaded applications can introduce scalability costs.

Address-space identifiers, including x86 PCIDs where supported and enabled, help distinguish cached translations belonging to different address spaces and can reduce unnecessary invalidation during context switches.

# **8. Demand Paging, Page Faults and Memory Access Timelines**

## **8.1 Demand paging**

Demand paging delays the establishment of physical backing or page-table mappings until memory is actually needed.

Suppose an application reserves a 1 GiB anonymous virtual memory region but writes to only 10 MiB.

It does not necessarily need 1 GiB of resident physical memory.

Reserve virtual regionAccess first pagePage faultKernel allocates or locatesbackingInstall page-table mappingRestart instructionContinue execution

This enables efficient use of sparse address spaces and large allocator reservations.

## **8.2 Minor page faults**

A minor page fault can be resolved without the storage I/O associated with a major fault.

Examples include:

- First write to an anonymous page.
- Establishing a mapping to an already cached file page.
- Copy-on-write when the required source page is resident.
- Establishing mappings for shared zero-filled memory.

Minor faults are not free.

The kernel may need to allocate a frame, zero memory, update accounting, modify page tables and perform synchronization.

## **8.3 Major page faults**

A major page fault requires storage-related I/O to resolve the access.

Examples can include:

- Reading a file-backed page that is not cached.
- Retrieving a previously swapped-out anonymous page.

Major faults may produce much greater latency than ordinary memory accesses.

| Operation                     | Illustrative latency scale                       |
| ----------------------------- | ------------------------------------------------ |
| L1 cache access               | Around 1 ns                                      |
| DRAM access                   | Tens to hundreds of ns                           |
| TLB miss with page-table walk | Tens to hundreds of ns or more                   |
| Minor page fault              | Microseconds or more                             |
| Major page fault              | Hundreds of microseconds to milliseconds or more |

These are orders of magnitude, not platform guarantees.

## **8.4 Page-fault execution timeline**

## **8.5 First-touch allocation**

On Linux, newly mapped anonymous memory may initially have no private physical page allocated.

A read may be satisfied using a shared zero page. A subsequent write requires a private writable page.

On NUMA systems, the CPU performing the first allocation-triggering access can influence physical placement, subject to memory policy and available resources.

This connects directly to Lesson 022.

For example, a database buffer pool initialized entirely by a worker on one NUMA node may have less favorable locality for workers on other nodes.

## **8.6 Invalid page faults**

Not every page fault is recoverable.

An application may attempt to:

- Access an unmapped address.
- Write to a protected read-only region.
- Execute non-executable memory.
- Access a guard page.

The OS may deliver a signal such as `SIGSEGV` on Linux or an access violation on Windows.

Memory protection is therefore both a resource-management mechanism and a correctness boundary.

# **9. Mathematical Performance Models and Interactive Calculators**

## **9.1 Effective memory access time with TLB misses**

Define:

- \\(t_T\\): exposed TLB lookup cost.
- \\(t_M\\): ordinary data-access cost.
- \\(m_T\\): TLB miss probability.
- \\(t_W\\): additional page-table walk cost.

For a simplified serial execution model:

\\[ EAT=(1-m_T)(t_T+t_M) +m_T(t_T+t_W+t_M) \\]

Expanding:

\\[ \boxed{EAT=t_T+t_M+m_Tt_W} \\]

Assume:

- TLB lookup: 1 ns.
- Data access: 80 ns.
- Additional page-table walk: 200 ns.
- TLB miss rate: 2%.

\\[ EAT=1+80+0.02(200) \\]

\\[ \boxed{EAT=85\text{ ns}} \\]

| TLB miss rate | Modeled effective access time |
| ------------- | ----------------------------- |
| 0%            | 81 ns                         |
| 0.1%          | 81.2 ns                       |
| 1%            | 83 ns                         |
| 2%            | 85 ns                         |
| 5%            | 91 ns                         |
| 10%           | 101 ns                        |
| 20%           | 121 ns                        |

Real processors may overlap TLB lookup, cache access, page walks and independent instructions. The formula is an analytical approximation, not a complete processor timing model.

## **9.2 Page-fault probability and latency amplification**

Let:

- \\(p_m\\): minor fault probability per memory reference.
- \\(p_M\\): major fault probability per memory reference.
- \\(T_m\\): additional minor fault penalty.
- \\(T_M\\): additional major fault penalty.
- \\(T_0\\): ordinary effective memory access time.

Then:

\\[ \boxed{ E[T]=T_0+p_mT_m+p_MT_M } \\]

Assume:

\\[ T_0=80\text{ ns} \\]

\\[ T_m=5\text{ μs}=5000\text{ ns} \\]

\\[ T_M=1\text{ ms}=1000000\text{ ns} \\]

If one in 100,000 memory references generates a major fault:

\\[ p_M=10^{-5} \\]

Ignoring minor faults:

\\[ E[T]=80+10^{-5}(1000000) \\]

\\[ \boxed{E[T]=90\text{ ns}} \\]

Even this small major fault probability increases modeled mean access time by 12.5%.

0 ns300 ns600 ns900 ns1.2K ns01510501001000

*Horizontal axis: major faults per million memory references. Assumes an additional 1 ms penalty per fault.*

For latency-sensitive banking services, the impact on individual requests and p99 latency can be more important than the impact on the global mean.

## **9.3 Interactive virtual-address translation calculator**

The following calculator models a single virtual-page-to-physical-frame mapping. It is not connected to the operating system's actual page tables.

iframe

For huge pages, the translation terminates at a higher paging level, so fewer index fields are required.

## **9.4 Interactive TLB reach and latency calculator**

iframe

# **10. Huge Pages, Memory Mapping and Copy-on-Write**

## **10.1 Huge pages**

Huge pages map larger contiguous memory regions using a single translation entry.

On supported x86-64 platforms:

| Page size | Leaf mapping level | Maximum walk depth |
| --------- | ------------------ | ------------------ |
| 4 KiB     | Page table         | 4                  |
| 2 MiB     | Page directory     | 3                  |
| 1 GiB     | PDPT               | 2                  |

Larger pages can reduce:

- TLB pressure.
- Page-table memory consumption.
- Page-table walk depth.
- Some allocation and fault-handling overhead.

They can also introduce:

- Greater internal fragmentation.
- More expensive individual allocations.
- Memory compaction overhead.
- Coarser memory-management granularity.
- Potential NUMA placement challenges.

## **10.2 Worked huge-page calculation**

Consider an 80 GiB database buffer pool.

| Page size | Required leaf mappings |
| --------- | ---------------------- |
| 4 KiB     | 20,971,520             |
| 2 MiB     | 40,960                 |
| 1 GiB     | 80                     |

The reduction from 4 KiB to 2 MiB is:

\\[ \frac{2\text{ MiB}}{4\text{ KiB}}=512 \\]

Leaf mapping count decreases by a factor of 512.

This does **not** imply a 512-fold database performance improvement.

Only the translation-related component of execution benefits, and the achievable improvement depends on access patterns and hardware support.

## **10.3 Transparent Huge Pages (THP)**

Linux supports mechanisms that can transparently use larger pages for eligible memory regions.

Common policy modes include:

| Mode      | General behavior                                               |
| --------- | -------------------------------------------------------------- |
| `always`  | Attempt transparent huge-page allocation for eligible mappings |
| `madvise` | Prefer huge pages for appropriately advised regions            |
| `never`   | Disable the relevant automatic huge-page policy                |

Modern Linux kernels may expose additional per-size THP settings.

Applications can provide hints using:

```c
madvise(address, length, MADV_HUGEPAGE);
```

Or request ordinary pages:

```c
madvise(address, length, MADV_NOHUGEPAGE);
```

A successful `madvise()` call does not guarantee that every page in the region is backed by a huge page.

Inspect actual backing through operating-system metrics, including relevant fields in `/proc/<PID>/smaps`.

## **10.4 Explicit huge pages versus THP**

| Property                  | Explicit HugeTLB pages          | Transparent huge pages         |
| ------------------------- | ------------------------------- | ------------------------------ |
| Management                | Explicit reservation/allocation | Kernel-managed                 |
| Application awareness     | Often required                  | May be transparent             |
| Allocation predictability | Depends on reserved pool        | Depends on runtime conditions  |
| Reclamation               | Special handling                | More integrated with normal VM |
| Configuration             | Platform-specific               | Policy and advice driven       |

Database engines may have specific recommendations for huge pages. Follow engine and platform documentation rather than applying a universal setting.

## **10.5 Anonymous versus file-backed memory**

| Property           | Anonymous memory                     | File-backed memory                        |
| ------------------ | ------------------------------------ | ----------------------------------------- |
| Typical use        | Heap, stacks, private data           | Executables, libraries, mapped files      |
| Initial contents   | Usually zero-filled                  | File contents                             |
| Persistent backing | No ordinary source file              | Associated file                           |
| Reclamation        | May require swap or discard          | Clean pages may be discarded and reloaded |
| Sharing            | Possible with appropriate mechanisms | Common for shared mappings                |

## **10.6 Memory-mapped files**

Memory mapping associates a file region with virtual addresses.

Application virtual addressMapped file regionPage-table entryPhysical page in page cacheBacking fileDemand readWriteback where applicable

Instead of explicitly calling `read()` for every operation, the application can access mapped bytes using ordinary memory instructions.

The OS manages page residency and file-backed fault handling.

### **Mapping types**

| Mapping         | Behavior                                                                  |
| --------------- | ------------------------------------------------------------------------- |
| `MAP_SHARED`    | Changes can be visible through shared mappings and propagated to the file |
| `MAP_PRIVATE`   | Private modifications use copy-on-write                                   |
| `MAP_ANONYMOUS` | Mapping is not backed by an ordinary file                                 |

Memory mapping can reduce explicit copying in some workloads, but does not eliminate storage I/O, page faults or synchronization requirements.

## **10.7 Copy-on-write (COW)**

Copy-on-write allows processes to share physical pages until a private modification becomes necessary.

**Before modification**

**After process B writes**

This is commonly used by Unix-like `fork()` implementations and private file mappings.

Suppose a process forks while holding 1 GiB of shareable private anonymous memory.

If the child subsequently modifies 10% of those pages, approximately 102.4 MiB of additional physical page data may be required under an idealized base-page COW model.

Actual overhead depends on mapping types, page sizes, page tables and subsequent writes by both processes.

## **10.8 Banking implications of memory-mapped files**

Suitable use cases may include:

- Read-only financial reference datasets.
- Large historical journal indexes.
- Immutable analytical data.
- Shared lookup tables.
- Selected database storage-engine implementations.

Important limitations include file truncation, unexpected page-fault latency, synchronization, crash consistency and sensitive-data handling.

A mapped write becoming visible to another process does not necessarily mean that the write is durable on persistent storage.

Financial durability requires explicit, correctly designed persistence semantics.

# **11. RSS, PSS, Working Sets and Memory Capacity**

## **11.1 Virtual memory size (VMS)**

Virtual memory size describes the total mapped virtual address ranges of a process, according to the reporting tool's definition.

It can include:

- Reserved or sparsely backed regions.
- Executable mappings.
- Shared libraries.
- Anonymous memory.
- Thread stacks.
- Memory-mapped files.

A large VMS does not necessarily indicate high physical RAM consumption.

## **11.2 Resident set size (RSS)**

RSS measures resident pages mapped into a process.

A shared physical page can be counted in the RSS of multiple processes.

Therefore:

\\[ \sum_i RSS_i \\]

may substantially exceed the physical memory actually consumed by those processes collectively.

## **11.3 Proportional set size (PSS)**

PSS apportions shared resident pages among the processes mapping them.

For a resident page of size \\(P\\) shared by \\(k\\) processes:

\\[ \boxed{PSS\_{\text{per process}}=\frac{P}{k}} \\]

Consider three banking worker processes:

- Each has 200 MiB private resident memory.
- All share 300 MiB of resident file-backed data.

| Metric                         | Per process | Combined  |
| ------------------------------ | ----------- | --------- |
| Private resident memory        | 200 MiB     | 600 MiB   |
| RSS                            | 500 MiB     | 1,500 MiB |
| PSS                            | 300 MiB     | 900 MiB   |
| Physical page data represented | —           | 900 MiB   |

This is why adding process RSS values can overestimate actual physical usage.

## **11.4 Unique set size (USS)**

USS is commonly used to describe resident memory unique to a process.

It is useful for estimating how much private resident memory could become reclaimable when a process exits, subject to other system references and accounting details.

## **11.5 Committed memory**

Committed memory represents a form of backing commitment or accounting, depending on the operating system.

Distinguish:

```plaintext
Reserved address space
        ≠
Committed memory
        ≠
Resident physical memory
        ≠
Actively accessed working set
```

Windows exposes explicit reserve and commit operations through APIs such as `VirtualAlloc`.

Linux uses different allocation and overcommit accounting semantics. System-wide `Committed_AS` is not equivalent to RSS.

## **11.6 Working-set model**

The working set of a process over a reference window \\(\Delta\\) can be defined as:

\\[ \boxed{ W(t,\Delta)= \\{p_i\mid p_i\text{ referenced during }(t-\Delta,t]\\} } \\]

Its memory footprint is approximately:

\\[ M_W=|W(t,\Delta)|P \\]

for uniform page sizes.

A banking application may map 20 GiB of historical data but actively access only 2 GiB during ordinary operation.

Its working set changes when:

- Traffic increases.
- Customers request older statements.
- Batch processing starts.
- Cache contents change.
- Database queries access different indexes.

Active working setResident memory

0 GiB2 GiB4 GiB6 GiB8 GiB00:0004:0008:0012:0016:0020:0023:00

*Illustrative banking workload. Resident memory can remain high after the active working set decreases.*

## **11.7 Allocation rate versus retained memory**

Suppose a service processes 2,000 requests per second and allocates 128 KiB per request.

\\[ A=2000(128\text{ KiB}) \\]

\\[ \boxed{A=250\text{ MiB/s}} \\]

If the average lifetime of these allocated bytes is 200 ms:

\\[ M\_{\text{live}}\approx A\times T\_{\text{lifetime}} \\]

\\[ M\_{\text{live}}\approx250(0.2)=50\text{ MiB} \\]

A service can have a high allocation rate but relatively little live memory.

Nevertheless, the allocator and garbage collector must process that allocation activity.

This is a byte-weighted application of Little's Law, assuming a stable allocation process and representative average byte lifetime.

# **12. Page Replacement, Reclamation and Swapping**

## **12.1 Why page replacement is necessary**

Physical memory is finite.

When additional pages are needed, the OS may reclaim existing pages.

Potential candidates include:

- Clean file-backed pages.
- Dirty file-backed pages after appropriate writeback.
- Eligible anonymous pages through swap.
- Reclaimable kernel caches.

Pinned, locked or otherwise unreclaimable memory requires different treatment.

## **12.2 FIFO page replacement**

First-in, first-out evicts the page that has been resident longest.

Example with three available frames:

```plaintext
Reference sequence: 1, 2, 3, 1, 4
```

| Reference | Frames, oldest first | Result |
| --------- | -------------------- | ------ |
| 1         | 1                    | Fault  |
| 2         | 1, 2                 | Fault  |
| 3         | 1, 2, 3              | Fault  |
| 1         | 1, 2, 3              | Hit    |
| 4         | 2, 3, 4              | Fault  |

Page 1 is evicted despite being recently accessed.

FIFO can also exhibit Belady's anomaly, where increasing frame capacity increases faults for certain reference sequences.

## **12.3 LRU page replacement**

Least recently used evicts the page whose most recent reference is oldest.

For the same sequence:

| Reference | Frames, least recent first | Result |
| --------- | -------------------------- | ------ |
| 1         | 1                          | Fault  |
| 2         | 1, 2                       | Fault  |
| 3         | 1, 2, 3                    | Fault  |
| 1         | 2, 3, 1                    | Hit    |
| 4         | 3, 1, 4                    | Fault  |

LRU preserves recently used pages but maintaining exact global recency can be expensive.

## **12.4 Clock replacement algorithm**

Clock approximates recency using a circular list and reference bits.

Algorithm:

1. Inspect the frame at the clock hand.
2. If its reference bit is zero, select it for replacement.
3. Otherwise, clear the reference bit and advance.
4. Repeat until a candidate is found.

Real OS reclaim mechanisms are more sophisticated. Linux can use traditional active/inactive LRU-based mechanisms or multigenerational LRU, depending on kernel configuration.

## **12.5 File-system page cache**

Linux uses available RAM to cache file data.

For example:

```plaintext
First read of journal file:
Storage → Page cache → Application

Subsequent cached read:
Page cache → Application
```

A system with little completely unused RAM is not necessarily experiencing memory pressure.

Reclaimable cache memory may be available when applications need it.

For Linux capacity analysis, `MemAvailable` is generally more informative than `MemFree` alone.

## **12.6 Memory reclamation**

Reclamation can happen:

- In background kernel activity.
- Directly in the allocation path.
- Under system-wide memory pressure.
- Under memory-cgroup pressure.

Direct reclaim can delay an application allocation, even if the process is not yet encountering an OOM condition.

This can contribute to tail-latency spikes.

## **12.7 Swapping**

Swapping allows eligible anonymous pages to be moved to backing storage.

A simplified lifecycle:

Resident anonymous pageMemory pressureSwap-outPhysical frame reclaimedApplication accesses pagePage fault and swap-in

Swap can provide additional flexibility and prevent some immediate memory failures.

However, frequently accessed banking data that is repeatedly swapped can produce unacceptable latency.

## **12.8 Thrashing**

Thrashing occurs when the system spends excessive time moving pages into and out of physical memory instead of performing useful application work.

Suppose:

\\[ \sum_i W_i=48\text{ GiB} \\]

but only 32 GiB is effectively available for those working sets.

The deficit is:

\\[ 48-32=16\text{ GiB} \\]

This creates a risk of persistent reclamation and refaulting, depending on actual access patterns.

A typical failure progression is:

```plaintext
Working-set growth
       ↓
Memory pressure
       ↓
Reclamation and page faults
       ↓
Higher request latency
       ↓
More in-flight requests
       ↓
More retained request memory
       ↓
Further memory pressure
```

This is a positive feedback loop connecting memory management to the concurrency and capacity models from Phase 02.

# **13. Memory Allocation, Fragmentation and Managed Heaps**

## **13.1 Stack allocation**

Stack allocation commonly uses a stack pointer to reserve or release function-local storage.

Conceptually:

```plaintext
Enter function
    Adjust stack pointer
    Use local storage
    Restore stack pointer
Return
```

Advantages include:

- Low allocation overhead.
- Strong locality.
- Automatic lifetime management.

Limitations include finite stack capacity and lifetime restrictions.

A local variable is not guaranteed to occupy stack memory; compilers may keep it in registers, eliminate it or transform its storage.

## **13.2 Heap allocation**

Heap allocation supports dynamically sized data and lifetimes that are not tied directly to a function call.

Examples:

```c
void *buffer = malloc(4096);
free(buffer);
```

```csharp
byte[] buffer = new byte[4096];
```

These operations have different semantics.

Native allocation typically requires explicit ownership management. Managed allocation uses runtime-managed object lifetimes.

## **13.3 Native allocator architecture**

Conceptual allocator architecture. Implementations differ across glibc malloc, jemalloc, mimalloc, tcmalloc and other allocators.

Allocators commonly obtain larger regions from the OS and subdivide them into application allocations.

Calling `malloc()` does not necessarily invoke a system call.

Calling `free()` does not necessarily return physical memory immediately to the OS.

## **13.4 Free lists and allocation strategies**

| Strategy              | Mechanism                              | Trade-off                              |
| --------------------- | -------------------------------------- | -------------------------------------- |
| First fit             | Select first sufficiently large block  | Simple, potentially fragmented         |
| Best fit              | Select smallest adequate block         | May produce small unusable gaps        |
| Next fit              | Continue search from previous position | Different locality and search behavior |
| Segregated free lists | Group blocks by size                   | Fast selection, rounding overhead      |
| Coalescing            | Merge adjacent free blocks             | Reduces some external fragmentation    |

## **13.5 Buddy allocation**

A buddy allocator divides memory into power-of-two-sized blocks.

For a 64 KiB region, a request for 12 KiB may be satisfied using a 16 KiB block.

64 KiB32 KiB32 KiB free16 KiB allocated16 KiB free

The allocated block wastes:

\\[ 16-12=4\text{ KiB} \\]

If both buddies become free, they may be merged into a larger block.

Linux uses buddy-style allocation for physical pages, with additional mechanisms for zones, migration types and per-CPU page lists.

## **13.6 Slab allocation**

Slab-style allocators maintain collections of similarly sized objects.

For example, a kernel may repeatedly allocate objects representing file-system metadata or networking structures.

A slab allocator can improve:

- Allocation speed.
- Object reuse.
- Cache locality.
- Metadata efficiency.

Linux commonly uses SLUB for kernel object allocation. This is distinct from ordinary application-level `malloc()`.

## **13.7 Arenas**

Arenas are allocator-managed regions or allocation domains.

Multiple arenas can reduce contention between allocating threads.

However, memory can become stranded in separate arenas, and a process may retain more memory than the live application objects require.

This creates a trade-off between allocation scalability and memory efficiency.

## **13.8 Internal fragmentation**

Internal fragmentation is unused space inside allocated blocks.

For requested size \\(r\\) and allocated size \\(a\\):

\\[ F\_{\text{internal}}=a-r \\]

As a fraction of allocated space:

\\[ \boxed{ f\_{\text{internal}}=\frac{a-r}{a} } \\]

For a 65-byte request rounded to a 128-byte size class:

\\[ F=128-65=63\text{ bytes} \\]

\\[ f=\frac{63}{128}=49.22\\% \\]

This excludes additional allocator metadata.

## **13.9 External fragmentation**

External fragmentation occurs when free memory is divided into separate regions that cannot satisfy a particular contiguous allocation.

One descriptive fragmentation indicator is:

\\[ F\_{\text{external}}= 1-\frac{B\_{\max}}{B\_{\text{free}}} \\]

For 32 KiB free and a largest free block of 8 KiB:

\\[ F\_{\text{external}}=1-\frac8{32}=75\\% \\]

This is a simplified indicator, not a universal allocator metric.

Virtual address contiguity and physical address contiguity are also different: ordinary paging can map noncontiguous physical frames into a contiguous virtual region.

## **13.10 Memory alignment**

For alignment \\(A\\), a rounded size is:

\\[ \boxed{ S\_{\text{aligned}}= \left\lceil\frac{S}{A}\right\rceil A } \\]

For 8-byte alignment and a 19-byte request:

\\[ S\_{\text{aligned}}=24 \\]

Padding:

\\[ 24-19=5\text{ bytes} \\]

For millions of small objects, alignment and metadata overhead can become significant.

## **13.11 Interactive allocation and fragmentation calculator**

iframe

## **13.12 .NET managed heap fundamentals**

The .NET runtime manages object allocation and reclamation through garbage collection.

Application new objectManaged allocation contextManaged heapGeneration 0Generation 1Generation 2Large object heapGC identifies reachableobjectsReclaim or compact whereapplicableSurvives collectionSurvives collection

The diagram simplifies actual allocation and promotion behavior.

| Area         | Typical role                                             |
| ------------ | -------------------------------------------------------- |
| Generation 0 | Recently allocated objects                               |
| Generation 1 | Intermediate-lived objects                               |
| Generation 2 | Longer-lived objects                                     |
| LOH          | Large objects                                            |
| POH          | Objects explicitly allocated into the pinned object heap |

The default large-object threshold is generally 85,000 bytes of total object size, with runtime-specific configuration considerations.

Large arrays used for statement generation, serialization or file processing can therefore enter the LOH.

## **13.13 Allocation pressure and garbage collection**

Suppose an API allocates 100 KiB per request at 5,000 RPS:

\\[ A=5000(100\text{ KiB}) \\]

\\[ \boxed{A\approx488.28\text{ MiB/s}} \\]

Even if most objects become unreachable quickly, the runtime must manage this allocation stream.

Potential consequences include:

- More frequent garbage collection.
- Increased CPU consumption.
- Allocation stalls.
- GC-related latency variability.
- Larger heap reservations.
- Fragmentation and retained segments.

The GC heap size is not the same as total process RSS. Native libraries, JIT code, stacks, mapped files and runtime structures consume additional memory.

# **14. Memory Pressure, OOM Handling and Production Investigation**

## **14.1 Linux memory overcommit**

Linux can permit applications to reserve or allocate virtual memory beyond the physical memory immediately available.

This is useful because applications frequently reserve memory that they never fully access.

However, successful allocation does not always guarantee that all future page accesses can be satisfied.

Linux exposes the overcommit policy through:

```bash
cat /proc/sys/vm/overcommit_memory
```

| Value | General policy                 |
| ----- | ------------------------------ |
| 0     | Heuristic overcommit           |
| 1     | Allow overcommit               |
| 2     | Stricter commitment accounting |

For strict accounting, a simplified commit-limit model is:

\\[ CommitLimit\approx Swap+ RAM\_{\text{eligible}}\times \frac{overcommit\\\_ratio}{100} \\]

Explicit configuration, reserved huge pages and other kernel details affect the actual calculation.

Inspect the actual values:

```bash
grep -E 'CommitLimit|Committed_AS' /proc/meminfo
```

## **14.2 Out-of-memory handling**

When Linux cannot satisfy memory demand through available memory and permitted reclamation, it may invoke OOM handling.

Possible outcomes include:

- Allocation failure.
- Termination of a selected process.
- Memory-cgroup-local OOM handling.
- Container restart by an orchestration system.
- Service availability degradation.

The Linux OOM killer considers process eligibility and memory-related scoring. It does not simply kill whichever process most recently requested memory.

Relevant process information includes:

```bash
cat /proc/<PID>/oom_score
cat /proc/<PID>/oom_score_adj
```

Changing OOM priorities without understanding failure-domain consequences can move failures to other critical services.

## **14.3 Linux memory cgroups**

Containers typically use operating-system resource controls rather than independent physical memory hardware.

For cgroup v2:

| Interface             | Purpose                              |
| --------------------- | ------------------------------------ |
| `memory.current`      | Current accounted memory usage       |
| `memory.max`          | Hard memory limit                    |
| `memory.high`         | Reclamation and throttling threshold |
| `memory.low`          | Best-effort memory protection        |
| `memory.min`          | Stronger memory protection           |
| `memory.events`       | Memory pressure and OOM event counts |
| `memory.stat`         | Memory usage breakdown               |
| `memory.swap.current` | Accounted swap usage                 |
| `memory.swap.max`     | Swap usage limit                     |
| `memory.pressure`     | Pressure Stall Information           |

A cgroup can encounter an OOM condition even while the host has available physical memory.

## **14.4 Pressure Stall Information (PSI)**

PSI measures time during which tasks experience resource-related stalls.

For memory pressure:

```bash
cat /proc/pressure/memory
```

Typical output structure:

```plaintext
some avg10=... avg60=... avg300=... total=...
full avg10=... avg60=... avg300=... total=...
```

- `some`: at least some tasks are stalled.
- `full`: all non-idle tasks in the measured scope are simultaneously stalled.

The rolling averages describe recent stall-time percentages.

Memory PSI can reveal performance degradation that is not obvious from memory utilization percentages alone.

## **14.5 Linux memory investigation commands**

```bash
free -h

cat /proc/meminfo

vmstat 1

pmap -x <PID>

cat /proc/<PID>/smaps_rollup

cat /proc/<PID>/status

cat /proc/pressure/memory
```

Inspect cgroup metrics where the current cgroup exposes them:

```bash
cat /sys/fs/cgroup/memory.current
cat /sys/fs/cgroup/memory.max
cat /sys/fs/cgroup/memory.events
cat /sys/fs/cgroup/memory.stat
cat /sys/fs/cgroup/memory.pressure
```

Investigate huge pages:

```bash
cat /sys/kernel/mm/transparent_hugepage/enabled

grep -E 'Huge|AnonHuge' /proc/meminfo
```

Investigate hardware events where supported:

```bash
perf stat \
  -e page-faults,minor-faults,major-faults \
  ./memory_benchmark
```

TLB-related hardware events:

```bash
perf list
```

Select supported processor-specific events rather than assuming that generic TLB event names have identical meanings on all CPUs.

## **14.6 .NET memory investigation**

Useful .NET diagnostic tools include:

| Tool              | Purpose                                                  |
| ----------------- | -------------------------------------------------------- |
| `dotnet-counters` | Runtime counters and live trends                         |
| `dotnet-gcdump`   | Managed heap object investigation                        |
| `dotnet-dump`     | Process dump and heap analysis                           |
| `dotnet-trace`    | Runtime events and allocation profiling                  |
| PerfView          | GC and allocation investigation, particularly on Windows |
| BenchmarkDotNet   | Controlled .NET microbenchmarks                          |

For example:

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime
```

Counter names and availability vary by runtime and diagnostic-tool version.

Monitor allocation rate, GC frequency, GC pause duration, heap size, working set and CPU consumption together.

# **15. Standalone Implementations and Actual Controlled Experiments**

The experiments below separate three kinds of evidence:

| Evidence            | Meaning                                                            |
| ------------------- | ------------------------------------------------------------------ |
| Analytical model    | Derived from equations and assumptions                             |
| Executed simulation | Actual execution of a simplified software model                    |
| Native measurement  | Actual timing or resource measurement in the available environment |

## **15.1 Actual execution environment**

I inspected the available environment and executed native C and Python experiments.

| Property                        | Actual observation                   |
| ------------------------------- | ------------------------------------ |
| Architecture                    | x86-64                               |
| Base operating-system page size | 4,096 bytes                          |
| C compiler                      | GCC available                        |
| Python                          | Available                            |
| .NET SDK                        | Not available on the executable path |
| Transparent huge-page policy    | `always [madvise] never`             |
| Exposed cgroup memory limit     | 4 GiB                                |
| Exposed cgroup swap limit       | `max`                                |

The swap-limit value does not establish that physical swap storage is available.

The experiments were deliberately kept well below the exposed memory limit. I did not induce system-wide memory exhaustion or OOM termination.

## **15.2 Python — virtual address translation simulator**

The following standalone implementation models a flat software page table with page-level permissions.

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class PageEntry:
    frame: int
    readable: bool = True
    writable: bool = False
    executable: bool = False


class PageFault(Exception):
    pass


class ProtectionFault(PageFault):
    pass


class VirtualMemory:
    def __init__(self, page_size=4096):
        if page_size <= 0:
            raise ValueError("Invalid page size")

        if page_size & (page_size - 1):
            raise ValueError(
                "Page size must be a power of two"
            )

        self.page_size = page_size
        self.page_table = {}

    def map_page(self, vpn, entry):
        if vpn < 0 or entry.frame < 0:
            raise ValueError("Invalid page number")

        self.page_table[vpn] = entry

    def unmap_page(self, vpn):
        self.page_table.pop(vpn, None)

    def translate(self, address, operation="read"):
        if address < 0:
            raise ValueError("Negative address")

        if operation not in (
            "read", "write", "execute"
        ):
            raise ValueError("Invalid operation")

        vpn, offset = divmod(
            address, self.page_size
        )

        entry = self.page_table.get(vpn)

        if entry is None:
            raise PageFault(
                f"Unmapped virtual page {vpn}"
            )

        allowed = {
            "read": entry.readable,
            "write": entry.writable,
            "execute": entry.executable
        }[operation]

        if not allowed:
            raise ProtectionFault(operation)

        return (
            entry.frame * self.page_size
            + offset
        )


vm = VirtualMemory()

vm.map_page(
    0x12,
    PageEntry(frame=0xABC, writable=True)
)

assert vm.translate(0x12345) == 0xABC345

assert vm.translate(
    0x12345, "write"
) == 0xABC345

try:
    vm.translate(0x12345, "execute")
except ProtectionFault:
    print("Execution correctly denied")

vm.unmap_page(0x12)

try:
    vm.translate(0x12345)
except PageFault:
    print("Unmapped page correctly rejected")
```

This is an educational model. It does not manipulate hardware page tables or real process memory permissions.

## **15.3 Python — FIFO, LRU and Clock page replacement**

```python
def simulate(trace, capacity, policy):
    if capacity <= 0:
        raise ValueError("Invalid capacity")

    if policy not in ("FIFO", "LRU", "Clock"):
        raise ValueError("Invalid policy")

    frames = []
    reference_bits = []
    hand = 0

    hits = 0
    faults = 0

    for page in trace:
        if page in frames:
            hits += 1
            index = frames.index(page)

            if policy == "LRU":
                frames.append(frames.pop(index))

            elif policy == "Clock":
                reference_bits[index] = 1

            continue

        faults += 1

        if len(frames) < capacity:
            frames.append(page)
            reference_bits.append(1)

        elif policy == "Clock":
            while reference_bits[hand]:
                reference_bits[hand] = 0
                hand = (hand + 1) % capacity

            frames[hand] = page
            reference_bits[hand] = 1
            hand = (hand + 1) % capacity

        else:
            frames.pop(0)
            frames.append(page)

        assert len(frames) <= capacity

    assert hits + faults == len(trace)

    return hits, faults


trace = [
    1, 2, 3, 4, 1, 2,
    5, 1, 2, 3, 4, 5
]

for capacity in (3, 4):
    for policy in ("FIFO", "LRU", "Clock"):
        hits, faults = simulate(
            trace, capacity, policy
        )

        print(
            capacity, policy,
            hits, faults
        )
```

### **Actual executed simulation results**

I executed an equivalent implementation for the supplied reference sequence.

| Available frames | FIFO faults | LRU faults | Clock faults |
| ---------------- | ----------- | ---------- | ------------ |
| 3                | 9           | 10         | 9            |
| 4                | 10          | 8          | 10           |

FIFO

LRU

Clock

0369123 frames4 frames

FIFO exhibits Belady's anomaly in this example. The particular Clock implementation also exhibits an increase.

LRU has the stack property: increasing its capacity does not increase misses for a fixed reference trace.

However, LRU is not guaranteed to outperform FIFO on every individual workload.

## **15.4 Native experiment — anonymous memory and first-touch page faults**

I compiled and executed a C benchmark that:

1. Creates a fresh 64 MiB anonymous mapping.
2. Applies either `MADV_NOHUGEPAGE` or `MADV_HUGEPAGE`.
3. Performs one read-modify-write per 4 KiB interval.
4. Repeats the same traversal.
5. Measures elapsed time and process page-fault counters.
6. Releases the mapping.
7. Repeats each configuration three times.

### **Standalone native implementation**

```c
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

static double now(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return t.tv_sec + t.tv_nsec * 1e-9;
}

int main(void)
{
    size_t bytes = 64UL << 20;

    size_t page_size =
        sysconf(_SC_PAGESIZE);

    for (int mode = 0; mode < 2; mode++)
    {
        for (int trial = 0; trial < 3; trial++)
        {
            volatile unsigned char *memory =
                mmap(
                    NULL,
                    bytes,
                    PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS,
                    -1,
                    0
                );

            if (memory == MAP_FAILED)
            {
                perror("mmap");
                return 1;
            }

            int advice = madvise(
                (void *)memory,
                bytes,
                mode
                    ? MADV_HUGEPAGE
                    : MADV_NOHUGEPAGE
            );

            for (int pass = 0; pass < 2; pass++)
            {
                struct rusage before, after;

                getrusage(RUSAGE_SELF, &before);

                double start = now();

                for (
                    size_t i = 0;
                    i < bytes;
                    i += page_size)
                {
                    memory[i]++;
                }

                double elapsed = now() - start;

                getrusage(RUSAGE_SELF, &after);

                printf(
                    "mode=%d advice=%d "
                    "trial=%d pass=%d "
                    "ms=%.3f minor=%ld major=%ld\n",
                    mode,
                    advice,
                    trial,
                    pass,
                    elapsed * 1000,
                    after.ru_minflt -
                        before.ru_minflt,
                    after.ru_majflt -
                        before.ru_majflt
                );
            }

            munmap((void *)memory, bytes);
        }
    }

    return 0;
}
```

Compile and run:

```bash
gcc -O2 memory_faults.c -o memory_faults

./memory_faults
```

## **15.5 Actual measured page-fault results**

### **First-touch traversal**

| Trial      | Base-page advice | Minor faults | Huge-page advice | Minor faults |
| ---------- | ---------------- | ------------ | ---------------- | ------------ |
| 1          | 517.119 ms       | 32,771       | 138.929 ms       | 64           |
| 2          | 74.400 ms        | 32,768       | 16.854 ms        | 64           |
| 3          | 87.485 ms        | 32,768       | 17.685 ms        | 64           |
| **Median** | **87.485 ms**    | **32,768**   | **17.685 ms**    | **64**       |

All `madvise()` calls returned success.

No major faults were recorded in these anonymous-memory trials.

### **Second traversal**

| Trial      | Base-page advice | Huge-page advice |
| ---------- | ---------------- | ---------------- |
| 1          | 0.536 ms         | 0.331 ms         |
| 2          | 0.467 ms         | 0.352 ms         |
| 3          | 1.280 ms         | 1.041 ms         |
| **Median** | **0.536 ms**     | **0.352 ms**     |

No additional minor or major faults were recorded during the second traversals.

First traversal

Second traversal

0 ms25 ms50 ms75 ms100 msBase-page adviceHuge-page advice

Median first-touch speedup

# **4.95×**

Huge-page advice versus base-page advice

Minor fault count reduction

# **512×**

32,768 versus 64 median faults

## **15.6 Interpretation of the first-touch experiment**

The 64 MiB mapping contains:

\\[ N\_{4K}=\frac{64\text{ MiB}}{4\text{ KiB}} =16384 \\]

The benchmark uses:

```c
memory[i]++;
```

This is a read-modify-write operation.

A possible explanation for approximately two faults per base page is that the initial read establishes a zero-page mapping and the subsequent write establishes private writable backing.

\\[ 2(16384)=32768 \\]

For 2 MiB regions:

\\[ N\_{2M}=\frac{64\text{ MiB}}{2\text{ MiB}}=32 \\]

Two faults per region would yield:

\\[ 2(32)=64 \\]

The observed fault counts are consistent with this explanation and 2 MiB huge-page behavior.

However, I did not independently inspect each mapping's physical backing through `smaps`. Therefore, the exact huge-page residency and individual fault mechanisms were not directly verified.

The first trials were also substantially slower than subsequent trials. Scheduling, memory initialization and environmental variability may contribute, but their individual effects were not isolated.

These results demonstrate the difference between initial memory population and access to already established resident mappings.

They do not establish steady-state TLB performance or production database speedup.

## **15.7 Native allocation and first-touch cost model**

For the base-page-advised experiment:

\\[ T\_{\text{first}}=87.485\text{ ms} \\]

\\[ T\_{\text{second}}=0.536\text{ ms} \\]

The difference between the medians is:

\\[ \Delta T=86.949\text{ ms} \\]

Dividing by the median minor-fault count:

\\[ \frac{86.949\text{ ms}}{32768} \approx2.65\text{ μs} \\]

This is an approximate amortized incremental cost per recorded fault for the entire experiment.

It includes memory allocation, zeroing, kernel work and other differences. It is not an isolated measurement of the hardware page-fault exception cost.

## **15.8 Python — actual memory-mapped file experiment**

I created a temporary 16 MiB file, mapped it into memory and read one byte from every 4 KiB interval.

```python
import mmap
import tempfile
import resource
import time

with tempfile.TemporaryFile() as file:
    file.truncate(16 << 20)

    with mmap.mmap(file.fileno(), 0) as memory:
        for trial in range(2):
            before = resource.getrusage(
                resource.RUSAGE_SELF
            )

            start = time.perf_counter()

            checksum = sum(
                memory[i]
                for i in range(
                    0, len(memory), 4096
                )
            )

            elapsed = (
                time.perf_counter() - start
            )

            after = resource.getrusage(
                resource.RUSAGE_SELF
            )

            print(
                trial,
                elapsed * 1000,
                after.ru_minflt -
                    before.ru_minflt,
                after.ru_majflt -
                    before.ru_majflt,
                checksum
            )
```

### **Actual measured results**

| Traversal | Elapsed time | Minor faults | Major faults | Checksum |
| --------- | ------------ | ------------ | ------------ | -------- |
| First     | 18.626 ms    | 258          | 1            | 0        |
| Second    | 0.596 ms     | 0            | 0            | 0        |

The first traversal was approximately 31.3 times slower than the second.

Important interpretation:

- The file was created by extending its length, rather than writing a representative financial dataset.
- The mapping contained zero-valued data.
- File-system sparse allocation and fault-around behavior may influence the result.
- One recorded major fault does not prove that a physical SSD read occurred.
- Only one pair of traversals was measured.

This experiment demonstrates mapping and first-access behavior, not cold-storage throughput.

## **15.9 Python — actual working-set experiment**

I created anonymous mappings of different sizes, initialized one byte per 4 KiB interval, and then accessed those intervals in a deterministic shuffled order.

```python
import mmap
import time
import random
import statistics

PAGE_SIZE = 4096

for mib in [1, 8, 32, 64]:
    with mmap.mmap(-1, mib << 20) as memory:

        for i in range(
            0, len(memory), PAGE_SIZE
        ):
            memory[i] = 1

        indexes = list(
            range(0, len(memory), PAGE_SIZE)
        )

        random.Random(42).shuffle(indexes)

        samples = []

        for _ in range(3):
            start = time.perf_counter()

            checksum = sum(
                memory[i] for i in indexes
            )

            elapsed = (
                time.perf_counter() - start
            )

            samples.append(
                elapsed * 1e9 / len(indexes)
            )

            assert checksum == len(indexes)

        print(
            mib,
            statistics.median(samples)
        )
```

### **Actual measured results**

| Mapped working-set span | Page intervals | Median ns per selected byte |
| ----------------------- | -------------- | --------------------------- |
| 1 MiB                   | 256            | 110.12                      |
| 8 MiB                   | 2,048          | 91.97                       |
| 32 MiB                  | 8,192          | 97.18                       |
| 64 MiB                  | 16,384         | 252.42                      |

55 ns110 ns165 ns220 ns275 ns1 MiB8 MiB32 MiB64 MiB

All checksum assertions passed.

The 64 MiB configuration exhibited a higher measured access cost.

However, this Python experiment includes interpreter overhead, index-list traversal, CPU cache behavior, translation behavior and scheduling effects. It cannot independently identify a TLB capacity boundary.

## **15.10 C# — managed allocation and GC investigation**

Create a standalone .NET console application:

```bash
dotnet new console -n ManagedMemoryLab

cd ManagedMemoryLab
```

Replace `Program.cs`:

```csharp
using System;
using System.Diagnostics;

static void Run(
    int objectSize,
    int count,
    int retainEvery)
{
    var retained = new byte[count / retainEvery][];

    long allocatedBefore =
        GC.GetTotalAllocatedBytes(true);

    int gen0Before = GC.CollectionCount(0);
    int gen1Before = GC.CollectionCount(1);
    int gen2Before = GC.CollectionCount(2);

    var sw = Stopwatch.StartNew();

    long checksum = 0;

    for (int i = 0; i < count; i++)
    {
        var buffer = new byte[objectSize];

        buffer[0] = (byte)(i % 251);

        checksum += buffer[0];

        if ((i + 1) % retainEvery == 0)
        {
            retained[i / retainEvery] = buffer;
        }
    }

    sw.Stop();

    long allocatedAfter =
        GC.GetTotalAllocatedBytes(true);

    using var process =
        Process.GetCurrentProcess();

    process.Refresh();

    var info = GC.GetGCMemoryInfo();

    Console.WriteLine(
        $"Object payload: {objectSize:N0} B");

    Console.WriteLine(
        $"Elapsed: {sw.Elapsed.TotalMilliseconds:F2} ms");

    Console.WriteLine(
        $"Allocated: " +
        $"{(allocatedAfter - allocatedBefore) / 1048576.0:F2} MiB");

    Console.WriteLine(
        $"GC counts: " +
        $"{GC.CollectionCount(0) - gen0Before}/" +
        $"{GC.CollectionCount(1) - gen1Before}/" +
        $"{GC.CollectionCount(2) - gen2Before}");

    Console.WriteLine(
        $"Working set: " +
        $"{process.WorkingSet64 / 1048576.0:F2} MiB");

    Console.WriteLine(
        $"Last-GC heap size: " +
        $"{info.HeapSizeBytes / 1048576.0:F2} MiB");

    Console.WriteLine(
        $"Last-GC fragmented bytes: " +
        $"{info.FragmentedBytes / 1048576.0:F2} MiB");

    Console.WriteLine($"Checksum: {checksum}");

    GC.KeepAlive(retained);
}

Run(4096, 10000, 100);

Run(100000, 1000, 100);
```

Execute using:

```bash
dotnet run -c Release
```

This compares ordinary small allocations with allocations large enough to typically enter the LOH.

The two workloads allocate different total byte volumes, so they are not a controlled direct comparison of allocation efficiency.

For a rigorous comparison, normalize total allocated bytes, retained bytes, allocation lifetimes and runtime configuration, and run each configuration in a fresh process.

This C# program is supplied for local execution. It was not compiled or executed here because the .NET SDK was unavailable.

## **15.11 C# — memory-mapped financial records**

```csharp
using System;
using System.IO;
using System.IO.MemoryMappedFiles;

string path = Path.Combine(
    Path.GetTempPath(),
    $"journal-{Guid.NewGuid():N}.bin"
);

const int RecordCount = 100_000;
const int RecordSize = 16;

long capacity =
    (long)RecordCount * RecordSize;

try
{
    using (var file = new FileStream(
        path,
        FileMode.CreateNew,
        FileAccess.ReadWrite))
    {
        file.SetLength(capacity);
    }

    using var mapping =
        MemoryMappedFile.CreateFromFile(
            path,
            FileMode.Open,
            null,
            capacity,
            MemoryMappedFileAccess.ReadWrite
        );

    using var view =
        mapping.CreateViewAccessor();

    long expected = 0;

    for (int i = 0; i < RecordCount; i++)
    {
        long offset = (long)i * RecordSize;

        long accountId = i;
        long amountCents = i % 10000;

        view.Write(offset, accountId);
        view.Write(offset + 8, amountCents);

        expected = checked(
            expected + amountCents
        );
    }

    view.Flush();

    long actual = 0;

    for (int i = 0; i < RecordCount; i++)
    {
        long offset = (long)i * RecordSize;

        actual = checked(
            actual + view.ReadInt64(offset + 8)
        );
    }

    if (actual != expected)
        throw new Exception("Incorrect total");

    Console.WriteLine($"Total: {actual}");
}
finally
{
    File.Delete(path);
}
```

This example demonstrates mapped binary records and result equivalence.

It is not a durable financial journal implementation. It lacks transactional recovery, checksums, concurrent access control, crash-consistency guarantees and reconciliation.

# **16. Complete Enterprise Banking Virtual Memory and RAM Capacity Case Study**

## **16.1 Reference banking architecture**

We continue with the illustrative 2,000 RPS workload used in Lesson 022.

The architecture contains several independent memory-management domains.

| Domain              | Primary memory concern                       |
| ------------------- | -------------------------------------------- |
| Application process | Managed and native allocations               |
| Account cache       | Long-lived object footprint                  |
| Request processing  | Short-lived allocations and retained state   |
| Database            | Buffer pool and query memory                 |
| Analytics           | Large scans and mapped-file working sets     |
| Operating system    | Physical memory, page tables and reclamation |
| Container platform  | Memory accounting and enforcement            |

## **16.2 Workload assumptions**

All banking figures in this section are illustrative design inputs, not measurements of an actual banking system.

| Operation       | Throughput    | CPU demand | Mean response time | Allocation per request |
| --------------- | ------------- | ---------- | ------------------ | ---------------------- |
| Balance inquiry | 1,400 RPS     | 2 ms       | 20 ms              | 32 KiB                 |
| Transfer        | 400 RPS       | 8 ms       | 100 ms             | 128 KiB                |
| Statement       | 200 RPS       | 12 ms      | 200 ms             | 512 KiB                |
| **Total**       | **2,000 RPS** | —          | —                  | —                      |

Deployment assumptions:

- Three application instances.
- Eight equivalent CPU cores per instance.
- 8 GiB memory limit per instance.
- 128 GiB database server.
- Two million account metadata records cached per application instance.
- 70% application CPU and memory planning targets.

The 70% targets are chosen engineering assumptions for this example, not universal production requirements.

## **16.3 Application CPU demand**

Total CPU demand:

\\[ D\_{\text{CPU}}= 1400(0.002)+400(0.008)+200(0.012) \\]

\\[ \boxed{D\_{\text{CPU}}=8.4\text{ cores}} \\]

Normal utilization:

\\[ U\_{\text{CPU}}=\frac{8.4}{24}=35\\% \\]

With one application instance unavailable:

\\[ U\_{\text{CPU,N-1}}=\frac{8.4}{16} \\]

\\[ \boxed{U\_{\text{CPU,N-1}}=52.5\\%} \\]

The remaining instances can theoretically support the baseline CPU demand within the selected 70% target, assuming balanced load and unchanged service demand.

## **16.4 Account cache memory allocation**

Assume:

- Two million cached records.
- Logical record size: 256 bytes.
- Estimated representation amplification: 1.5×.

\\[ M\_{\text{cache}}= 2000000(256)(1.5) \\]

\\[ \boxed{M\_{\text{cache}}\approx0.7153\text{ GiB}} \\]

Across three instances:

\\[ M\_{\text{fleet}}\approx2.146\text{ GiB} \\]

Suppose object headers, hash-table capacity, keys, references, alignment and allocator effects increase amplification to 2.5×.

\\[ M'\_{\text{cache}}= 2000000(256)(2.5) \\]

\\[ \boxed{M'\_{\text{cache}}\approx1.1921\text{ GiB}} \\]

Additional memory per instance:

\\[ 1.1921-0.7153=0.4768\text{ GiB} \\]

This is why logical data size alone is insufficient for sizing managed object caches.

## **16.5 Concurrent request objects**

Using Little's Law separately for each request class:

\\[ L_i=X_iR_i \\]

| Operation       | Mean in-flight requests |
| --------------- | ----------------------- |
| Balance inquiry | 28                      |
| Transfer        | 40                      |
| Statement       | 40                      |
| **Total**       | **108**                 |

Assume retained memory per active request:

| Operation | Retained memory | Aggregate retained memory |
| --------- | --------------- | ------------------------- |
| Balance   | 16 KiB          | 448 KiB                   |
| Transfer  | 64 KiB          | 2,560 KiB                 |
| Statement | 256 KiB         | 10,240 KiB                |

Total:

\\[ M\_{\text{requests}}= 448+2560+10240 \\]

\\[ \boxed{M\_{\text{requests}}=12.9375\text{ MiB}} \\]

Statement generation represents only 10% of request throughput but approximately 77.3% of modeled retained request memory.

This is an important multi-class workload capacity effect.

## **16.6 Application allocation rate**

Total allocation rate:

\\[ A=\sum_iX_iB_i \\]

\\[ A= 1400(32)+400(128)+200(512) \\]

\\[ A=198400\text{ KiB/s} \\]

\\[ \boxed{A=193.75\text{ MiB/s}} \\]

Balance inquiry

Statement

Transfer

Statement requests generate approximately 51.6% of the modeled allocation volume.

| Deployment      | Allocation rate per instance |
| --------------- | ---------------------------- |
| Three instances | 64.58 MiB/s                  |
| Two instances   | 96.88 MiB/s                  |
| One instance    | 193.75 MiB/s                 |

The loss of one instance increases the allocation rate on each surviving instance by 50%, even when overall throughput remains unchanged.

## **16.7 Managed heap and process memory budget**

A more complete per-instance budget:

| Component                                   | Estimated resident memory |
| ------------------------------------------- | ------------------------- |
| Runtime, JIT and native libraries           | 0.60 GiB                  |
| Other live managed objects                  | 1.20 GiB                  |
| Account metadata cache                      | 0.715 GiB                 |
| GC heap slack and fragmentation allowance   | 0.70 GiB                  |
| Thread stacks and connection-related memory | 0.30 GiB                  |
| Pools, queues and other buffers             | 0.50 GiB                  |
| Resident mapped files and other state       | 0.40 GiB                  |
| Baseline in-flight request memory           | 0.0042 GiB                |
| **Total**                                   | **4.419 GiB**             |

This budget assumes the categories do not overlap.

For an 8 GiB limit:

\\[ U_M=\frac{4.419}{8} \\]

\\[ \boxed{U_M\approx55.24\\%} \\]

At a 70% planning threshold:

\\[ M\_{\text{target}}=8(0.7)=5.6\text{ GiB} \\]

\\[ H\_{\text{target}}=5.6-4.419 \\]

\\[ \boxed{H\_{\text{target}}\approx1.181\text{ GiB}} \\]

Modeled memory per application instance

**4.419 / 8 GiB**

Approximately 1.18 GiB of headroom before the planning threshold, and 3.58 GiB before the hard limit.

Actual cgroup memory accounting can also include charged file cache and kernel memory. Therefore, the process-level budget must be reconciled against `memory.current` rather than treated as an exact cgroup total.

## **16.8 Memory amplification during overload**

Suppose mean response times increase by a factor of 20 while throughput and workload mix remain unchanged.

\\[ L'=20(108)=2160 \\]

Retained request memory:

\\[ M'\_{\text{requests}}= 20(12.9375) \\]

\\[ \boxed{M'\_{\text{requests}}=258.75\text{ MiB}} \\]

With two surviving instances:

\\[ M'\_{\text{per instance}}=129.375\text{ MiB} \\]

If retained bytes per request also increase because of larger statement buffers, retries or queued downstream work, the effect can become much more severe.

| Scenario     | Mean in-flight requests | Fleet retained request memory |
| ------------ | ----------------------- | ----------------------------- |
| Baseline     | 108                     | 12.94 MiB                     |
| 5× latency   | 540                     | 64.69 MiB                     |
| 20× latency  | 2,160                   | 258.75 MiB                    |
| 50× latency  | 5,400                   | 646.88 MiB                    |
| 100× latency | 10,800                  | 1,293.75 MiB                  |

These steady-state relationships do not describe an indefinitely growing unstable queue. Under sustained overload, outstanding work must instead be modeled as a time-dependent backlog.

## **16.9 Interactive banking memory and CPU capacity planner**

iframe

## **16.10 Database memory budget**

Consider a database server with 128 GiB RAM.

| Component                        | Illustrative budget |
| -------------------------------- | ------------------- |
| Database buffer pool             | 80 GiB              |
| Concurrent query workspaces      | 12 GiB              |
| Connections and session state    | 2 GiB               |
| Database runtime and replication | 6 GiB               |
| OS and kernel resources          | 6 GiB               |
| File-system page cache allowance | 6 GiB               |
| Reserved headroom                | 16 GiB              |
| **Total**                        | **128 GiB**         |

The separation between buffer pool and file-system page cache depends on the database engine and I/O configuration.

Some engines rely heavily on OS caching, while others manage a large buffer pool and use direct I/O for selected data paths.

## **16.11 Database pages versus OS pages**

Assume the database uses 8 KiB logical pages.

An 80 GiB buffer pool contains approximately:

\\[ N\_{\text{DB pages}}= \frac{80\times2^{30}}{8192} \\]

\\[ \boxed{N\_{\text{DB pages}}=10,485,760} \\]

With 4 KiB OS pages, the same amount of memory spans:

\\[ N\_{\text{OS pages}}=20,971,520 \\]

These are different abstractions.

| Database page                        | Operating-system page                          |
| ------------------------------------ | ---------------------------------------------- |
| Storage-engine data-management unit  | Virtual memory mapping unit                    |
| Contains records or index structures | Contains arbitrary mapped bytes                |
| Managed by database buffer manager   | Managed by OS and MMU                          |
| Database cache miss may trigger I/O  | OS page fault establishes or repairs a mapping |

A database buffer-pool miss is not necessarily an operating-system page fault.

## **16.12 Page-table overhead for database memory**

For an aligned 80 GiB region using ordinary 4 KiB mappings and 8-byte PTEs:

\\[ M\_{\text{leaf}}= 20,971,520(8) \\]

\\[ \boxed{M\_{\text{leaf}}=160\text{ MiB}} \\]

Additional higher-level page-table memory is required.

With 2 MiB mappings:

\\[ N=\frac{80\text{ GiB}}{2\text{ MiB}}=40960 \\]

Leaf entry bytes:

\\[ 40960(8)=327680\text{ bytes} \\]

\\[ \boxed{M\_{\text{leaf}}=320\text{ KiB}} \\]

This demonstrates the potential page-table memory savings of larger mappings, provided the database and operating system can actually use them.

## **16.13 Connection memory capacity**

Suppose the database has 600 connections.

Assume each connection consumes an average of 2 MiB in connection-specific state:

\\[ M\_{\text{connections}}=600(2) \\]

\\[ \boxed{M\_{\text{connections}}=1200\text{ MiB}} \\]

If 150 active connections additionally require 64 MiB of query workspace each:

\\[ M\_{\text{workspace}}=150(64) \\]

\\[ \boxed{M\_{\text{workspace}}=9.375\text{ GiB}} \\]

Connection count and active query concurrency must be modeled separately.

In real database engines, one query can contain multiple memory-consuming operators or parallel workers. A per-operation memory setting is not necessarily a per-connection maximum.

## **16.14 Memory-mapped financial journal processing**

Suppose a reconciliation service maps a 200 GiB historical financial journal.

Its virtual memory size may increase by approximately 200 GiB.

Assume:

- 4 GiB of actively referenced journal pages.
- 2 GiB of other resident application memory.
- 8 GiB cgroup limit.

Modeled resident requirement:

\\[ M\_{\text{resident}}\approx4+2=6\text{ GiB} \\]

The service can potentially operate despite mapping a file much larger than its memory limit.

However, if the access pattern changes and the active file working set increases to 12 GiB, the combined demand becomes:

\\[ 12+2=14\text{ GiB} \\]

That does not fit within the 8 GiB limit.

The kernel may reclaim file-backed pages repeatedly, increasing refaults and storage activity.

For a single sequential scan, reclamation may be acceptable. For repeated random access to a large active working set, performance can degrade significantly.

## **16.15 Page-fault impact on banking tail latency**

Assume each request has a 0.1% probability of experiencing an additional 20 ms storage-related page fault.

For 2,000 RPS:

\\[ X\_{\text{affected}}=2000(0.001) \\]

\\[ \boxed{X\_{\text{affected}}=2\text{ requests/s}} \\]

Over one hour:

\\[ 2(3600)=7200 \\]

The modeled mean additional latency is:

\\[ 0.001(20)=0.02\text{ ms} \\]

The mean increase is small, yet thousands of requests per hour are affected.

If fault events are concentrated during memory pressure, independence assumptions fail and correlated latency spikes can affect a much larger fraction of customers.

This connects virtual memory management directly to Lessons 017 and 018 on percentiles and tail latency.

## **16.16 Fragmentation impact on account-cache capacity**

Assume two million logical objects, each containing 65 bytes of payload and 16 bytes of metadata.

Under a simplified 16-byte alignment model:

\\[ S=\left\lceil\frac{81}{16}\right\rceil16=96 \\]

Total:

\\[ M=2000000(96)=192\text{ MB} \\]

Under a power-of-two size-class model:

\\[ S'=128 \\]

\\[ M'=2000000(128)=256\text{ MB} \\]

Difference:

\\[ \boxed{\Delta M=64\text{ MB}} \\]

Across three instances:

\\[ \Delta M\_{\text{fleet}}=192\text{ MB} \\]

These are simplified allocation policies, not measured .NET object-layout rules.

## **16.17 Combined CPU-memory capacity planning**

The weighted CPU service demand is:

\\[ D\_{\text{CPU}}=4.2\text{ ms/request} \\]

At 70% CPU utilization with three eight-core instances:

\\[ X\_{\text{CPU}}= \frac{24(0.7)}{0.0042} \\]

\\[ \boxed{X\_{\text{CPU}}=4000\text{ RPS}} \\]

Under N−1:

\\[ X\_{\text{CPU,N-1}}= \frac{16(0.7)}{0.0042} \\]

\\[ \boxed{X\_{\text{CPU,N-1}}\approx2667\text{ RPS}} \\]

For memory, define:

- \\(n\\): available instances.
- \\(M_L\\): memory limit per instance.
- \\(u_M\\): memory planning utilization.
- \\(M_F\\): fixed memory per instance.
- \\(w_i\\): workload class proportion.
- \\(R_i\\): mean response time.
- \\(B_i\\): retained memory per active request.

Then:

\\[ M\_{\text{dynamic}}= \frac{X}{n}\sum_iw_iR_iB_i \\]

The memory constraint is:

\\[ M_F+ \frac{X}{n}\sum_iw_iR_iB_i \le u_MM_L \\]

Solving for throughput:

\\[ \boxed{ X\_{\text{memory}} \le \frac{n(u_MM_L-M_F)} {\sum_iw_iR_iB_i} } \\]

For the baseline request mix:

\\[ \sum_iw_iR_iB_i = 0.7(0.02)(16) +0.2(0.1)(64) +0.1(0.2)(256) \\]

\\[ =6.624\text{ KiB·s/request} \\]

Using approximately 4.415 GiB fixed memory per instance and a 5.6 GiB target:

\\[ X\_{\text{memory}}\approx562,700\text{ RPS} \\]

This very high modeled memory-occupancy bound indicates that baseline retained request objects are not the initial limiting resource.

It does not represent achievable application throughput. CPU, GC, database resources and dependency limits intervene much earlier.

If latency increases 100-fold, the same simplified memory bound falls to approximately:

\\[ X'\_{\text{memory}}\approx5627\text{ RPS} \\]

If retained bytes also increase fourfold:

\\[ X''\_{\text{memory}}\approx1407\text{ RPS} \\]

Now the memory constraint is below the baseline 2,000 RPS demand.

This demonstrates **bottleneck migration from CPU to memory occupancy during severe latency and buffering amplification**.

## **16.18 Capacity comparison**

| Resource or condition                         | Normal operation | N−1 operation |
| --------------------------------------------- | ---------------- | ------------- |
| Application CPU capacity                      | 24 cores         | 16 cores      |
| Baseline CPU utilization                      | 35%              | 52.5%         |
| CPU capacity at 70% target                    | 4,000 RPS        | 2,667 RPS     |
| Allocation rate per instance                  | 64.58 MiB/s      | 96.88 MiB/s   |
| Fixed memory per instance                     | 4.415 GiB        | 4.415 GiB     |
| Baseline retained request memory per instance | 4.31 MiB         | 6.47 MiB      |
| Local account cache per instance              | 0.715 GiB        | 0.715 GiB     |

Under normal conditions, CPU is more restrictive than the modeled request-retention memory capacity.

Under prolonged downstream latency, larger responses, unbounded queues or high GC pressure, memory can become the more restrictive resource.

## **16.19 Banking memory failure scenario**

Consider a downstream database slowdown:

Database latency increasesAPI requests remain activelongerRequest objects and buffersretainedManaged heap growsGC and memory pressureincreaseDirect reclaim or allocationstallsAPI latency increases furtherContainer memory limitreachedOOM terminationTraffic shifts to survivinginstances

This is a potential cascading failure.

Preventive controls include bounded request concurrency, bounded queues, response-size limits, streaming, deadlines, cancellation, cache limits, N+1 capacity and overload protection.

An architecture that satisfies CPU capacity under N−1 conditions may still fail if its memory allocation and retention behavior are not considered.

## **16.20 Production memory engineering decisions**

| Component                 | Recommended design approach                           |
| ------------------------- | ----------------------------------------------------- |
| Account cache             | Bound memory, measure actual object footprint         |
| Managed heap              | Monitor live bytes, allocation rate and GC            |
| Statements                | Stream or paginate large results                      |
| Financial journal mapping | Bound active working set and validate persistence     |
| Database buffer pool      | Size using measured page-access patterns              |
| Query workspaces          | Control expensive query concurrency                   |
| Huge pages                | Benchmark with engine-specific configuration          |
| Container memory          | Reserve headroom and monitor cgroup accounting        |
| Swap                      | Evaluate latency and failure implications             |
| Overload                  | Bound retained work and protect critical transactions |

The ultimate banking invariants remain unchanged: memory optimizations must preserve financial correctness, durability, confidentiality and transaction isolation.

# **17. Practical Laboratories**

## **Laboratory 023.1 — Inspect process virtual memory**

Run a long-lived application and inspect:

```bash
cat /proc/<PID>/maps

cat /proc/<PID>/smaps_rollup

pmap -x <PID>
```

Identify executable regions, anonymous mappings, shared libraries, stack mappings and file-backed memory.

Compare virtual size, RSS and PSS.

## **Laboratory 023.2 — Reservation versus physical backing**

```python
import mmap

size = 128 * 1024 * 1024

with mmap.mmap(-1, size) as memory:
    input("Mapped 128 MiB. Inspect memory.")

    for i in range(0, size, 4096):
        memory[i] = 1

    input("Touched pages. Inspect memory again.")
```

In another terminal:

```bash
cat /proc/<PID>/smaps_rollup
```

Observe the change in residency after touching the mapped pages.

This is a proposed local experiment, not an additional measured result from this lesson.

## **Laboratory 023.3 — Base pages versus huge-page advice**

Use the native benchmark from Section 15.

Test:

| Variable     | Suggested configurations                              |
| ------------ | ----------------------------------------------------- |
| Mapping size | 8, 32, 64, 128 MiB                                    |
| Access       | Read-only, write-only, read-modify-write              |
| Advice       | Default, `MADV_HUGEPAGE`, `MADV_NOHUGEPAGE`           |
| Traversal    | First touch and repeated                              |
| Measurements | Time, minor faults, major faults, actual page backing |

Inspect the mapping while it is still alive to verify huge-page residency.

Separating read-only and write-only first touches can help investigate the two-fault-per-page behavior observed in the executed experiment.

## **Laboratory 023.4 — Copy-on-write**

On a Unix-like platform supporting `fork()`:

```python
import os
import mmap

size = 32 << 20

with mmap.mmap(
    -1,
    size,
    flags=mmap.MAP_PRIVATE |
          mmap.MAP_ANONYMOUS
) as memory:

    for i in range(0, size, 4096):
        memory[i] = 1

    pid = os.fork()

    if pid == 0:
        for i in range(
            0, size // 2, 4096
        ):
            memory[i] = 2

        print(
            "Child:",
            memory[0],
            flush=True
        )

        os._exit(0)

    os.waitpid(pid, 0)

    assert memory[0] == 1

    print("Parent:", memory[0])
```

Extend the example with synchronization pauses and inspect parent and child PSS before and after modification.

Do not infer COW memory cost from combined RSS alone.

## **Laboratory 023.5 — Page replacement and working-set simulation**

Use the page replacement simulator.

Compare:

- Sequential scans.
- Repeated hot-page references.
- Uniform random access.
- Skewed access.
- Alternating working sets.
- Hot pages mixed with large cold scans.

Measure fault count and fault ratio for each replacement policy and frame capacity.

## **Laboratory 023.6 — Native allocator fragmentation**

Use a bounded native program that allocates and frees mixed-size blocks.

Suggested workload:

```plaintext
Allocate 10,000 small objects.
Allocate 10,000 larger objects.
Free alternating objects.
Allocate new intermediate-sized objects.
Release all objects.
```

Collect:

| Metric                              | Purpose                     |
| ----------------------------------- | --------------------------- |
| Requested live bytes                | Application logical demand  |
| Allocator-reported bytes            | Allocator footprint         |
| RSS                                 | Resident process memory     |
| Largest available block, if exposed | Fragmentation investigation |
| Allocation duration                 | Performance                 |
| RSS after free                      | Memory retention            |

Use allocator-specific statistics, such as glibc `mallinfo2()` where available.

A high RSS after freeing objects is not by itself proof of a memory leak or external fragmentation.

## **Laboratory 023.7 — .NET managed heap investigation**

Run the C# managed-memory program with different object sizes:

```plaintext
1 KiB
4 KiB
32 KiB
80,000 bytes
100,000 bytes
1 MiB
```

Normalize total allocated volume and object lifetime.

Compare allocation rate, GC counts, live heap, fragmentation, process RSS and pause behavior.

## **Laboratory 023.8 — Memory-mapped banking data**

Generate synthetic binary financial records and compare:

| Implementation                  | Investigation                       |
| ------------------------------- | ----------------------------------- |
| Buffered sequential reads       | Throughput and explicit buffer cost |
| Memory-mapped sequential access | Page faults and throughput          |
| Memory-mapped random access     | Working-set and latency behavior    |
| Repeated hot-region access      | Cache residency                     |
| Repeated large-region access    | Reclamation and refaults            |

Ensure that both implementations process identical records and produce identical financial totals.

## **Laboratory 023.9 — Container memory pressure**

On an isolated development environment with Docker available, run a bounded test process under a memory limit:

```bash
docker run --rm \
  --memory=256m \
  --memory-swap=256m \
  python:3.12-slim \
  python -c \
  'import time; x=bytearray(128*1024*1024); time.sleep(20)'
```

Observe container memory consumption and cgroup events.

For controlled OOM experiments, use a disposable container and explicit resource limits. Do not induce memory exhaustion on a shared development server or production system.

No OOM-inducing experiment was performed in the current environment.

# **18. Experimental Verification and Engineering Analysis**

## **18.1 Memory correctness invariants**

### **Address reconstruction**

\\[ V=VPN\times P+d \\]

### **Offset preservation**

\\[ VA\bmod P=PA\bmod P \\]

### **Page-table capacity**

For a page-table page of size \\(P_T\\) and entry size \\(E\\):

\\[ N\_{\text{entries}}=\frac{P_T}{E} \\]

### **Replacement conservation**

\\[ N\_{\text{references}}= N\_{\text{hits}}+N\_{\text{faults}} \\]

### **Allocation accounting**

\\[ M\_{\text{allocated}}\ge M\_{\text{payload}} \\]

### **Memory capacity**

\\[ M\_{\text{fixed}}+M\_{\text{dynamic}} \le M\_{\text{budget}} \\]

### **Financial result equivalence**

\\[ \sum_i Amount\_{\text{buffered},i} = \sum_i Amount\_{\text{mapped},i} \\]

These properties should remain true regardless of the chosen optimization.

## **18.2 Actual experimental findings**

First-touch timing

# **4.95×**

Median speedup with huge-page advice in the native experiment.

Minor fault count

# **512×**

Reduction between the two advice configurations.

Mapped-file traversal

# **31.3×**

First traversal slower than the second in one executed pair.

Working-set span

# **64 MiB**

Largest tested Python mapping, with 252.42 ns per selected byte.

## **18.3 Execution and verification boundaries**

| Investigation                                | Status                   |
| -------------------------------------------- | ------------------------ |
| Architecture and page-size inspection        | Executed                 |
| THP policy inspection                        | Executed                 |
| Cgroup limit inspection                      | Executed                 |
| Native anonymous-memory benchmark            | Compiled and executed    |
| First-touch and repeated-access measurements | Executed                 |
| Minor and major fault measurement            | Executed                 |
| Base-page versus huge-page advice            | Executed                 |
| Exact huge-page backing verification         | Not performed            |
| Python memory-mapped file experiment         | Executed                 |
| Python working-set experiment                | Executed                 |
| Working-set checksum assertions              | Passed                   |
| Page replacement simulation                  | Executed                 |
| Native allocator fragmentation measurement   | Proposed laboratory only |
| C# managed allocation experiment             | Supplied; not executed   |
| C# mapped financial records                  | Supplied; not executed   |
| Controlled OOM termination                   | Not performed            |
| Hardware TLB miss counter measurement        | Not performed            |
| Production banking workload                  | Analytical model only    |

## **18.4 Experimental limitations**

The executed measurements are useful demonstrations, but their interpretation has limits.

The native page-size experiment measured memory population and first-touch behavior rather than isolated TLB latency. Actual huge-page backing was not independently verified. The file-mapping experiment used a newly extended temporary file, not representative persistent financial data. The Python working-set experiment includes interpreter overhead.

The .NET SDK was unavailable, so C# examples remain uncompiled in this environment. Native allocator fragmentation and OOM behavior are covered through theory and reproducible laboratory procedures rather than claimed measurements.

For production capacity decisions, these experiments should be repeated on the target hardware, operating system, runtime and representative banking workload.

# **19. Best Practices, Anti-Patterns and Production Decision Framework**

## **19.1 Memory performance investigation methodology**

When investigating a slow banking application, follow this engineering sequence:

1. Measure successful throughput and request latency.
2. Inspect process RSS, PSS and cgroup memory usage.
3. Determine whether memory consumption is private, shared, anonymous or file-backed.
4. Measure allocation rate and live-object retention.
5. Investigate minor and major page faults.
6. Inspect memory pressure, reclamation and swap activity.
7. Examine managed heap and native allocator behavior.
8. Investigate fragmentation and large-object allocations.
9. Measure TLB behavior and NUMA locality where supported.
10. Correlate memory behavior with CPU utilization and tail latency.
11. Apply a targeted optimization.
12. Verify financial correctness and repeat the benchmark.

## **19.2 Production troubleshooting decision matrix**

| Symptom                                | Potential cause                               | Investigation                     |
| -------------------------------------- | --------------------------------------------- | --------------------------------- |
| High VMS, low RSS                      | Sparse mappings or reserved address space     | Process memory maps               |
| High RSS, low managed heap             | Native memory, stacks, mapped files           | `smaps`, native profiling         |
| High allocation rate, stable live heap | Short-lived object churn                      | GC and allocation profiling       |
| Increasing live heap                   | Cache growth, retention or leak               | Heap snapshots                    |
| High minor faults during startup       | First-touch allocation                        | Fault counters and initialization |
| High major faults                      | File-backed faults or swap-in                 | Storage and VM metrics            |
| High TLB misses                        | Large working set or translation pressure     | Hardware counters                 |
| High memory PSI                        | Reclamation or memory stalls                  | PSI and cgroup metrics            |
| RSS remains high after `free()`        | Allocator retention or fragmentation          | Allocator statistics              |
| Container OOM, host RAM available      | Cgroup limit reached                          | `memory.events`                   |
| Database latency after cache eviction  | Buffer pool or page-cache pressure            | Database and OS metrics           |
| More workers reduce performance        | GC, allocation contention or memory bandwidth | Concurrency scaling benchmark     |

## **19.3 Common misconceptions**

| Misconception                                 | Correct interpretation                                                   |
| --------------------------------------------- | ------------------------------------------------------------------------ |
| Virtual memory is swap                        | Virtual memory is an address-space and protection abstraction            |
| Allocated memory is always resident           | Physical backing may be established on demand                            |
| A 64-bit process can use every 64-bit address | Hardware and OS impose address-width and mapping restrictions            |
| TLB misses are page faults                    | Most TLB misses are resolved without OS intervention                     |
| Minor faults are harmless                     | High rates can consume significant CPU time                              |
| Every major fault means an SSD read           | Fault accounting does not establish the exact physical storage operation |
| More RAM always improves latency              | It helps only when relevant capacity or pressure constraints improve     |
| Huge pages always improve performance         | They introduce allocation, fragmentation and reclamation trade-offs      |
| High RSS means a memory leak                  | RSS includes legitimate resident and retained memory                     |
| `free()` immediately reduces RSS              | Allocators may retain memory for reuse                                   |
| GC heap size equals process memory            | Native and other non-GC memory also contribute                           |
| Memory mapping eliminates I/O                 | It changes the interface and fault-handling mechanism                    |
| Containers have independent physical RAM      | They typically share host memory under resource controls                 |
| Database pages equal OS pages                 | They belong to different abstraction layers                              |
| CPU headroom guarantees availability          | Memory and downstream resources can independently fail                   |

## **19.4 Engineering trade-offs**

| Decision                    | Benefit                            | Potential cost                       |
| --------------------------- | ---------------------------------- | ------------------------------------ |
| Larger application cache    | Lower dependency latency           | More retained memory                 |
| Larger database buffer pool | Fewer storage reads                | Less query and OS headroom           |
| Huge pages                  | Greater TLB reach                  | Coarser allocation and reclaim       |
| Memory pooling              | Reduced allocation churn           | Higher retained memory               |
| Multiple allocator arenas   | Reduced contention                 | Fragmentation and retention          |
| Memory-mapped files         | Efficient access to large datasets | Page-fault latency variability       |
| More worker threads         | Greater concurrency                | Stack and per-worker memory          |
| Swap                        | Additional memory flexibility      | Potentially severe latency           |
| Strict memory limits        | Failure isolation                  | Local OOM risk                       |
| Pre-touching memory         | More predictable later access      | Startup time and immediate residency |

## **19.5 Memory design principles for solution architects**

A solution architect should model memory across five independent dimensions.

01

**Capacity**

How much physical and accounted memory is required?

GiB, RSS, PSS, working set

02

**Allocation**

How quickly is new memory being allocated?

Bytes/s, objects/s, GC frequency

03

**Translation**

How efficiently are virtual addresses translated?

TLB reach, misses, page walks

04

**Locality and bandwidth**

How efficiently does the processor obtain the data?

Cache misses, NUMA, GB/s

05

**Pressure and reliability**

What happens when memory demand exceeds available resources?

PSI, reclaim, swap, OOM

Optimizing one dimension does not automatically optimize the others.

For example, an object pool can reduce allocation rate while increasing retained memory. Huge pages can reduce translation overhead while increasing allocation granularity. A larger cache can reduce database latency while reducing application memory headroom.

# **20. Summary, Formula Handbook, References and Next Lesson**

## **20.1 Complete formula reference**

| Concept                          | Formula                                   |
| -------------------------------- | ----------------------------------------- |
| Virtual page number              | \\(\lfloor VA/P\rfloor\\)                 |
| Page offset                      | \\(VA\bmod P\\)                           |
| Physical address                 | \\(PFN\times P+d\\)                       |
| Offset bits                      | \\(\log_2P\\)                             |
| Physical frame count             | \\(\lfloor M/P\rfloor\\)                  |
| Virtual page count               | \\(2^{v-b}\\)                             |
| Flat page-table size             | \\(2^{v-b}E\\)                            |
| TLB reach                        | \\(N\_{\text{TLB}}P\\)                    |
| Effective access time            | \\(t_T+t_M+m_Tt_W\\)                      |
| Page-fault-adjusted latency      | \\(T_0+p_mT_m+p_MT_M\\)                   |
| Shared-page PSS                  | \\(P/k\\)                                 |
| Working-set footprint            | \\(\lvert W(t,\Delta)\rvert P\\)          |
| Allocation rate                  | \\(\sum_iX_iB_i\\)                        |
| Live allocation estimate         | \\(A\times T\_{\text{lifetime}}\\)        |
| In-flight memory                 | \\(\sum_iX_iR_iB_i\\)                     |
| Internal fragmentation           | \\(a-r\\)                                 |
| Internal fragmentation ratio     | \\((a-r)/a\\)                             |
| External fragmentation indicator | \\(1-B\_{\max}/B\_{\text{free}}\\)        |
| Aligned allocation size          | \\(\lceil S/A\rceil A\\)                  |
| Memory utilization               | \\(M\_{\text{used}}/M\_{\text{limit}}\\)  |
| Memory headroom                  | \\(M\_{\text{budget}}-M\_{\text{used}}\\) |
| CPU capacity                     | \\(mU\_{\text{target}}/D\_{\text{CPU}}\\) |

### **Most important architecture equations**

Virtual address translation:

\\[ \boxed{ PA=PFN\times P+(VA\bmod P) } \\]

Effective access time:

\\[ \boxed{ EAT=t_T+t_M+m_Tt_W } \\]

Application memory capacity:

\\[ \boxed{ M\_{\text{instance}}= M\_{\text{fixed}}+ \frac{X}{n}\sum_iw_iR_iB_i } \\]

Combined system capacity:

\\[ \boxed{ X\_{\max}\le \min( X\_{\text{CPU}}, X\_{\text{RAM}}, X\_{\text{bandwidth}}, X\_{\text{DB}}, X\_{\text{storage}}, X\_{\text{dependencies}} ) } \\]

## **20.2 Integrated memory engineering mental model**

Application data and objectsNative or managed allocatorVirtual address spacePage tablesMMU and TLBCPU cache hierarchyPhysical RAM and NUMAWorking-set residencyMemory pressureReclamation and page faultsSwapping or OOMApplication latencyService availabilityConcurrency and retainedmemorySystem capacity planning

Lessons 021–023 now establish three complementary layers of computer architecture:

| Lesson                 | Engineering foundation                                       |
| ---------------------- | ------------------------------------------------------------ |
| 021 — CPU Architecture | How instructions are executed                                |
| 022 — Memory Hierarchy | How data is delivered to the processor                       |
| 023 — Virtual Memory   | How memory is allocated, translated, protected and reclaimed |

Together, these explain why application performance depends on more than CPU utilization and installed RAM.

## **20.3 Recommended reference books**

| Book                                             | Author(s)                          | Relevant topics                                   |
| ------------------------------------------------ | ---------------------------------- | ------------------------------------------------- |
| *Operating Systems: Three Easy Pieces*           | Remzi and Andrea Arpaci-Dusseau    | Paging, TLBs, replacement, free-space management  |
| *Computer Systems: A Programmer's Perspective*   | Randal Bryant and David O'Hallaron | Virtual memory and dynamic allocation             |
| *Computer Architecture: A Quantitative Approach* | John Hennessy and David Patterson  | Address translation and memory hierarchy          |
| *Systems Performance, 2nd Edition*               | Brendan Gregg                      | Memory pressure, paging and performance analysis  |
| *Modern Operating Systems*                       | Andrew Tanenbaum and Herbert Bos   | Virtual memory and OS resource management         |
| *Operating System Concepts*                      | Silberschatz, Galvin and Gagne     | Paging, allocation and replacement algorithms     |
| *The Linux Programming Interface*                | Michael Kerrisk                    | `mmap`, process memory and system calls           |
| *Understanding the Linux Virtual Memory Manager* | Mel Gorman                         | Historical Linux VM implementation foundations    |
| *Database Internals*                             | Alex Petrov                        | Buffer management and storage-engine architecture |
| *Pro .NET Memory Management*                     | Konrad Kokosa                      | Managed heaps, allocation and garbage collection  |

## **20.4 Official technical documentation and source-code investigation**

| Resource                                                                                                                                         | Investigation scope                            |
| ------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------------------- |
| [Intel Software Developer Manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html?utm_source=chatgpt.com)   | x86 paging, protection and address translation |
| [Linux memory-management documentation](https://docs.kernel.org/admin-guide/mm/index.html?utm_source=chatgpt.com)                                | Linux VM mechanisms                            |
| [Linux page-table documentation](https://docs.kernel.org/mm/page_tables.html?utm_source=chatgpt.com)                                             | Hierarchical page tables                       |
| [Transparent Hugepage Support](https://docs.kernel.org/admin-guide/mm/transhuge.html?utm_source=chatgpt.com)                                     | THP configuration and behavior                 |
| [Linux cgroup v2 documentation](https://docs.kernel.org/admin-guide/cgroup-v2.html?utm_source=chatgpt.com)                                       | Memory limits and accounting                   |
| [Pressure Stall Information](https://docs.kernel.org/accounting/psi.html?utm_source=chatgpt.com)                                                 | Resource pressure metrics                      |
| [Linux kernel source](https://github.com/torvalds/linux/tree/master/mm?utm_source=chatgpt.com)                                                   | Allocation, paging and reclamation             |
| [.NET garbage collection fundamentals](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/fundamentals?utm_source=chatgpt.com) | Managed memory                                 |
| [.NET runtime source](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                  | GC and runtime implementation                  |
| [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/?utm_source=chatgpt.com)                                           | Free operating-system learning materials       |

### **Linux source-code investigation map**

| Source file           | Primary investigation             |
| --------------------- | --------------------------------- |
| `mm/memory.c`         | Page faults and memory mappings   |
| `mm/mmap.c`           | Virtual memory mapping management |
| `mm/page_alloc.c`     | Physical page allocation          |
| `mm/vmscan.c`         | Memory reclamation                |
| `mm/oom_kill.c`       | OOM handling                      |
| `mm/huge_memory.c`    | Transparent huge pages            |
| `mm/compaction.c`     | Physical memory compaction        |
| `mm/memcontrol.c`     | Memory cgroup accounting          |
| `mm/slub.c`           | Kernel object allocation          |
| `mm/filemap.c`        | File-backed page-cache behavior   |
| `arch/x86/mm/fault.c` | x86 page-fault handling           |

These are starting points for source investigation. Internal functions and file organization can change between kernel releases.

## **20.5 Next lesson — Lesson 024**

# **Storage Hardware, SSDs, File Systems and I/O**

Lesson 023 explained how the operating system manages virtual and physical memory.

Lesson 024 will investigate what happens when data must be retrieved from or persisted to storage, including the complete path from application I/O through the operating system, file system, block layer, storage controller and physical device.

Lesson 024 extends the memory hierarchy into persistent storage and the operating-system I/O stack.

### **Next lesson prompt**

**Lesson 024 — Complete learning prompt**

&#x20;Copy prompt

Start Lesson 024 — Storage Hardware, SSDs, File Systems and I/O.

Continue Phase 03 — Computer Architecture, OS and Runtime of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.

Teach me in full technical detail, including storage hierarchy, volatile and nonvolatile storage, HDD architecture, mechanical seek time, rotational latency, SSD architecture, NAND flash cells, SLC, MLC, TLC, QLC, flash pages, erase blocks, flash translation layers, garbage collection, wear leveling, overprovisioning, TRIM, write amplification, endurance, TBW, DWPD, storage controllers, SATA, SAS, PCIe, NVMe, submission and completion queues, DMA, interrupts, polling, block devices, logical block addressing, physical sectors, 512e and 4Kn, sequential and random I/O, read and write latency, IOPS, throughput, bandwidth, queue depth, I/O concurrency, storage saturation, storage latency distributions, file-system fundamentals, files, directories, inodes, extents, metadata, allocation, fragmentation, VFS, file descriptors, buffered I/O, direct I/O, synchronous and asynchronous I/O, read-ahead, page cache, dirty pages, writeback, fsync, fdatasync, durability, flush commands, write barriers, power-loss protection, journaling file systems, ext4, XFS, NTFS, copy-on-write file systems, sparse files, Linux block layer, I/O schedulers, io_uring, RAID fundamentals, storage reliability and hardware performance investigation.

Include detailed mathematical derivations, internal SSD and file-system architecture diagrams, I/O execution timelines, interactive IOPS, queue-depth, storage-bandwidth, write-amplification and endurance calculators, standalone C#/.NET and Python implementations, native controlled storage-performance experiments where supported, sequential versus random I/O, block-size sweeps, buffered versus direct I/O, synchronous versus asynchronous I/O, durability and fsync experiments, enterprise banking scenarios and practical laboratories.

Include a complete enterprise banking storage-performance and capacity case study covering database data files, transaction logs, WAL, financial journals, database buffer pools, random page reads, sequential log writes, storage IOPS, throughput, latency, queue depth, write amplification, durability, storage endurance, replication, backups, analytical scans, storage saturation and combined CPU-memory-storage capacity planning.

Distinguish actual execution results from theoretical models and illustrative assumptions. Do not claim physical storage characteristics that cannot be verified in the execution environment.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

**The central engineering principle of Lesson 023:** memory capacity is not simply the amount of RAM installed in a server. It is the combined behavior of virtual address mappings, physical residency, working sets, allocation lifetimes, translation efficiency, reclamation and resource limits. Understanding these mechanisms is essential for designing predictable, scalable and reliable enterprise systems.
