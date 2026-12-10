---
status: learning
tags: [systems, cs-and-systems-engineering, core-systems]
updated: 2026-12
---

# 💻 PILLAR 2: OPERATING SYSTEMS & KERNEL INTERNALS
## *Granular 7-Day Mastery Roadmap, Daily Production Labs & Kernel Profiling Crucible (Days 8–14)*

> **Navigation:** [⬅️ Previous: Pillar 1: Computer Architecture](../pillar-01-computer-architecture/computer-architecture-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](operating-systems-master-specification.md) | [Next: Pillar 3: Networking ➡️](../pillar-03-networking-and-web-protocols/networking-web-protocols-roadmap.md)

---

```
========================================================================================================================
                               PILLAR 2: 7-DAY KERNEL INTERNALS CURRICULUM ARCHITECTURE
========================================================================================================================

  [ DAY 08: TASK_STRUCT & SWITCH ]  Linux task_struct ──► Context Switch Overhead (1-2µs direct vs 10-30µs cache miss)
                                           │
  [ DAY 09: CPU SCHEDULING ]        Completely Fair Scheduler (CFS) ──► EEVDF Virtual Deadlines ──► Priority Inversion
                                           │
  [ DAY 10: VIRTUAL MEMORY ]        CR3 4-Level Paging ──► Page Faults (Minor/Major) ──► Huge Pages (2MB/1GB) & TLB
                                           │
  [ DAY 11: SYSCALLS & ZERO-COPY ]  Ring 3 to Ring 0 ──► sendfile() & splice() ──► 0-Copy DMA Bypass
                                           │
  [ DAY 12: ASYNC I/O: EPOLL & URING] select/poll ──► epoll (EPOLLET) ──► io_uring SQ/CQ Shared-Memory Lockless Rings
                                           │
  [ DAY 13: SYNCHRONIZATION & CAS ]  Linux futex ──► Atomic CAS (cmpxchg16b) ──► Treiber Stack Tagged Pointer ABA Guard
                                           │
  [ DAY 14: VFS & CAPSTONE CRUCIBLE] VFS Inodes/Dentries ──► Page Cache Flushers ──► High-Throughput WAL Engine Design
========================================================================================================================
```

---

## 🧭 CURRICULUM OVERVIEW & PEDAGOGICAL STANDARD

The operating system kernel is the master resource virtualizer. High-throughput distributed systems require deep mechanical sympathy with how the kernel schedules threads, manages virtual memory, handles I/O completions, and arbitrates locks.

Every day in this 7-day curriculum adheres to our publication-grade standard:
1. **Theoretical Deep-Dive & Mathematical Invariants:** Concrete formulas (Context Switch Cost, `vruntime` Decay, 4-Level Page Walks, Little's Law, Syscall Overhead).
2. **5W1H Systems Dimension:** What, Who, When, Where, Why, and How.
3. **Kernel Architecture Diagrams:** ASCII visual topologies of `task_struct`, page table walks, `io_uring` ring buffers, and `futex` state transitions.
4. **Hands-On Production Lab:** Zero-allocation, production code in modern C++20, C99, or C# .NET 9.
5. **Kernel Profiling Protocol:** Measuring kernel events using Linux `perf stat`, `strace -c`, and hardware event counters (`context-switches`, `dTLB-load-misses`, `page-faults`).
6. **Senior / Principal Spoken Interview Drill:** Verbatim 20–30s verbal responses with trade-off defense.

---

## 📅 DAY-BY-DAY CURRICULUM & PRODUCTION LAB SYLLABUS

### 📍 [DAY 8: Linux task_struct, Context Switch Mechanics & Thread Execution Costs](day-008-linux-task-struct-context-switch-mechanics-thread.md)
* **Pedagogical Objective:** Master the internal architecture of `struct task_struct`, thread control blocks, kernel stacks, direct vs indirect context switch overhead, and 1:1 vs M:N concurrency execution models.
* **5W1H Taxonomy Focus:**
  * *What:* The unified execution entity of Linux (`task_struct`), kernel stack allocation (8 KB or 16 KB), and `switch_to()` register swapping.
  * *Why:* Context switching burns CPU cycles and evicts working sets from L1/L2 caches, causing dramatic tail latency spikes.
  * *How:* Designing thread-pool runtimes with thread affinities (`pthread_setaffinity_np`) to maximize cache residency.
* **Kernel Architecture Blueprint:**
  ```
  Process Memory Space (MM_STRUCT)                    Thread 0 (TASK_STRUCT)          Thread 1 (TASK_STRUCT)
  ┌──────────────────────────────┐                   ┌───────────────────────┐       ┌───────────────────────┐
  │ 4-Level Page Tables (CR3)    │◄──────────────────┤ mm_struct*            │       │ mm_struct* (Shared!)  ├──────┐
  │ Heap, BSS, Code, Data        │                   │ pid = 1001, tgid=1000 │       │ pid = 1002, tgid=1000 │      │
  │ File Descriptors (files_struct)                  │ Kernel Stack (16 KB)  │       │ Kernel Stack (16 KB)  │      │
  └──────────────────────────────┘                   └───────────┬───────────┘       └───────────┬───────────┘      │
                                                                 │                               │                  │
                         Thread Context Switch: `__switch_to()`  ▼                               ▼                  │
                         Saves Callee-Saved Regs (RBP, RBX, R12-R15) ──► CR3 Unchanged! (Zero TLB Shootdown)        │
                         ===================================================================================        ▼
                         Process Context Switch: Swaps CR3 Root Pointer ──► Full TLB Invalidation! ◄────────────────┘
  ```
* **Daily Production Lab:**
  - **Filename:** `day_08_context_switch_bench.cpp`
  - **Task:** Implement high-precision context switch latency benchmarks comparing:
    1. Two threads ping-ponging via POSIX pipe (`pipe()`).
    2. Two processes ping-ponging via UNIX domain socket.
    3. Thread yielding via `sched_yield()` under differing working set memory sizes (1 KB vs 10 MB cache pollution).
* **Kernel Profiling Drill:**
  - `perf stat -e context-switches,cpu-migrations,cycles,L1-dcache-load-misses ./day_08_bench`
  - Target: Quantify direct register swap overhead ($1	ext{–}2\mu s$) vs indirect cache pollution overhead ($10	ext{–}30\mu s$).
* **Senior Spoken Drill (20–30s):**
  > *"A thread context switch is far more expensive than the 1–2 microseconds needed to swap CPU registers and kernel stacks. The primary performance degradation is indirect: cold-cache pollution across L1 and L2 caches and TLB invalidation. In high-performance backend systems, we avoid thread-per-request architectures, adopting event-driven or worker-pool models pinned to CPU cores via `pthread_setaffinity_np` to maintain hot cache residency."*

---

### 📍 [DAY 9: CPU Scheduling: Linux CFS, EEVDF & Priority Inversion](day-009-cpu-scheduling-linux-cfs-eevdf-priority-inversion.md)
* **Pedagogical Objective:** Master Linux completely fair scheduling, `vruntime` red-black tree mechanics, the Linux 6.6+ EEVDF scheduler, priority inversion failure modes, and priority inheritance protocols.
* **5W1H Taxonomy Focus:**
  * *What:* CFS red-black tree runqueues, nice values $(-20 	o +19)$, and EEVDF virtual deadline invariants.
  * *Why:* Real-world tasks have mixed CPU/IO characteristics; naive scheduling starves interactive tasks or induces unbounded scheduling jitter.
  * *How:* Virtual runtime normalization ($vruntime += \Delta 	imes 1024 / weight$) and Priority Inheritance locks.
* **Kernel Architecture Blueprint:**
  ```
                               LINUX CFS RED-BLACK TREE RUNQUEUE
                                            [ Node 2 ]
                                         (vruntime = 1500)
                                           /                                                    /                                              [ Node 1 ]          [ Node 3 ]
                              (vruntime = 1200)   (vruntime = 1800)
                                     ▲
                                     │
           `rb_leftmost` Pointer ────┘  (Always picks task with lowest vruntime)
  ```
* **Mathematical Invariant:**
  $$vruntime_{new} = vruntime_{old} + \Delta_{exec\_time} 	imes rac{NICE\_0\_LOAD}{weight_i}$$
  $$d_i = e_i + rac{q}{w_i} \quad 	ext{(EEVDF Virtual Deadline Invariant)}$$
* **Daily Production Lab:**
  - **Filename:** `day_09_cfs_eevdf_simulator.cpp`
  - **Task:** Build a discrete-event CPU scheduler simulator in C++20 modeling:
    1. Red-black tree runqueue with weighted tasks.
    2. CFS `vruntime` progression across nice levels.
    3. EEVDF lag calculation and earliest eligible virtual deadline preemption.
    4. Mutex with Priority Inheritance preventing priority inversion.
* **Kernel Profiling Drill:**
  - Trace real-time scheduling latency with `perf sched record` and `perf sched latency`.
* **Senior Spoken Drill (20–30s):**
  > *"Linux CFS guarantees fair CPU allocation by tracking virtual runtime (`vruntime`) in a red-black tree, picking the leftmost node with the lowest accumulated execution time. However, CFS could delay latency-critical tasks if their vruntime was balanced. Linux 6.6 introduced EEVDF, adding virtual deadlines that enforce bounded scheduling latency. In real-time threads, priority inversion is prevented by priority inheritance, which temporarily boosts the lock holder's priority to that of the highest blocked thread."*

---

### 📍 [DAY 10: Virtual Memory & 4-Level Paging: Page Faults, TLB & Huge Pages](day-010-virtual-memory-4-level-paging-page-faults-tlb.md)
* **Pedagogical Objective:** Master x86-64 4-level paging walks, CR3 register operations, 64-bit PTE flags, the three-tier page fault taxonomy, TLB invalidation shootdowns, and 2 MB / 1 GB HugePages.
* **5W1H Taxonomy Focus:**
  * *What:* Virtual address translation via MMU, Translation Lookaside Buffer (TLB), and Page Table Entries (PTE).
  * *Why:* Multi-gigabyte working sets thrash the TLB, turning every memory load into a 4-level serialized memory walk.
  * *How:* Backing high-capacity buffers with 2 MB or 1 GB HugePages (`MAP_HUGETLB`) and optimizing page fault lifecycles.
* **Kernel Architecture Blueprint:**
  ```
  Virtual Address [47:0] (Canonical 48-bit form):
  ┌──────────┬──────────┬──────────┬──────────┬────────────────────────┐
  │ PML4 (9) │ PDPT (9) │  PD (9)  │  PT (9)  │   Page Offset (12)     │
  └────┬─────┴────┬─────┴────┬─────┴────┬─────┴───────────┬────────────┘
       │          │          │          │                 │
  CR3 ─┼──► PML4  │          │          │                 │
       └──────────┼──► PDPT  │          │                 │
                  └──────────┼──► PD    │                 │
                             └──────────┼──► PT           │
                                        └───────► [ 4 KB Physical Frame ] + Offset
  ```
* **Daily Production Lab:**
  - **Filename:** `day_10_hugepage_allocator.cpp`
  - **Task:** Build a memory allocator comparing standard 4 KB `malloc()` vs 2 MB HugePages using `mmap(..., MAP_HUGETLB | MAP_ANONYMOUS)` on a 1 GB array with random pointer dereferences.
* **Kernel Profiling Drill:**
  - `perf stat -e dTLB-loads,dTLB-load-misses,page-faults,minor-faults,major-faults ./day_10_allocator`
  - Target: Demonstrate $>95\%$ drop in `dTLB-load-misses` and $>2.5	imes$ speedup on random reads.
* **Senior Spoken Drill (20–30s):**
  > *"Every virtual memory dereference requires translating virtual addresses through a 4-level page table walk via CR3. When access patterns exceed the TLB reach, the CPU suffers costly multi-cycle page walks. High-throughput in-memory databases like Redis and database buffer pools configure 2 MB Huge Pages to drastically compress page table memory footprints and eliminate TLB thrashing under heavy random access."*

---

### 📍 [DAY 11: Linux I/O Subsystems, Syscall Architecture & Zero-Copy](day-011-linux-io-subsystems-syscall-architecture-zero.md)
* **Pedagogical Objective:** Master the Ring 3 to Ring 0 boundary crossing, `SYSCALL` instruction costs, KPTI overhead, standard 4-copy I/O pipelines, and Linux Zero-Copy (`sendfile`, `splice`, `vmsplice`).
* **5W1H Taxonomy Focus:**
  * *What:* Kernel transition boundaries, Page Cache DMA pipelines, and zero-copy primitives.
  * *Why:* Standard `read`/`write` streaming incurs 4 memory copies and 4 context switches, thrashing CPU caches and choking memory bandwidth.
  * *How:* Streaming from Page Cache directly to NIC ring buffers using `sendfile()` and `TCP_CORK`.
* **Kernel Architecture Blueprint:**
  ```
  STANDARD 4-COPY STREAMING:
  NVMe ──(DMA)──► Page Cache ──(CPU Copy 1)──► User Buffer ──(CPU Copy 2)──► Socket Buffer ──(DMA)──► NIC Ring

  LINUX ZERO-COPY `sendfile()`:
  NVMe ──(DMA)──► Page Cache ──────────────────────────────────────────────(DMA Copy via Descriptors)──► NIC Ring
                  (0 CPU Copies! CPU never touches the data payload!)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_11_zerocopy_streamer.cpp`
  - **Task:** Build a high-throughput network file streamer comparing standard `read()`/`write()` loops against `sendfile()` with `TCP_CORK` packet bundling over 10 GB file streaming.
* **Kernel Profiling Drill:**
  - `strace -c ./day_11_streamer`
  - `perf stat -e syscalls:sys_enter_read,syscalls:sys_enter_write,cycles,instructions ./day_11_streamer`
* **Senior Spoken Drill (20–30s):**
  > *"Traditional file streaming induces 4 memory copies and 4 user-to-kernel context switches, thrashing CPU caches. Linux `sendfile` and `splice` achieve zero-copy transfer by plumbing kernel page cache buffers directly into network socket descriptors using NIC scatter-gather DMA. This eliminates CPU memory bandwidth bottlenecks and doubles network streaming throughput."*

---

### 📍 [DAY 12: Asynchronous I/O: epoll vs Modern Linux io_uring](day-012-asynchronous-io-epoll-vs-modern-linux-io-uring.md)
* **Pedagogical Objective:** Master scalable I/O multiplexing, comparing $O(N)$ scanning (`select`/`poll`), $O(1)$ readiness notification (`epoll` with `EPOLLET`), and modern true asynchronous completion via Linux `io_uring`.
* **5W1H Taxonomy Focus:**
  * *What:* Readiness notifications (`epoll`) vs asynchronous completion queues (`io_uring`).
  * *Why:* `epoll` requires syscalls for every notification AND every subsequent read/write. `io_uring` operates with zero syscalls in the hot loop.
  * *How:* Dual shared-memory lockless ring buffers (Submission Queue SQ, Completion Queue CQ) and kernel SQPOLL worker threads.
* **Kernel Architecture Blueprint:**
  ```
  USER SPACE                                                KERNEL SPACE
  ┌─────────────────────────────────┐                       ┌─────────────────────────────────┐
  │ SUBMISSION QUEUE (SQ Ring)      │──► Lockless Memory ──►│ Kernel Worker Thread (SQPOLL)   │
  │ Application pushes I/O requests │    Shared via mmap()  │ Executes NVMe/Network I/O       │
  └─────────────────────────────────┘                       └────────────────┬────────────────┘
                                                                             │
  ┌─────────────────────────────────┐                       ┌────────────────▼────────────────┐
  │ COMPLETION QUEUE (CQ Ring)      │◄── Lockless Memory ───┤ Posts Completed CQEs            │
  │ Application pops completed I/O  │    Shared via mmap()  │ (Zero Syscalls In Hot Loop!)    │
  └─────────────────────────────────┘                       └─────────────────────────────────┘
  ```
* **Daily Production Lab:**
  - **Filename:** `day_12_epoll_vs_iouring.cpp`
  - **Task:** Build a high-performance network echo server implementing an `epoll` edge-triggered event loop alongside an `io_uring` SQ/CQ submission loop.
* **Kernel Profiling Drill:**
  - Benchmark concurrent throughput under 20,000 active connections; compare context switch rates and CPU utilization.
* **Senior Spoken Drill (20–30s):**
  > *"Linux `epoll` tells us when an operation is ready, requiring subsequent read and write syscalls that cross the user-to-kernel boundary. Linux `io_uring` is a true asynchronous completion model: user-space submits I/O descriptors directly into a shared-memory Submission Queue, and the kernel posts results to a Completion Queue without context switches. Using SQPOLL, systems process millions of I/O operations per second with zero syscall overhead."*

---

### 📍 [DAY 13: Synchronization Primitives & Lock-Free Internals: Futex, CAS & Tagged Pointers](day-013-synchronization-primitives-lock-free-internals.md)
* **Pedagogical Objective:** Master fast userspace mutexes (`futex`), atomic compare-and-swap (`CMPXCHG`), lock-free data structures, the ABA problem, and 128-bit tagged pointer mitigations.
* **5W1H Taxonomy Focus:**
  * *What:* The Linux `futex` syscall, lock-free Treiber stacks, and atomic CAS invariants.
  * *Why:* Heavy lock contention causes thread descheduling and kernel sleep context switches ($>5\mu s$). Naive CAS causes silent data corruption via the ABA vulnerability.
  * *How:* User-space atomic fast paths with kernel `futex` wait fallbacks, and 128-bit double-word CAS (`cmpxchg16b`).
* **Kernel Architecture Blueprint:**
  ```
  USER SPACE: Fast Path (Zero Syscalls!)
  [ Atomic CAS on 32-bit Integer ] ──► Uncontended? ──► YES ──► [ ACQUIRE LOCK (Zero Syscall) ]
                                                   ──► NO  ──► [ FALLBACK TO SLOW PATH ]
                                                                             │
  KERNEL SPACE: Slow Path                                                   ▼
  [ sys_futex(FUTEX_WAIT) ] ──► Hash Bucket ──► Puts Thread to Sleep in Wait Queue (Context Switch)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_13_lockfree_treiber_stack.cpp`
  - **Task:** Build a thread-safe Lock-Free Treiber Stack in C++20 using 128-bit atomic CAS (`cmpxchg16b`) with tagged pointer ABA mitigation and compare against mutex-guarded stacks.
* **Kernel Profiling Drill:**
  - Measure lock contention and CPU cycles under 16 concurrent worker threads performing $10^7$ push/pop operations.
* **Senior Spoken Drill (20–30s):**
  > *"A Linux futex provides zero-syscall locking when uncontended by performing atomic CAS in user space, falling back to kernel sleep only during contention. In lock-free data structures like the Treiber stack, atomic CAS is vulnerable to the ABA problem when memory is recycled. We eliminate ABA by pairing pointers with 64-bit monotonic sequence counters using 128-bit atomic double-word CAS or Hazard Pointers."*

---

### 📍 [DAY 14: VFS, Page Cache Durability & Pillar 2 Capstone Crucible](day-014-vfs-page-cache-durability-pillar-2-capstone.md)
* **Pedagogical Objective:** Master the Linux Virtual File System (VFS), Page Cache writeback mechanics, durability guarantees (`fsync` vs `fdatasync`), and execute the Pillar 2 Capstone Crucible.
* **5W1H Taxonomy Focus:**
  * *What:* VFS inodes, dentries, superblocks, Page Cache dirty writeback, and disk synchronization.
  * *Why:* Unflushed page cache entries are lost on power failures. Reckless `fsync()` calls stall write pipelines and crush disk IOPS.
  * *How:* Batching writes into sequential commit buffers, using `fdatasync()` to skip metadata inode updates, and tuning kernel flusher sysctls.
* **Kernel Architecture Blueprint:**
  ```
  Application Write Buffer ──► VFS (sys_write) ──► Linux Page Cache (Marked DIRTY) ──► Return to App (Instant!)
                                                                 │
                                     ┌───────────────────────────┴───────────────────────────┐
                                     ▼                                                       ▼
                      [ Background Flusher Daemon ]                           [ Explicit fdatasync() Call ]
                      Triggered by `dirty_background_ratio`                   Drains Dirty Pages to NVMe
                      Writes back asynchronously in background                Synchronous Barrier: Blocks until Acked!
  ```
* **Pillar 2 Capstone Crucible & Mock Interview:**
  * **System Design Problem:** *"Design a High-Throughput Distributed Write-Ahead Log (WAL) Storage Engine on Linux achieving 500,000 fsyncs/sec with Zero-Copy, `io_uring`, HugePages, and Lock-Free Ring Buffers."*
  * **Verbatim Spoken Defense:** Synthesizing all of Pillar 2 under 45-minute senior interview conditions.

---

## ⚖️ SENIOR & STAFF CANDIDATE EVALUATION RUBRIC (PILLAR 2)

```
┌──────────────────────────────┬─────────────────────────────────────────────────────────┬─────────────────────────────────────────────────────────┐
│ EVALUATION DIMENSION         │ SENIOR SYSTEMS ENGINEER (L5)                            │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+)            │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 1. Process & Thread Models   │ Understands thread context switch costs (~1-2µs).       │ Quantifies indirect cache pollution (~10-30µs) and      │
│                              │ Uses thread pools instead of spawning arbitrary threads.│ designs core-pinned event loop execution models.        │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 2. Virtual Memory & Paging   │ Knows what a page fault is and avoids SIGSEGV.          │ Explains 4-level CR3 walks, calculates TLB reach, and   │
│                              │                                                         │ leverages 2MB/1GB HugePages for in-memory databases.    │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 3. I/O & Networking Multiplex│ Uses non-blocking sockets and epoll.                    │ Contends epoll readiness vs io_uring completion models; │
│                              │                                                         │ architects zero-copy pipelines with sendfile and splice.│
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 4. Synchronization & Locking │ Uses mutexes, rwlocks, and avoids obvious deadlocks.    │ Implements lock-free CAS algorithms with tagged pointer │
│                              │                                                         │ ABA mitigations; explains futex userspace fast paths.   │
└──────────────────────────────┴─────────────────────────────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Pillar 1: Computer Architecture](../pillar-01-computer-architecture/computer-architecture-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](operating-systems-master-specification.md) | [Next: Pillar 3: Networking ➡️](../pillar-03-networking-and-web-protocols/networking-web-protocols-roadmap.md)
