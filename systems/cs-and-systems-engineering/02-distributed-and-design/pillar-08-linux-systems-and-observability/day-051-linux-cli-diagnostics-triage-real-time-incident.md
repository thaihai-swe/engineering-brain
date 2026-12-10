---
status: learning
tags: [systems, cs-and-systems-engineering, distributed-and-design]
updated: 2026-12
---

# 🚨 DAY 51: LINUX CLI DIAGNOSTICS TRIAGE, KERNEL SUBSYSTEM FORENSICS & REAL-TIME INCIDENT RESPONSE

> **Navigation:** [⬅️ Previous: Day 50: Linux Kernel Architecture, System Calls & Context Switch Physics](day-050-linux-kernel-architecture-syscalls-context-switch.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 8 Roadmap](linux-systems-observability-roadmap.md) | [Next: Day 52: eBPF Architecture, Kernel Probes & Real-Time Socket Profiling ➡️](day-052-ebpf-architecture-kernel-probes-socket-tracing.md)

---

```
+======================================================================================================================+
|                   PILLAR 8: LINUX SYSTEMS PROGRAMMING, OBSERVABILITY & CONTAINER INTERNALS                           |
|                   DAY 51: LINUX CLI DIAGNOSTICS TRIAGE & REAL-TIME INCIDENT RESPONSE                                 |
+======================================================================================================================+
|  Author: Principal Linux Kernel & Systems SRE Architect                                                              |
|  Topic: Brendan Gregg USE Method, Subsystem Forensics (/proc), Socket Queue Triage & Real-Time Incident Response     |
|  Target Level: Senior Staff / Principal Systems Architect (L6 / L7+)                                                 |
+======================================================================================================================+
```

```
========================================================================================================================
                                 5-MINUTE PRODUCTION OUTAGE TRIAGE DECISION MATRIX
========================================================================================================================

  CRITICAL ALERT: P99 Latency > 2.5s / 5xx HTTP Surge / Traffic Dropping
                               │
            ┌──────────────────┴──────────────────┐
            ▼                                     ▼
    [ vmstat 1 ]                          [ ss -tulpn / ss -ntp ]
    ├── r > nproc?                        ├── LISTEN Recv-Q > 0?
    │   └─► CPU Saturation                    │   └─► App Thread Pool Deadlock / Worker Starvation
    ├── b > 0 & wa > 15%?                 ├── LISTEN Recv-Q == Send-Q?
    │   └─► Disk I/O Bottleneck / Fsync       │   └─► somaxconn Backlog Drop / SYN Drop
    └── si/so > 0?                        └── ESTAB Send-Q > 0?
        └─► Memory Swapping / Direct Reclaim      └─► Downstream Peer Throttling / Network Bottleneck
            │                                         │
            ▼                                         ▼
    [ mpstat -P ALL 1 ]                   [ /proc/net/dev & ethtool -S ]
    └── %soft on CPU0 > 80%?              └── rx_dropped > 0?
        └─► Softirq NIC IRQ Imbalance         └─► Ring Buffer Overrun / RPS Disabled
========================================================================================================================
```

---

## 🧭 CURRICULUM SYLLABUS & PEDAGOGICAL CONTRACT

In a mission-critical production incident, guessing is malpractice. When an SLA burns at $10,000 per second and P99 latencies breach contract limits, uncalibrated debugging—such as blindly attaching `strace` to a saturated binary or cycling container pods—often triggers a cascading brownout that turns an isolated degradation into a catastrophic multi-datacenter outage.

A Principal Systems SRE and Linux Kernel Architect operates with systematic, deterministic mechanical sympathy. Within sixty seconds of incident declaration, a Staff+ engineer interrogates the kernel subsystem layers in a strict hierarchical order using the **Brendan Gregg USE Method** (Utilization, Saturation, Errors). They isolate whether the bottleneck resides in CPU scheduling queues (`r > nproc`), block-device request backlogs (`await` vs `svctm`), memory allocator direct reclaim pressure (`MemAvailable` vs page cache collapse), single-core softirq interrupt storms (`NET_RX_SOFTIRQ`), or socket backlog saturation (`Recv-Q` in `LISTEN` state).

### The 5W1H Production Systems Engineering Dimension

| Dimension | Engineering Reality & Incident Operations Invariant |
| :--- | :--- |
| **1. WHAT** | • A rigorous, deterministic methodology and CLI toolkit for Linux kernel diagnostics triage, combining the USE Method, `/proc` virtual filesystem forensics, socket buffer queue analytics, and kernel event telemetry.<br>• Real-time isolation of CPU run-queue starvation, memory direct reclaim stalls, storage writeback fsync storms, network interrupt imbalance, and TCP listen backlog exhaustion. |
| **2. WHO** | • Principal SRE Architects, Production Infrastructure Tech Leads, Cloud-Native Systems Engineers, and High-Throughput Distributed Systems Developers responsible for five-nines (99.999%) availability and sub-millisecond service reliability. |
| **3. WHEN** | • **Immediate Real-Time Incident Response:** Within the first 0–300 seconds of a P0/P1 production incident alert.<br>• **Pre-Flight Performance Validation:** Before greenlighting new microservices, kernel upgrades, or container density modifications into multi-tenant production fleets.<br>• **Capacity & Saturation Auditing:** During peak promotional load events (Black Friday, flash sales, financial market opens). |
| **4. WHERE** | • Bare-metal compute instances, Linux kernel hypervisors (KVM), container runtimes (runc, containerd, Kubernetes worker nodes), edge API gateways (Envoy, Nginx), distributed databases (PostgreSQL, Cassandra, ScyllaDB), and low-latency storage engines. |
| **5. WHY** | • Naive engineers guess: they restart services, increase RAM limits blindly, or fire up intrusive tracing tools (`strace -p <pid>`) that induce 50x syscall latency overhead and brown out production.<br>• Microscopic kernel bottlenecks—such as a single NIC IRQ pinned to CPU 0 causing ring-buffer drops while 63 other CPU cores sit at 95% idle—remain completely invisible to naive top-level cluster metrics like "Average CPU Utilization". |
| **6. HOW** | • Systematically executing the USE Method across CPU, Memory, Storage, and Network subsystems.<br>• Correlating `/proc/stat`, `/proc/meminfo`, `/proc/diskstats`, `/proc/net/dev`, and `/proc/net/tcp` with zero-overhead user-space parsers.<br>• Deploying automated self-healing logic and deterministic remediation playbooks (RPS steering, somaxconn tuning, cgroup memory throttling). |

---

## 1. 🏗️ ARCHITECTURAL CORE & DEEP-DIVE THEORY

### 1.1 The Brendan Gregg USE Method Philosophy: Utilization, Saturation, Errors

Pioneered by Brendan Gregg, the **USE Method** (Utilization, Saturation, Errors) is an algorithmic triage methodology designed to achieve 100% diagnostic coverage across all hardware and operating system resources within minutes, eliminating cognitive bias and trial-and-error debugging.

For **every physical and logical resource** in the system (CPUs, Memory, Storage Devices, Network Interfaces, Interconnect Buses, Socket Buffers), the engineer inspects exactly three metrics:

```
+------------------------------------------------------------------------------------------------------+
|                                   THE BRENDAN GREGG USE TRIAD                                        |
+-------------------+----------------------------------------------------+-----------------------------+
| Metric Dimension  | Operational Definition                             | Primary CLI Forensic Tools  |
+-------------------+----------------------------------------------------+-----------------------------+
| 1. UTILIZATION    | The percentage of time the resource was busy       | `vmstat 1`, `mpstat 1`,     |
|                   | servicing work, or the proportion of capacity used | `iostat -xz 1`, `free -h`   |
+-------------------+----------------------------------------------------+-----------------------------+
| 2. SATURATION     | The degree to which extra work is queued up that   | `vmstat` (`r`, `b`),        |
|                   | cannot be serviced immediately by the resource     | `iostat` (`avgqu-sz`), `ss` |
+-------------------+----------------------------------------------------+-----------------------------+
| 3. ERRORS         | The count of explicit error events, hardware       | `dmesg -T`, `netstat -s`,   |
|                   | faults, packet drops, or corrected/uncorrected bus | `ethtool -S`, `/proc/vmstat`|
+-------------------+----------------------------------------------------+-----------------------------+
```

#### Why Utilization Alone Is a Lethal Trap
Traditional monitoring dashboards prominently feature "Average CPU Utilization" or "Memory Usage %". In high-concurrency systems, utilization alone fails to reflect performance degradation:
1. **Queuing Latency Explosions:** Due to queuing theory ($M/M/1$ and $M/G/1$), queue wait times do not increase linearly with utilization. As utilization approaches 80–90%, queue depth and latency explode asymptotically toward infinity. A jump from 85% to 92% utilization can increase P99 latency by 500%.
2. **Sub-Core Inhomogeneity:** In a 128-core system, if single-threaded lock contention or NIC hardirq processing pins Core 0 to 100% while Cores 1–127 sit at 0%, aggregate CPU utilization reads a benign $0.78\%$, completely masking total system stalling.
3. **Capacity Masking:** An NVMe SSD processing requests at Queue Depth 1 may report $100\%$ `%util` in `iostat` simply because it was never completely idle, despite operating at only $1.5\%$ of its maximum IOPS ceiling.

---

### 1.2 CPU Subsystem Diagnostics: Schedulers, Run-Queues & Softirq Physics

The Linux Completely Fair Scheduler (CFS) and modern Earliest Eligible Virtual Deadline First (EEVDF) scheduler maintain per-CPU run-queues organized as red-black trees or augmented trees of runnable `task_struct` entities.

```
[ PHYSICAL CPU CORES ]
 ├── CPU 0 Run-Queue: [ T1 ] ──► [ T2 ] ──► [ T3 ] (Runnable tasks 'r') ──► Cur Task on Core
 ├── CPU 1 Run-Queue: [ T4 ]
 ├── CPU 2 Run-Queue: [ ] (Idle - pulls from other cores via load_balance())
 └── CPU 3 Run-Queue: [ T5 ] ──► [ T6 ]
```

#### 1.2.1 `vmstat 1` Subsystem Analysis
The `vmstat` (Virtual Memory Statistics) utility provides the fastest, lowest-overhead overview of CPU, memory, and I/O scheduling state.

```bash
$ vmstat 1
procs -----------memory---------- ---swap-- -----io---- -system-- ------cpu-----
 r  b   swpd   free   buff  cache   si   so    bi    bo   in   cs us sy id wa st
 6  1      0 125430  45200 892340    0    0    12   180 2500 4800 65 25 10  0  0
```

* **`r` (Runnable Tasks):** The total number of processes currently executing on CPU cores plus those queued in CFS run-queues waiting for a timeslice.
  * **Invariant Rule:** If $r > 	ext{nproc}$ (total logical CPU cores), the CPU subsystem is **saturated**. Threads are experiencing scheduler run-queue delay, directly amplifying application latency.
* **`b` (Blocked Tasks):** The number of processes placed in `TASK_UNINTERRUPTIBLE` sleep (D-state). These tasks cannot be interrupted by signals (even `SIGKILL` / `kill -9`). They are waiting on hardware resources: disk reads/writes, NFS RPC replies, or kernel lock acquisitions (`down_read`, mutex contention).
  * **Invariant Rule:** In a healthy compute-bound system, $b = 0$. If $b > 0$ accompanied by elevated `wa`, storage I/O is stalling the application.
* **`cs` (Context Switches / Second):** Total thread context switches across all cores. Context switches consume $1.5	ext{ \mu s} - 3.0	ext{ \mu s}$ of CPU time in register saves, kernel stack pivoting, and TLB cache invalidation. A rate exceeding $100,000/	ext{sec}$ on an 8-core host indicates pathological thread thrashing or lock contention.
* **`in` (Interrupts / Second):** Hardware interrupt frequency.
* **`us` (User CPU %):** Time spent executing unprivileged user-space code.
* **`sy` (System / Kernel CPU %):** Time spent executing kernel code on behalf of user processes (system calls) or kernel threads.
  * **Diagnostic Threshold:** If `sy > 30%`, the system is squandering cycles on kernel overhead (excessive syscalls, page allocation contention, futex wakeups, or `mmap_lock` serialization).
* **`wa` (I/O Wait %):** Idle CPU cycles during which at least one thread was blocked in `TASK_UNINTERRUPTIBLE` waiting for an I/O request to complete.
* **`st` (Steal Time %):** Time involuntary spent by the hypervisor servicing another virtual machine on the same physical socket. Elevated `st` (> 3–5%) indicates noisy-neighbor hypervisor oversubscription in public clouds.

#### 1.2.2 `mpstat -P ALL 1`: Detecting Single-Core Softirq Imbalance
Aggregate CPU metrics conceal single-core bottlenecks. The `mpstat` tool exposes per-core granular utilization:

```bash
$ mpstat -P ALL 1
CPU    %usr   %nice    %sys %iowait    %irq   %soft  %steal  %guest   %idle
all   15.20    0.00    5.10    0.10    0.20   12.50    0.00    0.00   66.90
  0    2.00    0.00   10.00    0.00    1.00   87.00    0.00    0.00    0.00  <-- BOTTLENECK!
  1   18.00    0.00    4.50    0.10    0.10    1.00    0.00    0.00   76.30
  2   19.50    0.00    4.20    0.10    0.10    0.80    0.00    0.00   75.30
  3   21.30    0.00    1.70    0.20    0.00    1.20    0.00    0.00   75.60
```

* **The Softirq Crisis (`%soft`):** In the trace above, aggregate CPU utilization is only $33.1\%$, yet CPU 0 is pinned at **$87.0\%$ `%soft`** with **$0.0\%$ `%idle`**.
* **Root Cause Mechanism:** When an Ethernet NIC receives packets, it issues a hardware interrupt (hardirq). The kernel hardirq handler acknowledges the NIC and schedules a software interrupt (`NET_RX_SOFTIRQ`), which executes NAPI polling in the context of the `ksoftirqd/0` kernel thread.
* If Receive Side Scaling (RSS) is disabled, or if the hardware NIC IRQ affinity (`/proc/irq/<irq>/smp_affinity`) pins all ring-buffer interrupts to CPU 0, CPU 0 becomes completely consumed draining the ring buffer. As CPU 0 saturates, the hardware ring buffer overflows, dropping packets (`rx_dropped`), triggering TCP timeouts, and collapsing cluster throughput.

#### 1.2.3 `pidstat 1 -u -d -r -w`: Per-Process Forensics
To isolate which process is responsible for CPU exhaustion:
* `pidstat 1 -u`: Displays `%usr`, `%system`, `%wait` (CFS run-queue scheduling delay), and CPU core assignment.
* `pidstat 1 -w`: Exposes voluntary (`cswch/s`) vs involuntary (`nvcswch/s`) context switches:
  * **Voluntary (`cswch/s`):** Process yielded CPU voluntarily waiting for I/O, a futex lock, or a socket read.
  * **Involuntary (`nvcswch/s`):** Process exhausted its CFS scheduler timeslice (`sched_latency`) or was preempted by a higher-priority task. High `nvcswch/s` proves intense CPU competition.

---

### 1.3 Memory Subsystem Diagnostics: Page Cache, Direct Reclaim & OOM-Killer

The Linux kernel virtual memory subsystem employs aggressive caching algorithms. Unused RAM is considered wasted RAM; therefore, the kernel dynamically allocates unmapped physical pages to the **Virtual File System (VFS) Page Cache** to accelerate disk reads and buffer writes.

```
+======================================================================================================+
|                                    TOTAL PHYSICAL RAM (MemTotal)                                     |
+=============================================+========================================================+
|             AVAILABLE MEMORY                |                  UNAVAILABLE MEMORY                    |
|              (MemAvailable)                 |                                                        |
+---------------------+-----------------------+--------------------------+-----------------------------+
| Free Pages          | Reclaimable Cache     | Anonymous Process Memory | Unreclaimable Kernel Memory |
| (MemFree)           | (Cached + SReclaim)   | (Active/Inactive Anon)   | (SUnreclaim + Kernel Stacks)|
| - Buddy Allocator   | - Inactive File Cache | - Application Heap / BSS | - Slab kmalloc allocations  |
|   freelists         | - Clean mmap pages    | - Stack / Thread Stacks  | - Page tables (PageTables)  |
| - Ready for instant | - Dentry / Inode Slab | - Cannot be freed        | - Locked pages (Mlocked)    |
|   allocation        |   reclaimable pages   |   without swapping       |                             |
+---------------------+-----------------------+--------------------------+-----------------------------+
```

#### 1.3.1 `free -h` & `/proc/meminfo` Forensics
```bash
$ free -h
              total        used        free      shared  buff/cache   available
Mem:           31Gi        18Gi       1.2Gi       450Mi        12Gi        12Gi
Swap:         8.0Gi       2.1Gi       5.9Gi
```

* **The "Linux Ate My RAM" Fallacy:** Naive operators look at `free: 1.2Gi` on a 32GB server and panic, believing 96% of memory is consumed. In reality, **`available: 12Gi`** indicates that 12GB of RAM can be allocated immediately by reclaiming page cache and clean slab buffers without forcing the host to swap.
* **Kernel Calculation of `MemAvailable` (from `mm/page_alloc.c`):**

$$	ext{MemAvailable} = 	ext{MemFree} - 	ext{low\_watermark} + \left(	ext{Active(file)} + 	ext{Inactive(file)} - \min\left(rac{	ext{FileCache}}{2}, 	ext{low\_watermark}
ight)
ight) + 	ext{SReclaimable}$$

#### 1.3.2 Memory Reclaim: `kswapd0` vs Synchronous Direct Reclaim
The kernel defines three memory watermarks per NUMA zone (`min`, `low`, `high` visible in `/proc/zoneinfo`):
1. **Above `high`:** Memory is abundant. The buddy allocator fulfills page requests instantaneously without background reclaim.
2. **Between `low` and `min`:** As free memory dips below `low`, the kernel wakes the asynchronous background memory reclamation daemon, **`kswapd0`**. `kswapd0` scans the inactive file LRU lists, flushing dirty pages and evicting clean pages until free memory returns above `high`. Application execution is **not stalled**.
3. **Below `min`:** If memory allocation demands outpace `kswapd0`'s reclamation rate, free memory collapses below `min`. The kernel enters **Synchronous Direct Reclaim**. The allocating user-space thread is **halted**; its CPU time is diverted into kernel space (`alloc_pages`), forcing it to synchronously write dirty pages to storage or reclaim dentries. P99 latencies skyrocket from microseconds to hundreds of milliseconds.

#### 1.3.3 Swapping Dynamics (`si` and `so`)
* In `vmstat`, `si` (swap-in) and `so` (swap-out) represent pages swapped per second.
* **Zero-Swap Policy for Low Latency:** For JVM runtimes, Go runtimes, in-memory databases (Redis), and real-time C++ engines, active swapping is fatal. Evoking a major page fault on a swapped memory page requires disk reads ($10	ext{ \mu s} - 10	ext{ ms}$), freezing application execution threads.

#### 1.3.4 Out-Of-Memory (OOM) Killer Mechanics
When direct reclaim fails to free memory below the `min` watermark and the buddy allocator cannot satisfy an order-0 page allocation, the kernel triggers `out_of_memory()` in `mm/oom_kill.c`.
* The kernel calculates an OOM score (`/proc/<pid>/oom_score`) based on the percentage of total RAM consumed by the process.
* **Tuning Immunity:** Critical infrastructure processes (e.g., SSH, Docker daemon, database primary) can be protected by writing to `/proc/<pid>/oom_score_adj`:
  * `-1000`: Absolute immunity (OOM killer will never terminate the process).
  * `+1000`: Maximum vulnerability (terminated first under memory exhaustion).

---

### 1.4 Storage & Block I/O Subsystem Diagnostics: Request Queues & NVMe Concurrency

The Linux Block I/O subsystem abstracts physical storage devices behind the Virtual File System (VFS), the page cache, and the **Multi-Queue Block Layer (`blk-mq`)**.

```
[ USER APPLICATION ] ──► write() ──► [ VFS Page Cache ] ──(Dirty Pages)
                                             │
                                             ▼ Direct I/O / fsync() / kworker
[ MULTI-QUEUE BLOCK LAYER (blk-mq) ]
 ├── Software Staging Queues (Per-CPU Core): Staged requests
 ├── I/O Schedulers: none (NVMe), mq-deadline, bfq
 └── Hardware Dispatch Queues (1 to 64K Queues on NVMe Controller)
                                             │
                                             ▼ DMA Transfer
[ PHYSICAL STORAGE CONTROLLER (PCIe NVMe / SAS / SATA) ]
```

#### 1.4.1 `iostat -xz 1` Forensics
```bash
$ iostat -xz 1
Device    r/s     w/s     rkB/s     wkB/s  rrqm/s  wrqm/s  %rrqm  %wrqm  r_await  w_await  aqu-sz  rareq-sz  wareq-sz  svctm  %util
nvme0n1  120.0  2450.0   4800.0  125000.0    0.0    150.0   0.0    5.8     0.45    48.20   28.50     40.0      51.0   0.39   98.5
```

* **`%util` (Device Saturation vs Concurrency Trap):**
  * Historical Definition: Percentage of wall-clock time during which the device was processing at least one request.
  * **The NVMe Concurrency Trap:** A legacy spinning disk (HDD) has a single read/write head; if `%util > 80%`, the mechanical actuator is saturated. An enterprise PCIe NVMe SSD features up to **64,000 independent hardware queues**, each capable of holding **64,000 commands**. A single synchronous thread issuing sequential writes at Queue Depth 1 will drive `%util` to **$100\%$**, even though the drive is operating at less than $2\%$ of its aggregate IOPS and bandwidth throughput!
* **The True Performance Anchors: `await`, `r_await`, and `w_await`:**
  * **`await`:** The average time (in milliseconds) from the moment a block request is submitted to the block layer queue until the hardware device signals completion via interrupt.
  * **Equation:** $	ext{await} = 	ext{Queue Wait Time} + 	ext{Device Hardware Service Time}$.
  * **`r_await` (Read Latency):** Directly impacts synchronous application reads (cache misses, database index lookups). Normal NVMe reads: $0.05	ext{ ms} - 0.20	ext{ ms}$. If `r_await > 5.0 ms`, the storage layer is experiencing severe read starvation.
  * **`w_await` (Write Latency):** Measures write request completion. In the trace above, `w_await: 48.20 ms` indicates massive writeback congestion.
* **`aqu-sz` (Average Queue Size):** The number of requests pending in the driver and hardware dispatch queues. If $	ext{aqu-sz} \gg 1$ and `await` is rising, the storage controller cannot flush requests fast enough.

---

### 1.5 Network Sockets & Transport Layer Diagnostics: Recv-Q vs Send-Q Duality

In incident triage, few metrics provide faster root-cause localization than the socket queue depths exposed by `ss` (Socket Statistics) and `/proc/net/tcp`.

```bash
$ ss -tulpn
Netid  State   Recv-Q  Send-Q   Local Address:Port   Peer Address:Port  Process
tcp    LISTEN  1024    1024           0.0.0.0:8080        0.0.0.0:*      users:(("api-srv",pid=4129,fd=7))
tcp    ESTAB   0       146000     10.0.1.15:45230     10.0.2.80:5432   users:(("api-srv",pid=4129,fd=12))
```

#### 1.5.1 The Critical State-Dependent Semantics of `Recv-Q` and `Send-Q`
Engineers frequently misinterpret `ss` output because the definitions of `Recv-Q` and `Send-Q` completely invert between the **`LISTEN`** state and the **`ESTABLISHED`** state:

```
+======================================================================================================+
|                         THE DUAL NATURE OF SOCKET QUEUES: LISTEN vs ESTABLISHED                      |
+================+================================================+====================================+
| Socket State   | Recv-Q Meaning                                 | Send-Q Meaning                     |
+================+================================================+====================================+
| LISTEN         | Current number of completed connections in the | Maximum connection backlog ceiling |
|                | accept queue waiting for application accept()  | min(backlog, net.core.somaxconn)   |
+----------------+------------------------------------------------+------------------------------------+
| ESTABLISHED    | Number of bytes received from network not yet  | Number of bytes queued in send     |
|                | read by the application (recv() backlog)       | buffer not yet acknowledged (ACK)  |
+================+================================================+====================================+
```

#### 1.5.2 Diagnosing `LISTEN` Backlog Saturation
* In the `LISTEN` trace: `Recv-Q: 1024`, `Send-Q: 1024`.
* **Mechanical Analysis:** The application created a TCP listening socket with `listen(fd, 1024)` and `/proc/sys/net/core/somaxconn` set to 1024. The TCP 3-way handshake has completed for 1,024 incoming client connections; they are sitting in the kernel's complete connection queue.
* Because `Recv-Q == Send-Q`, the accept queue is **100% full**.
* **Failure Consequence:** Any new incoming SYN packets from clients will be **silently dropped** by the kernel (or answered with a TCP RST if `net.ipv4.tcp_abort_on_overflow = 1`). Client applications experience connection timeouts (`ETIMEDOUT`) or connection refused (`ECONNREFUSED`).
* **Root Cause:** The application worker thread pool is either deadlocked on a mutex, blocked on a synchronous database query, or starved of CPU cycles, failing to execute `accept()` to dequeue established connections.

#### 1.5.3 Diagnosing `ESTABLISHED` Send-Q Backlog
* In the `ESTAB` trace: `Recv-Q: 0`, `Send-Q: 146000`.
* **Mechanical Analysis:** The application thread wrote 146,000 bytes into the TCP socket send buffer via `write()`. The bytes have not been acknowledged by the remote database (`10.0.2.80:5432`).
* **Root Cause:** Either the network link between the hosts is saturated/dropping packets (forcing TCP congestion window collapse and exponential backoff), or the remote database host's receive window is full (`ZeroWindow`), preventing transmission.

---

### 1.6 Virtual Filesystem (`/proc`) Deep Forensics

All CLI diagnostic tools (`top`, `ps`, `vmstat`, `iostat`, `sar`, `ss`) are user-space wrappers around the Linux kernel's virtual `/proc` and `/sys` filesystems. In locked-down container environments where administrative binaries are stripped, an elite SRE performs direct `/proc` forensic interrogation:

#### 1.6.1 `/proc/stat` (CPU Tick Accounting)
The `/proc/stat` file records cumulative CPU ticks (jiffies, typically $1/100$th of a second on `CONFIG_HZ=100` kernels) since boot:
```
cpu  4705 456 2890 286230 510 120 450 0 0 0
cpu0 1180 110  720  71550 130  30 110 0 0 0
```
Fields: `user`, `nice`, `system`, `idle`, `iowait`, `irq`, `softirq`, `steal`, `guest`, `guest_nice`.
* Utilization between time $t_1$ and $t_2$ is computed as:

$$\Delta 	ext{Active} = \Delta 	ext{user} + \Delta 	ext{nice} + \Delta 	ext{system} + \Delta 	ext{irq} + \Delta 	ext{softirq} + \Delta 	ext{steal}$$

$$\Delta 	ext{Total} = \Delta 	ext{Active} + \Delta 	ext{idle} + \Delta 	ext{iowait}$$

$$\% 	ext{CPU Utilization} = rac{\Delta 	ext{Active}}{\Delta 	ext{Total}} 	imes 100$$

#### 1.6.2 `/proc/diskstats` (Block Layer Telemetry)
Contains 14 fields per device: major, minor, name, reads completed, reads merged, sectors read, ms reading, writes completed, writes merged, sectors written, ms writing, I/Os currently in progress, ms doing I/Os, weighted ms doing I/Os.
* Real-time `await` is derived directly:

$$	ext{await} = rac{\Delta 	ext{ms\_reading} + \Delta 	ext{ms\_writing}}{\Delta 	ext{reads\_completed} + \Delta 	ext{writes\_completed}}$$

#### 1.6.3 `/proc/<pid>/smaps` & `smaps_rollup`: Real Memory Usage
While `/proc/<pid>/statm` provides Resident Set Size (RSS), RSS overcounts memory because it includes shared libraries mapped across hundreds of child processes.
* **Proportional Set Size (PSS):** Divides shared library pages by the number of processes sharing them. PSS is the true metric of a process's physical memory footprint.
* **Unique Set Size (USS):** Memory strictly private to the process. Terminating the process reclaims exactly USS bytes immediately.

---

### 1.7 The Observer Effect: Minimizing `strace` Overhead in Production

The `strace` utility is a double-edged sword. Under production incident conditions, naive use of `strace` can turn a 5% latency degradation into total system collapse.

```
[ TRACED PROCESS (App) ]                     [ LINUX KERNEL ]                    [ TRACER PROCESS (strace) ]
          │                                         │                                         │
          ├── App executes syscall (e.g., read())   │                                         │
          │────────────────────────────────────────►│                                         │
          │   (Syscall Intercept Trap)              │                                         │
          │   App enters TASK_TRACED (Halted)       │                                         │
          │   Context Switch 1                      │─── Wake up tracer ─────────────────────►│
          │                                         │                                         │ Reads tracee registers
          │                                         │◄── PTRACE_SYSCALL resume ───────────────│
          │   Context Switch 2                      │                                         │
          │◄── App resumes to execute read() ───────│                                         │
          │                                         │                                         │
          │   read() returns to kernel              │                                         │
          │   App enters TASK_TRACED (Halted again) │                                         │
          │   Context Switch 3                      │─── Wake up tracer ─────────────────────►│
          │                                         │                                         │ Prints syscall return
          │                                         │◄── PTRACE_SYSCALL resume ───────────────│
          │   Context Switch 4                      │                                         │
          │◄── App resumes in user-space ───────────│                                         │
```

#### 1.7.1 The Mathematical Penalty of `ptrace`
For every single system call intercepted:
1. The kernel halts the target application thread via `PTRACE_SYSCALL`.
2. The kernel executes **four thread context switches** (App $	o$ strace $	o$ App $	o$ strace $	o$ App) instead of zero.
3. System call latency inflates from **$50	ext{ ns}$ to $25	ext{ \mu s} - 50	ext{ \mu s}$**—a **$100	imes - 1000	imes$ slowdown**.
4. In an application servicing 50,000 requests/sec with 10 syscalls per request (500,000 syscalls/sec), `strace` forces **2,000,000 context switches per second**, instantly locking CPU cores in run-queue starvation and crashing the application.

#### 1.7.2 Safe Production Tracing Protocol
* **Never** run unbounded `strace -p <pid>`.
* **Summary Counting Mode:** Use `strace -c -p <pid>`: aggregates syscall counts and execution times in kernel space, outputting a single summary on exit without per-event context switch floods.
* **Filter Syscall Classes:** Restrict capture to target families: `strace -e trace=network -T -p <pid>`.
* **Duration Limiting:** Enforce strict execution timeouts: `timeout 2 strace -c -p <pid>`.
* **Prefer Modern eBPF:** Modern production diagnostics replace `strace` with eBPF tools (`perf trace`, `syscount-bpf`, `bpftrace`), which execute in-kernel filter predicates with zero tracee preemption and sub-microsecond overhead.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 Little's Law in Socket Buffering & Queue Capacity Sizing

Little's Law is the foundational theorem of queuing theory, applicable to any stable queueing system:

$$L = \lambda W$$

Where:
* $L$: Average number of items in the queue (e.g., pending connections in `Recv-Q`, or queued packets in ring buffers).
* $\lambda$: Average arrival rate of requests (requests per second).
* $W$: Average wait time spent by an item in the system (queuing latency).

```
[ INCOMING TRAFFIC: λ ] ──► [ ACCEPT QUEUE: L items ] ──► [ WORKER THREADS: Service Rate μ ]
                                     │
                                     ▼ Queuing Wait Time: W = L / λ
```

#### Sizing Network Buffers via Bandwidth-Delay Product (BDP)
To maximize throughput without incurring bufferbloat, socket buffer memory must match the **Bandwidth-Delay Product (BDP)** of the network link:

$$	ext{BDP} = C 	imes 	ext{RTT}$$

Where $C$ is the link capacity (bits/sec) and $	ext{RTT}$ is the Round-Trip Time (seconds).
* **Example Calculation (10 Gbps Cross-Datacenter Link, $40	ext{ ms}$ RTT):**

$$C = 10 	imes 10^9 	ext{ bits/s} = 1.25 	imes 10^9 	ext{ bytes/s}$$

$$	ext{RTT} = 0.040 	ext{ s}$$

$$	ext{BDP} = 1.25 	imes 10^9 	imes 0.040 = 50,000,000 	ext{ bytes} pprox 47.68 	ext{ MiB}$$

* **Kernel Tuning Invariant:** To saturate this 10 Gbps link, the TCP maximum receive window (`net.ipv4.tcp_rmem` 3rd parameter) must be configured to at least $50	ext{ MiB}$. If capped at the default $4	ext{ MiB}$, throughput will plateau at:

$$	ext{Throughput}_{	ext{max}} = rac{	ext{Window Size}}{	ext{RTT}} = rac{4 	imes 1024 	imes 1024 	imes 8 	ext{ bits}}{0.040 	ext{ s}} pprox 838.8 	ext{ Mbps}$$

Less than $8.4\%$ of available line capacity!

---

### 2.2 Storage Queue Wait Time & Saturation Curvature ($M/M/1$ and $M/G/1$)

The response time of a block storage device or server thread pool follows the Pollaczek-Khinchine formula for $M/G/1$ queues. For a simplified $M/M/1$ queue with arrival rate $\lambda$, service rate $\mu$, service time $S = 1/\mu$, and utilization $U = \lambda / \mu$:

$$R = rac{S}{1 - U} = S + W$$

$$W = S rac{U}{1 - U}$$

Where $R$ is total response time (`await` in `iostat`), $S$ is physical device service time, and $W$ is queue wait time.

#### The Exponential Latency Blowup Table
As utilization $U$ approaches 1.0, the multiplication factor $1 / (1 - U)$ exhibits severe non-linear escalation:

| Utilization ($U$) | Queue Wait Time ($W$) | Total Response Time ($R$) | Latency Multiplication Factor |
| :---: | :---: | :---: | :---: |
| **0%** | $0.0 \cdot S$ | $1.0 \cdot S$ | **$1.0	imes$ (Baseline)** |
| **50%** | $1.0 \cdot S$ | $2.0 \cdot S$ | **$2.0	imes$** |
| **75%** | $3.0 \cdot S$ | $4.0 \cdot S$ | **$4.0	imes$** |
| **80%** | $4.0 \cdot S$ | $5.0 \cdot S$ | **$5.0	imes$** |
| **90%** | $9.0 \cdot S$ | $10.0 \cdot S$ | **$10.0	imes$** |
| **95%** | $19.0 \cdot S$ | $20.0 \cdot S$ | **$20.0	imes$** |
| **99%** | $99.0 \cdot S$ | $100.0 \cdot S$ | **$100.0	imes$** |

```
Latency Factor (R / S)
  100x |                                                    *
       |                                                    *
   20x |                                            *
   10x |                                    *
    5x |                            *
    2x |              *
    1x |  *     *
       +-------------------------------------------------------
         0%    20%   40%   60%     80%     90%     95%     99%
                         Resource Utilization (U)
```

**Architectural Takeaway:** This curve proves why a disk or CPU operating at 95% utilization suffers a **$20	imes$ latency penalty**. A disk with a baseline service time $S = 0.5	ext{ ms}$ explodes to `await = 10.0 ms`. SRE service level objectives (SLOs) must enforce autoscaling and admission control at **$\le 70-75\%$ utilization** to prevent entering the steep asymptotic curvature.

---

### 2.3 Softirq Saturation & Amdahl's Law in Multi-Queue NIC Processing

Processing a packet requires CPU time in hardirq ($t_{	ext{hardirq}}$) and softirq ($t_{	ext{softirq}}$):

$$t_{	ext{pkt}} = t_{	ext{hardirq}} + t_{	ext{softirq}}$$

On a modern CPU core running at $3.0	ext{ GHz}$, parsing an Ethernet frame, IP header, TCP state machine, and sk_buff allocation requires approximately $t_{	ext{pkt}} pprox 1.2	ext{ \mu s}$.
* The maximum packet processing capacity of a single CPU core is:

$$N_{	ext{max}} = rac{1}{t_{	ext{pkt}}} = rac{1}{1.2 	imes 10^{-6} 	ext{ s}} pprox 833,333 	ext{ packets/second (PPS)}$$

* On a 10 Gbps link receiving minimum-sized 64-byte packets (Line rate: $14.88 	ext{ Million PPS}$), a single core can process only:

$$rac{833,333}{14,880,000} pprox 5.6\% 	ext{ of line rate}$$

The remaining $94.4\%$ of packets are dropped in the NIC ring buffer.

#### Amdahl's Law Speedup with Multi-Queue RSS
Distributing packet interrupts across $k$ CPU cores via Receive Side Scaling (RSS) yields an effective speedup $S(k)$:

$$S(k) = rac{1}{(1 - f) + rac{f}{k}}$$

Where $f$ is the fraction of network processing that is parallelizable across cores. Because TCP flows are isolated by their 4-tuple hash (src IP, src port, dst IP, dst port), $f pprox 0.98$. With $k = 16$ cores:

$$S(16) = rac{1}{(1 - 0.98) + rac{0.98}{16}} = rac{1}{0.02 + 0.06125} pprox 12.3	imes 	ext{ Throughput Scaling}$$

---

### 2.4 Page-Fault Latency Penalty & Effective Memory Access Time (EMAT)

The cost of a memory page access is dictated by whether the page is resident in physical RAM or requires a page fault:

$$	ext{EMAT} = (1 - p) \cdot t_{	ext{RAM}} + p \cdot t_{	ext{fault}}$$

Where:
* $t_{	ext{RAM}} pprox 80	ext{ ns}$ ($0.08	ext{ \mu s}$): Direct DDR4/DDR5 DRAM access.
* $t_{	ext{minor\_fault}} pprox 1.5	ext{ \mu s}$: Minor page fault (page allocated from clean free list, zeroed on demand, page table updated; zero disk I/O).
* $t_{	ext{major\_fault\_NVMe}} pprox 25	ext{ \mu s}$ ($25,000	ext{ ns}$): Major page fault reading missing page from NVMe SSD ($312	imes$ slower than RAM).
* $t_{	ext{major\_fault\_HDD}} pprox 8,000	ext{ \mu s}$ ($8,000,000	ext{ ns}$): Major page fault reading missing page from mechanical disk ($100,000	imes$ slower than RAM).

```
Access Latency Penalty Scale (Logarithmic)
 10^7 ns ────────────────────────────────────────────────── Mechanical Disk Major Fault (8,000,000 ns)
 10^5 ns ───────────────────────────── NVMe SSD Major Fault (25,000 ns)
 10^3 ns ───────── Minor Page Fault (1,500 ns)
 10^1 ns ── Physical DRAM (80 ns)
```

#### The Page Thrashing Collapse Threshold
Suppose an application experiences a major page fault probability $p = 0.0001$ ($1$ fault per $10,000$ memory accesses) on an NVMe storage backend:

$$	ext{EMAT} = (1 - 10^{-4}) 	imes 80	ext{ ns} + 10^{-4} 	imes 25,000	ext{ ns} pprox 79.99	ext{ ns} + 2.5	ext{ ns} = 82.5	ext{ ns} \quad (+3.1\% 	ext{ overhead})$$

If memory pressure causes page-cache thrashing such that $p$ increases to $0.01$ ($1\%$ of memory accesses trigger a major page fault):

$$	ext{EMAT} = (0.99) 	imes 80	ext{ ns} + 0.01 	imes 25,000	ext{ ns} pprox 79.2	ext{ ns} + 250	ext{ ns} = 329.2	ext{ ns} \quad (4.1	imes 	ext{ SLOWDOWN})$$

If $p$ reaches $0.10$ ($10\%$ page fault rate during severe swapping):

$$	ext{EMAT} = (0.90) 	imes 80	ext{ ns} + 0.10 	imes 25,000	ext{ ns} pprox 72	ext{ ns} + 2,500	ext{ ns} = 2,572	ext{ ns} \quad (32.1	imes 	ext{ SLOWDOWN})$$

The CPU executes at less than $3\%$ of its baseline throughput, spending $97\%$ of its clock cycles stalled waiting on memory controller MMU page table traversals.

---

## 3. 🗺️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

### 3.1 Blueprint 1: 5-Minute Production Incident Triage Decision Tree

```
========================================================================================================================
                          REAL-TIME 5-MINUTE PRODUCTION INCIDENT TRIAGE DECISION TREE
========================================================================================================================

                                  [ P0/P1 LATENCY ALERT OR HTTP 5xx SPIKE DETECTED ]
                                                          │
                                                          ▼
                                          STEP 1: RUN `vmstat 1 5`
                                                          │
                     ┌────────────────────────────────────┼────────────────────────────────────┐
                     ▼                                    ▼                                    ▼
           [ r > num_cores ]                    [ b > 0 & wa > 15% ]                  [ si > 0 OR so > 0 ]
         CPU SCHEDULER SATURATION              STORAGE I/O BOTTLENECK                MEMORY THRASHING / SWAP
                     │                                    │                                    │
                     ▼                                    ▼                                    ▼
           STEP 2A: `mpstat -P ALL 1`            STEP 2B: `iostat -xz 1`               STEP 2C: `free -h` &
                     │                                    │                        cat /proc/meminfo
         ┌───────────┴───────────┐                        │                                    │
         ▼                       ▼                        ▼                                    ▼
   [%soft on Core0 > 80%]  [%usr / %sys high]      [await > 30ms & %util > 85%]        [MemAvailable < 5%]
   Single-Core NIC IRQ     Multi-threaded CPU      Storage Controller Saturation       kswapd0 direct reclaim
   Pinning / No RPS        Hog / Spin Lock                │                            OOM Killer Imminent
         │                       │                        ▼                                    │
         ▼                       ▼                 STEP 3B: `iotop -oP`                        ▼
   STEP 3A: `ethtool -S`   STEP 3A: `pidstat 1 -u` or `pidstat -d 1`                   STEP 3C: `ps aux --sort=-%mem`
   & check rx_dropped      Identify PID &          Identify offending writeback        Identify leaky process
                           profile with `perf`     processes (fsync storms)            or adjust oom_score_adj
                     │
                     │
                     └────────────────────────────────────┬────────────────────────────────────┐
                                                          │                                    │
                                                          ▼                                    ▼
                                          STEP 1D: RUN `ss -tulpn` & `ss -ntp`       STEP 1E: `dmesg -T | tail -n 50`
                                                          │                          Check kernel hardware errors,
                                ┌─────────────────────────┴────────────────────────┐ TCP syn flood, PCIe faults
                                ▼                                                  ▼
                     [ LISTEN: Recv-Q > 0 ]                            [ ESTAB: Send-Q > 64KB ]
               ACCEPT QUEUE SATURATION                               EGRESS NETWORK CONGESTION
                                │                                                  │
                                ▼                                                  ▼
               STEP 2D: Compare Recv-Q to Send-Q                      STEP 2E: `ip -s link` & `ethtool -S`
               (Send-Q is max somaxconn backlog)                      Check interface tx_errors, drops,
                                │                                     or remote peer advertised ZeroWindow
                                ▼
               Recv-Q >= Send-Q? ──► [ YES: Connections Dropped ]
                                │
                                ▼
               Root Cause: User-space process worker thread pool
               deadlocked, hung on DB, or starved of CPU.
               Mitigation: Thread dump (`gstack`), restart worker,
               elevate `net.core.somaxconn`.
========================================================================================================================
```

---

### 3.2 Blueprint 2: Linux Kernel Packet Flow: NIC Ring Buffers to User Space

```
========================================================================================================================
               LINUX KERNEL PACKET INGRESS PIPELINE: NIC RING BUFFER TO USER-SPACE RECV()
========================================================================================================================

  [ WIRE / FIBER ]
         │ 10GbE / 100GbE Optical Pulse
         ▼
  [ ETHERNET NIC (Hardware) ]
         │ DMA transfer of packet payload into host RAM
         ▼
  [ RX RING BUFFER (Circular Descriptor Queue in Host RAM) ]
         │ If Ring Buffer is FULL: Hardware DROPS packet (Increments rx_dropped / rx_fifo_errors)
         ▼
  [ HARDWARE INTERRUPT (Hardirq) ]
         │ NIC asserts PCIe MSI-X interrupt line to CPU Core
         ▼
  [ KERNEL HARDIRQ HANDLER ]
         │ 1. Disables NIC interrupt for this queue
         │ 2. Schedules NAPI (New API) poll loop via NET_RX_SOFTIRQ
         │ 3. Returns immediately (microsecond fast-path)
         ▼
  [ SOFTWARE INTERRUPT (ksoftirqd/N running NET_RX_SOFTIRQ) ]
         │ NAPI Poll Loop (budgeted up to net.core.netdev_budget = 300 packets per loop)
         │ Allocates sk_buff (Socket Buffer Metadata)
         │ Hands packet to netif_receive_skb()
         ▼
  [ NETWORK PROTOCOL STACK ]
         │──► Netfilter Ingress / iptables / eBPF XDP / TC
         │──► IP Layer: Routing lookup, checksum verification, defragmentation
         └──► TCP Layer: tcp_v4_rcv(), sequence check, ACK generation, window updates
                     │
                     ▼ (Check Socket State)
         ┌───────────┴───────────────────────────────────────────┐
         ▼ (If Packet is SYN to LISTEN port)                     ▼ (If Packet is DATA for ESTABLISHED port)
  [ SYN QUEUE / ACCEPT QUEUE ]                            [ TCP SOCKET RECEIVE BUFFER (sk_rcvbuf) ]
  - 3-Way Handshake completes                             - Enqueued in sk_receive_queue
  - Socket moves to complete Accept Queue                 - Recv-Q metric in `ss -nt` increments
  - Recv-Q in `ss -tl` increments                         - Bounded by /proc/sys/net/ipv4/tcp_rmem
         │                                                       │
         ▼ (Application calls accept())                          ▼ (Application calls read() / recvmsg())
  [ USER SPACE: Worker Thread ]                           [ USER SPACE: Application Memory Buffer ]
========================================================================================================================
```

---

### 3.3 Blueprint 3: TCP Socket Queue Buffer State Dynamics

```
========================================================================================================================
                 TCP SOCKET QUEUE ARCHITECTURE: LISTEN STATE vs ESTABLISHED STATE
========================================================================================================================

  ----------------------------------------------------------------------------------------------------------------------
  CASE A: SOCKET IN LISTEN STATE (`ss -tln`)
  ----------------------------------------------------------------------------------------------------------------------

                      Incoming SYN Packet ──► [ SYN QUEUE (Incomplete Handshake) ]
                                                            │
                                                            ▼ (Client sends final ACK)
                                            [ COMPLETE ACCEPT QUEUE ]
                                            ├── [ Sock Descriptor 1 ] ── State: ESTABLISHED
                                            ├── [ Sock Descriptor 2 ] ── State: ESTABLISHED
                                            ├── [ Sock Descriptor 3 ] ── State: ESTABLISHED
                                            └── [ Sock Descriptor N ]
                                                            │
                                                            ├── `ss -tln` Recv-Q = Count of Sockets in Accept Queue (N)
                                                            └── `ss -tln` Send-Q = Backlog Limit (somaxconn ceiling)
                                                            │
                                                            ▼ User Space calls accept(listen_fd)
                                            [ User Space Process Worker Thread ]

  ----------------------------------------------------------------------------------------------------------------------
  CASE B: SOCKET IN ESTABLISHED STATE (`ss -tn`)
  ----------------------------------------------------------------------------------------------------------------------

                                                TCP DATA INGRESS
                                                       │
                                                       ▼
  [ TCP RECEIVE BUFFER (`sk_rcvbuf`) ]                 │
  ├── [ Unread Payload Bytes (Recv-Q) ] ◄──────────────┘
  │   - Application has not called read()
  │   - Bounded by net.ipv4.tcp_rmem max
  └── [ Space Available in Buffer ] ──► Advertised to Remote Peer as TCP Window Size
                                               │
                                               ▼ User Space calls read() / recv()
                                 [ Application Heap Buffer ]

                                                TCP DATA EGRESS
                                                       │ User Space calls write() / send()
                                                       ▼
  [ TCP TRANSMIT BUFFER (`sk_sndbuf`) ]
  ├── [ Unacknowledged Payload Bytes (Send-Q) ] ──► Transmitted onto Wire
  │   - Waiting for remote TCP ACK
  │   - If remote TCP window is 0, packets stall here
  └── [ Unsent Payload Bytes ]
========================================================================================================================
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

The companion production lab implements a high-performance Linux diagnostics engine and synthetic incident simulator adhering strictly to the Brendan Gregg USE Method.

```cpp
/**
 * ============================================================================
 * DAY 51 COMPANION LAB: LINUX CLI DIAGNOSTICS & REAL-TIME INCIDENT TRIAGE ENGINE
 * ============================================================================
 * Course: Silicon-to-AI Systems Engineering Curriculum
 * Pillar: 08 (Linux Systems Programming, Observability & Container Internals)
 * Standard: Modern C++20 (clang++ -std=c++20 -O3 -pthread -Wall -Wextra)
 *
 * Description:
 *   A production-grade, zero-dependency Linux systems diagnostics engine and
 *   synthetic incident simulator implementing the Brendan Gregg USE Method
 *   (Utilization, Saturation, Errors). The engine parses kernel telemetry
 *   from the /proc virtual filesystem (/proc/stat, /proc/meminfo, /proc/diskstats,
 *   /proc/net/dev, /proc/net/tcp, /proc/loadavg), correlates cross-subsystem
 *   saturation vectors, and produces automated P0/P1/P2 root-cause incident
 *   triage reports with deterministic remediation playbooks.
 *
 * Capabilities:
 *   1. CPU Subsystem Analysis: Run-queue saturation (r > nproc), context switch
 *      rates, D-state I/O blocking (b > 0), steal time, and per-core softirq
 *      imbalances (detecting single-core NIC IRQ pin bottlenecks).
 *   2. Memory Subsystem Analysis: True available RAM vs page cache, dirty page
 *      writeback backlogs, slab reclaimable memory, and swap paging pressure.
 *   3. Storage Subsystem Analysis: Device utilization (%util), queue depth
 *      (avgqu-sz), response latency (await, r_await, w_await), and IOPS/bandwidth.
 *   4. Network & Socket Analysis: Socket backlog accumulation (Recv-Q in LISTEN
 *      vs ESTABLISHED states), Send-Q egress buffer bottlenecks, interface drops.
 *   5. Automated Incident Classification: Evaluates multi-vector failure modes
 *      into P0_CRITICAL, P1_DEGRADED, P2_ELEVATED, and HEALTHY states.
 *   6. Cross-Platform Synthetic Mock Engine: Built-in virtual /proc generator
 *      allowing deterministic incident simulation and verification on both
 *      native Linux kernels and non-Linux test environments (macOS/Darwin).
 * ============================================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <thread>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <filesystem>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace fs = std::filesystem;

namespace LinuxDiagnostics {

// ============================================================================
// ANSI Color Codes for Terminal Output Formatting
// ============================================================================
namespace Color {
    inline constexpr const char* RESET       = "\033[0m";
    inline constexpr const char* BOLD        = "\033[1m";
    inline constexpr const char* RED         = "\033[31m";
    inline constexpr const char* GREEN       = "\033[32m";
    inline constexpr const char* YELLOW      = "\033[33m";
    inline constexpr const char* BLUE        = "\033[34m";
    inline constexpr const char* MAGENTA     = "\033[35m";
    inline constexpr const char* CYAN        = "\033[36m";
    inline constexpr const char* BOLD_RED    = "\033[1;31m";
    inline constexpr const char* BOLD_GREEN  = "\033[1;32m";
    inline constexpr const char* BOLD_YELLOW = "\033[1;33m";
    inline constexpr const char* BOLD_CYAN   = "\033[1;36m";
    inline constexpr const char* BG_RED      = "\033[41;37;1m";
    inline constexpr const char* BG_YELLOW   = "\033[43;30;1m";
}

// ============================================================================
// Domain Enums and Core Telemetry Structs
// ============================================================================

enum class SubsystemStatus {
    HEALTHY,
    WARNING,
    CRITICAL
};

enum class IncidentSeverity {
    HEALTHY,
    P2_ELEVATED,
    P1_DEGRADED,
    P0_CRITICAL
};

inline std::string severityToString(IncidentSeverity sev) {
    switch (sev) {
        case IncidentSeverity::HEALTHY:     return "HEALTHY (NOMINAL)";
        case IncidentSeverity::P2_ELEVATED: return "P2 - ELEVATED SATURATION";
        case IncidentSeverity::P1_DEGRADED: return "P1 - SERVICE DEGRADATION";
        case IncidentSeverity::P0_CRITICAL: return "P0 - CRITICAL OUTAGE";
    }
    return "UNKNOWN";
}

inline std::string statusToString(SubsystemStatus status) {
    switch (status) {
        case SubsystemStatus::HEALTHY:  return "[ HEALTHY ]";
        case SubsystemStatus::WARNING:  return "[ WARNING ]";
        case SubsystemStatus::CRITICAL: return "[ CRITICAL]";
    }
    return "[ UNKNOWN ]";
}

// ----------------------------------------------------------------------------
// CPU Raw Tick Snapshot & Derived Metrics
// ----------------------------------------------------------------------------
struct CpuTicks {
    std::string cpu_name;
    uint64_t user{0};
    uint64_t nice{0};
    uint64_t system{0};
    uint64_t idle{0};
    uint64_t iowait{0};
    uint64_t irq{0};
    uint64_t softirq{0};
    uint64_t steal{0};
    uint64_t guest{0};
    uint64_t guest_nice{0};

    [[nodiscard]] uint64_t getIdleTicks() const noexcept {
        return idle + iowait;
    }

    [[nodiscard]] uint64_t getActiveTicks() const noexcept {
        return user + nice + system + irq + softirq + steal;
    }

    [[nodiscard]] uint64_t getTotalTicks() const noexcept {
        return getIdleTicks() + getActiveTicks();
    }
};

struct CpuSubsystemMetrics {
    double total_utilization_pct{0.0};
    double user_pct{0.0};
    double system_pct{0.0};
    double iowait_pct{0.0};
    double softirq_pct{0.0};
    double steal_pct{0.0};

    uint32_t procs_running{0};   // r: runnable queue length
    uint32_t procs_blocked{0};   // b: uninterruptible D-state tasks
    uint32_t num_cores{1};

    double load_1m{0.0};
    double load_5m{0.0};
    double load_15m{0.0};

    std::vector<double> per_core_softirq_pct;
    std::vector<double> per_core_total_util;

    // Derived flags
    bool run_queue_saturated{false}; // r > num_cores
    bool softirq_imbalance{false};   // One core saturated with softirq
    uint32_t imbalanced_core_id{0};
    bool d_state_hang{false};         // b > 0 with elevated iowait or low CPU
};

// ----------------------------------------------------------------------------
// Memory Subsystem Telemetry
// ----------------------------------------------------------------------------
struct MemorySubsystemMetrics {
    uint64_t total_kb{0};
    uint64_t free_kb{0};
    uint64_t available_kb{0};
    uint64_t buffers_kb{0};
    uint64_t cached_kb{0};
    uint64_t active_file_kb{0};
    uint64_t inactive_file_kb{0};
    uint64_t active_anon_kb{0};
    uint64_t inactive_anon_kb{0};
    uint64_t dirty_kb{0};
    uint64_t writeback_kb{0};
    uint64_t slab_reclaimable_kb{0};
    uint64_t slab_unreclaim_kb{0};
    uint64_t swap_total_kb{0};
    uint64_t swap_free_kb{0};

    // Derived fields
    double available_pct{100.0};
    double dirty_pct{0.0};
    double swap_used_pct{0.0};
    bool page_cache_depleted{false};
    bool direct_reclaim_risk{false};
};

// ----------------------------------------------------------------------------
// Storage / Disk I/O Subsystem Telemetry
// ----------------------------------------------------------------------------
struct DiskDeviceMetrics {
    std::string device_name;
    double read_iops{0.0};
    double write_iops{0.0};
    double read_mb_s{0.0};
    double write_mb_s{0.0};
    double await_ms{0.0};       // Average total time per I/O (service + queue)
    double r_await_ms{0.0};     // Read wait ms
    double w_await_ms{0.0};     // Write wait ms
    double avg_queue_size{0.0}; // avgqu-sz
    double util_pct{0.0};       // %util (disk saturation)
};

struct DiskSubsystemMetrics {
    std::vector<DiskDeviceMetrics> devices;
    double max_device_util_pct{0.0};
    double max_device_await_ms{0.0};
    std::string bottleneck_device;
    bool disk_saturated{false}; // %util > 85% or await > 30ms
};

// ----------------------------------------------------------------------------
// Network & Socket Subsystem Telemetry
// ----------------------------------------------------------------------------
struct NetInterfaceMetrics {
    std::string interface_name;
    double rx_mbps{0.0};
    double tx_mbps{0.0};
    double rx_pps{0.0};
    double tx_pps{0.0};
    uint64_t rx_drops{0};
    uint64_t tx_drops{0};
    uint64_t rx_errors{0};
    uint64_t tx_errors{0};
};

struct SocketQueueMetrics {
    std::string protocol;       // "tcp" or "tcp6"
    std::string local_address;
    uint16_t local_port{0};
    std::string remote_address;
    uint16_t remote_port{0};
    std::string state;          // "LISTEN", "ESTABLISHED", etc.
    uint32_t recv_q{0};         // Unaccepted conns in LISTEN, unread bytes in ESTAB
    uint32_t send_q{0};         // Max backlog in LISTEN, unacked bytes in ESTAB
    bool backlog_overflow{false};
};

struct NetworkSubsystemMetrics {
    std::vector<NetInterfaceMetrics> interfaces;
    std::vector<SocketQueueMetrics> critical_sockets;
    uint64_t total_rx_drops{0};
    uint64_t total_tx_drops{0};
    bool listen_backlog_saturated{false};
    bool send_buffer_congested{false};
    uint16_t saturated_port{0};
};

// ----------------------------------------------------------------------------
// Unified System Incident Report
// ----------------------------------------------------------------------------
struct IncidentReport {
    IncidentSeverity severity{IncidentSeverity::HEALTHY};
    std::string timestamp;
    std::string root_cause_title;
    std::string root_cause_details;
    std::vector<std::string> contributing_factors;

    SubsystemStatus cpu_status{SubsystemStatus::HEALTHY};
    SubsystemStatus memory_status{SubsystemStatus::HEALTHY};
    SubsystemStatus disk_status{SubsystemStatus::HEALTHY};
    SubsystemStatus network_status{SubsystemStatus::HEALTHY};

    CpuSubsystemMetrics cpu;
    MemorySubsystemMetrics memory;
    DiskSubsystemMetrics disk;
    NetworkSubsystemMetrics network;

    std::vector<std::string> immediate_mitigations;
    std::vector<std::string> forensic_cli_commands;
};

// ============================================================================
// Parser Infrastructure for Virtual /proc Filesystem
// ============================================================================

class ProcParser {
public:
    explicit ProcParser(std::string proc_root = "/proc")
        : proc_root_(std::move(proc_root)) {}

    void setProcRoot(const std::string& path) {
        proc_root_ = path;
    }

    [[nodiscard]] const std::string& getProcRoot() const noexcept {
        return proc_root_;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/stat
    // ------------------------------------------------------------------------
    [[nodiscard]] std::vector<CpuTicks> parseStat(uint32_t& out_running, uint32_t& out_blocked) const {
        std::vector<CpuTicks> result;
        const std::string path = proc_root_ + "/stat";
        std::ifstream file(path);
        if (!file.is_open()) {
            return result;
        }

        std::string line;
        while (std::getline(file, line)) {
            if (line.rfind("cpu", 0) == 0) {
                std::istringstream ss(line);
                CpuTicks ticks;
                ss >> ticks.cpu_name >> ticks.user >> ticks.nice >> ticks.system
                   >> ticks.idle >> ticks.iowait >> ticks.irq >> ticks.softirq
                   >> ticks.steal >> ticks.guest >> ticks.guest_nice;
                result.push_back(ticks);
            } else if (line.rfind("procs_running", 0) == 0) {
                std::istringstream ss(line);
                std::string key;
                ss >> key >> out_running;
            } else if (line.rfind("procs_blocked", 0) == 0) {
                std::istringstream ss(line);
                std::string key;
                ss >> key >> out_blocked;
            }
        }
        return result;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/loadavg
    // ------------------------------------------------------------------------
    void parseLoadavg(double& l1, double& l5, double& l15) const {
        const std::string path = proc_root_ + "/loadavg";
        std::ifstream file(path);
        if (!file.is_open()) {
            l1 = l5 = l15 = 0.0;
            return;
        }
        file >> l1 >> l5 >> l15;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/meminfo
    // ------------------------------------------------------------------------
    [[nodiscard]] MemorySubsystemMetrics parseMeminfo() const {
        MemorySubsystemMetrics metrics;
        const std::string path = proc_root_ + "/meminfo";
        std::ifstream file(path);
        if (!file.is_open()) {
            return metrics;
        }

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream ss(line);
            std::string key;
            uint64_t val = 0;
            std::string unit;
            ss >> key >> val >> unit;

            if (key == "MemTotal:") metrics.total_kb = val;
            else if (key == "MemFree:") metrics.free_kb = val;
            else if (key == "MemAvailable:") metrics.available_kb = val;
            else if (key == "Buffers:") metrics.buffers_kb = val;
            else if (key == "Cached:") metrics.cached_kb = val;
            else if (key == "Active(file):") metrics.active_file_kb = val;
            else if (key == "Inactive(file):") metrics.inactive_file_kb = val;
            else if (key == "Active(anon):") metrics.active_anon_kb = val;
            else if (key == "Inactive(anon):") metrics.inactive_anon_kb = val;
            else if (key == "Dirty:") metrics.dirty_kb = val;
            else if (key == "Writeback:") metrics.writeback_kb = val;
            else if (key == "SReclaimable:") metrics.slab_reclaimable_kb = val;
            else if (key == "SUnreclaim:") metrics.slab_unreclaim_kb = val;
            else if (key == "SwapTotal:") metrics.swap_total_kb = val;
            else if (key == "SwapFree:") metrics.swap_free_kb = val;
        }

        if (metrics.total_kb > 0) {
            metrics.available_pct = (static_cast<double>(metrics.available_kb) / static_cast<double>(metrics.total_kb)) * 100.0;
            metrics.dirty_pct = (static_cast<double>(metrics.dirty_kb) / static_cast<double>(metrics.total_kb)) * 100.0;
        }
        if (metrics.swap_total_kb > 0) {
            uint64_t swap_used = metrics.swap_total_kb - metrics.swap_free_kb;
            metrics.swap_used_pct = (static_cast<double>(swap_used) / static_cast<double>(metrics.swap_total_kb)) * 100.0;
        }

        metrics.page_cache_depleted = (metrics.available_pct < 10.0) && (metrics.active_file_kb + metrics.inactive_file_kb < metrics.total_kb * 0.05);
        metrics.direct_reclaim_risk = (metrics.available_pct < 5.0) || (metrics.dirty_pct > 20.0);

        return metrics;
    }

    // ------------------------------------------------------------------------
    // Raw disk stats snapshot
    // ------------------------------------------------------------------------
    struct RawDiskStats {
        std::string dev_name;
        uint64_t reads_completed{0};
        uint64_t reads_merged{0};
        uint64_t sectors_read{0};
        uint64_t ms_reading{0};
        uint64_t writes_completed{0};
        uint64_t writes_merged{0};
        uint64_t sectors_written{0};
        uint64_t ms_writing{0};
        uint64_t ios_in_progress{0};
        uint64_t ms_doing_io{0};
        uint64_t weighted_ms_doing_io{0};
    };

    [[nodiscard]] std::map<std::string, RawDiskStats> parseDiskstats() const {
        std::map<std::string, RawDiskStats> result;
        const std::string path = proc_root_ + "/diskstats";
        std::ifstream file(path);
        if (!file.is_open()) {
            return result;
        }

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream ss(line);
            uint32_t major = 0, minor = 0;
            RawDiskStats stats;
            if (ss >> major >> minor >> stats.dev_name
                   >> stats.reads_completed >> stats.reads_merged
                   >> stats.sectors_read >> stats.ms_reading
                   >> stats.writes_completed >> stats.writes_merged
                   >> stats.sectors_written >> stats.ms_writing
                   >> stats.ios_in_progress >> stats.ms_doing_io
                   >> stats.weighted_ms_doing_io) {
                // Filter out non-disk partitions or loop devices if needed
                if (stats.dev_name.rfind("loop", 0) != 0 && stats.dev_name.rfind("ram", 0) != 0) {
                    result[stats.dev_name] = stats;
                }
            }
        }
        return result;
    }

    // ------------------------------------------------------------------------
    // Raw network dev snapshot
    // ------------------------------------------------------------------------
    struct RawNetDev {
        std::string interface_name;
        uint64_t rx_bytes{0};
        uint64_t rx_packets{0};
        uint64_t rx_errs{0};
        uint64_t rx_drop{0};
        uint64_t tx_bytes{0};
        uint64_t tx_packets{0};
        uint64_t tx_errs{0};
        uint64_t tx_drop{0};
    };

    [[nodiscard]] std::map<std::string, RawNetDev> parseNetDev() const {
        std::map<std::string, RawNetDev> result;
        const std::string path = proc_root_ + "/net/dev";
        std::ifstream file(path);
        if (!file.is_open()) {
            return result;
        }

        std::string line;
        // Skip 2 header lines
        std::getline(file, line);
        std::getline(file, line);

        while (std::getline(file, line)) {
            auto colon_pos = line.find(':');
            if (colon_pos == std::string::npos) continue;

            std::string iface = line.substr(0, colon_pos);
            // Trim whitespace
            iface.erase(0, iface.find_first_not_of(" \t"));
            iface.erase(iface.find_last_not_of(" \t") + 1);

            std::istringstream ss(line.substr(colon_pos + 1));
            RawNetDev dev;
            dev.interface_name = iface;
            uint64_t fifo, frame, compressed, multicast, colls, carrier;

            ss >> dev.rx_bytes >> dev.rx_packets >> dev.rx_errs >> dev.rx_drop
               >> fifo >> frame >> compressed >> multicast
               >> dev.tx_bytes >> dev.tx_packets >> dev.tx_errs >> dev.tx_drop
               >> colls >> carrier >> compressed;

            result[iface] = dev;
        }
        return result;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/net/tcp & /proc/net/tcp6
    // ------------------------------------------------------------------------
    [[nodiscard]] std::vector<SocketQueueMetrics> parseNetTcp(bool parse_ipv6 = false) const {
        std::vector<SocketQueueMetrics> sockets;
        const std::string path = proc_root_ + (parse_ipv6 ? "/net/tcp6" : "/net/tcp");
        std::ifstream file(path);
        if (!file.is_open()) {
            return sockets;
        }

        std::string line;
        std::getline(file, line); // Header

        while (std::getline(file, line)) {
            std::istringstream ss(line);
            std::string sl_str;
            std::string local_addr_hex, rem_addr_hex;
            std::string state_hex;
            std::string tx_rx_queue_hex;

            if (ss >> sl_str >> local_addr_hex >> rem_addr_hex >> state_hex >> tx_rx_queue_hex) {
                SocketQueueMetrics sm;
                sm.protocol = parse_ipv6 ? "tcp6" : "tcp";

                try {
                    // Parse local address and port
                    auto colon = local_addr_hex.find(':');
                    if (colon != std::string::npos) {
                        sm.local_address = decodeHexIp(local_addr_hex.substr(0, colon), parse_ipv6);
                        sm.local_port = static_cast<uint16_t>(std::stoul(local_addr_hex.substr(colon + 1), nullptr, 16));
                    }

                    colon = rem_addr_hex.find(':');
                    if (colon != std::string::npos) {
                        sm.remote_address = decodeHexIp(rem_addr_hex.substr(0, colon), parse_ipv6);
                        sm.remote_port = static_cast<uint16_t>(std::stoul(rem_addr_hex.substr(colon + 1), nullptr, 16));
                    }

                    // Decode state (0A is LISTEN, 01 is ESTABLISHED)
                    int state_val = std::stoi(state_hex, nullptr, 16);
                    sm.state = tcpStateToString(state_val);

                    // Decode tx_queue:rx_queue
                    colon = tx_rx_queue_hex.find(':');
                    if (colon != std::string::npos) {
                        sm.send_q = static_cast<uint32_t>(std::stoul(tx_rx_queue_hex.substr(0, colon), nullptr, 16));
                        sm.recv_q = static_cast<uint32_t>(std::stoul(tx_rx_queue_hex.substr(colon + 1), nullptr, 16));
                    }

                    // In LISTEN state, if recv_q > 0 or near send_q backlog, flag saturation
                    if (sm.state == "LISTEN" && sm.recv_q > 0) {
                        sm.backlog_overflow = true;
                    } else if (sm.state == "ESTABLISHED" && (sm.recv_q > 65535 || sm.send_q > 65535)) {
                        sm.backlog_overflow = true;
                    }

                    sockets.push_back(sm);
                } catch (const std::exception&) {
                    // Skip malformed entries safely
                    continue;
                }
            }
        }
        return sockets;
    }

private:
    std::string proc_root_;

    static std::string decodeHexIp(const std::string& hex, bool is_v6) {
        if (!is_v6 && hex.length() == 8) {
            uint32_t ip = static_cast<uint32_t>(std::stoul(hex, nullptr, 16));
            // Network byte order to dotted quad
            uint8_t b1 = ip & 0xFF;
            uint8_t b2 = (ip >> 8) & 0xFF;
            uint8_t b3 = (ip >> 16) & 0xFF;
            uint8_t b4 = (ip >> 24) & 0xFF;
            return std::to_string(b1) + "." + std::to_string(b2) + "." +
                   std::to_string(b3) + "." + std::to_string(b4);
        }
        if (is_v6) return "[IPv6]";
        return "0.0.0.0";
    }

    static std::string tcpStateToString(int state) {
        switch (state) {
            case 0x01: return "ESTABLISHED";
            case 0x02: return "SYN_SENT";
            case 0x03: return "SYN_RECV";
            case 0x04: return "FIN_WAIT1";
            case 0x05: return "FIN_WAIT2";
            case 0x06: return "TIME_WAIT";
            case 0x07: return "CLOSE";
            case 0x08: return "CLOSE_WAIT";
            case 0x09: return "LAST_ACK";
            case 0x0A: return "LISTEN";
            case 0x0B: return "CLOSING";
            default:   return "UNKNOWN";
        }
    }
};

// ============================================================================
// Synthetic Procfs Generator & Incident Scenario Simulator
// ============================================================================
// Generates realistic virtual /proc structures on disk for testing and verification
// in non-Linux environments or CI/CD without needing Linux root privileges.
// ============================================================================

class SyntheticIncidentSimulator {
public:
    enum class Scenario {
        NOMINAL_HEALTHY,
        CPU_SATURATION_RUNQUEUE_STARVATION,
        SOFTIRQ_SINGLE_CORE_IMBALANCE,
        MEMORY_PRESSURE_PAGE_CACHE_THRASH,
        SOCKET_LISTEN_BACKLOG_OVERFLOW,
        DISK_IO_FSYNC_STALL
    };

    explicit SyntheticIncidentSimulator(std::string sandbox_dir = "/tmp/mock_proc_day51")
        : sandbox_dir_(std::move(sandbox_dir)) {
        fs::create_directories(sandbox_dir_ + "/net");
    }

    ~SyntheticIncidentSimulator() {
        std::error_code ec;
        fs::remove_all(sandbox_dir_, ec);
    }

    [[nodiscard]] const std::string& getSandboxPath() const noexcept {
        return sandbox_dir_;
    }

    void generateScenario(Scenario scen) {
        switch (scen) {
            case Scenario::NOMINAL_HEALTHY:
                writeNominal();
                break;
            case Scenario::CPU_SATURATION_RUNQUEUE_STARVATION:
                writeCpuSaturation();
                break;
            case Scenario::SOFTIRQ_SINGLE_CORE_IMBALANCE:
                writeSoftirqImbalance();
                break;
            case Scenario::MEMORY_PRESSURE_PAGE_CACHE_THRASH:
                writeMemoryPressure();
                break;
            case Scenario::SOCKET_LISTEN_BACKLOG_OVERFLOW:
                writeSocketBacklogOverflow();
                break;
            case Scenario::DISK_IO_FSYNC_STALL:
                writeDiskIoStall();
                break;
        }
    }

private:
    std::string sandbox_dir_;

    void writeFile(const std::string& rel_path, const std::string& content) const {
        std::ofstream out(sandbox_dir_ + "/" + rel_path);
        out << content;
    }

    // 1. Nominal / Healthy Baseline
    void writeNominal() const {
        writeFile("stat",
            "cpu  250000 1200 80000 7500000 1500 500 2000 0 0 0\n"
            "cpu0 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu1 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu2 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu3 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "procs_running 2\n"
            "procs_blocked 0\n");

        writeFile("loadavg", "0.45 0.52 0.48 2/450 12890\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:        12000000 kB\n"
            "MemAvailable:   24500000 kB\n"
            "Buffers:          450000 kB\n"
            "Cached:         12050000 kB\n"
            "Active(file):    6000000 kB\n"
            "Inactive(file):  6050000 kB\n"
            "Active(anon):    4000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:             12000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1200000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            "   8       0 sda 50000 1200 400000 125000 45000 3000 360000 90000 0 45000 215000\n"
            " 259       0 nvme0n1 120000 0 1200000 60000 95000 0 950000 47500 0 25000 107500\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "    lo: 1200000    5000    0    0    0     0          0         0  1200000    5000    0    0    0     0       0          0\n"
            "  eth0: 950000000  650000    0    0    0     0          0         0 880000000  580000    0    0    0     0       0          0\n");

        // Normal TCP listen socket (recv_q = 0)
        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n"
            "   1: 0100007F:1F90 0100007F:A123 01 00000000:00000000 00:00000000 00000000  1000        0 54322 1 0000000000000000 100 0 0 10 0\n");
    }

    // 2. Scenario: CPU Saturation & Run-queue Starvation
    void writeCpuSaturation() const {
        writeFile("stat",
            "cpu  7800000 1200 1900000 100000 2000 500 2000 0 0 0\n"
            "cpu0 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "cpu1 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "cpu2 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "cpu3 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "procs_running 38\n"
            "procs_blocked 1\n");

        writeFile("loadavg", "36.85 24.12 12.05 38/490 28412\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:         4000000 kB\n"
            "MemAvailable:   18000000 kB\n"
            "Buffers:          200000 kB\n"
            "Cached:         14000000 kB\n"
            "Active(file):    7000000 kB\n"
            "Inactive(file):  7000000 kB\n"
            "Active(anon):    8000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:             45000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1000000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            " 259       0 nvme0n1 20000 0 200000 10000 15000 0 150000 7500 0 5000 17500\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 150000000  100000    0    0    0     0          0         0 140000000   95000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n");
    }

    // 3. Scenario: Softirq Imbalance (Single-Core NIC Pinning)
    void writeSoftirqImbalance() const {
        // CPU 0 has massive softirq (e.g. 78% of its time in softirq), while CPU 1-3 are idle
        writeFile("stat",
            "cpu  250000 1200  80000 5500000  1500 500 1950000 0 0 0\n"
            "cpu0  25000  300  20000  200000   400 125 1850000 0 0 0\n"
            "cpu1  75000  300  20000 1750000   400 125   30000 0 0 0\n"
            "cpu2  75000  300  20000 1775000   400 125   35000 0 0 0\n"
            "cpu3  75000  300  20000 1775000   400 125   35000 0 0 0\n"
            "procs_running 3\n"
            "procs_blocked 0\n");

        writeFile("loadavg", "2.10 1.85 1.20 3/450 18991\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:        15000000 kB\n"
            "MemAvailable:   26000000 kB\n"
            "Buffers:          300000 kB\n"
            "Cached:         11000000 kB\n"
            "Active(file):    5000000 kB\n"
            "Inactive(file):  6000000 kB\n"
            "Active(anon):    3000000 kB\n"
            "Inactive(anon):   500000 kB\n"
            "Dirty:             10000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1000000 kB\n"
            "SUnreclaim:       200000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            " 259       0 nvme0n1 10000 0 100000 5000 8000 0 80000 4000 0 2000 9000\n");

        // High packet arrival and RX drops on eth0 due to ring buffer overrun
        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 9500000000 18500000    0 85400    0     0          0         0 8500000000 17000000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:0050 00000000:0000 0A 00000000:00000000 00:00000000 00000000     0        0 12345 1 0000000000000000 100 0 0 10 0\n");
    }

    // 4. Scenario: Memory Pressure & Page Cache Thrashing
    void writeMemoryPressure() const {
        writeFile("stat",
            "cpu  1800000 1200 1200000 4000000 850000 500 2000 0 0 0\n"
            "cpu0  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "cpu1  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "cpu2  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "cpu3  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "procs_running 4\n"
            "procs_blocked 12\n"); // Blocked in direct reclaim / paging

        writeFile("loadavg", "14.50 9.20 4.10 4/512 30129\n");

        // Available memory is down to 2%, dirty pages high, file cache collapsed
        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:          450000 kB\n"
            "MemAvailable:     850000 kB\n"
            "Buffers:           15000 kB\n"
            "Cached:           350000 kB\n"
            "Active(file):     100000 kB\n"
            "Inactive(file):   250000 kB\n"
            "Active(anon):   28500000 kB\n"
            "Inactive(anon):  1500000 kB\n"
            "Dirty:           7500000 kB\n"
            "Writeback:       1200000 kB\n"
            "SReclaimable:      50000 kB\n"
            "SUnreclaim:       400000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:         800000 kB\n"); // 90% swap used

        writeFile("diskstats",
            " 259       0 nvme0n1 45000 0 450000 180000 95000 0 950000 450000 15 85000 630000\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 200000000  150000    0    0    0     0          0         0 180000000  140000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n");
    }

    // 5. Scenario: Socket Listen Backlog Overflow (Recv-Q saturated in LISTEN)
    void writeSocketBacklogOverflow() const {
        writeFile("stat",
            "cpu  250000 1200 80000 7500000 1500 500 2000 0 0 0\n"
            "cpu0 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu1 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu2 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu3 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "procs_running 1\n"
            "procs_blocked 0\n");

        writeFile("loadavg", "0.95 1.10 1.05 1/450 14201\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:        10000000 kB\n"
            "MemAvailable:   22000000 kB\n"
            "Buffers:          400000 kB\n"
            "Cached:         11000000 kB\n"
            "Active(file):    5500000 kB\n"
            "Inactive(file):  5500000 kB\n"
            "Active(anon):    5000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:             15000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1100000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            " 259       0 nvme0n1 15000 0 150000 7500 10000 0 100000 5000 0 3000 12500\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 950000000  650000    0    0    0     0          0         0 880000000  580000    0    0    0     0       0          0\n");

        // Notice: Port 8080 (0x1F90) in LISTEN state (0A) has rx_queue = 0x0400 = 1024 connections waiting to be accept()ed!
        // send_q is 0x0400 (backlog ceiling).
        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000400:00000400 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n"
            "   1: 00000000:0016 00000000:0000 0A 00000080:00000000 00:00000000 00000000     0        0 12345 1 0000000000000000 100 0 0 10 0\n");
    }

    // 6. Scenario: Disk I/O Bottleneck / Fsync Storm
    void writeDiskIoStall() const {
        writeFile("stat",
            "cpu   500000 1200  300000 3500000 4500000 500 2000 0 0 0\n"
            "cpu0  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "cpu1  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "cpu2  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "cpu3  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "procs_running 2\n"
            "procs_blocked 18\n"); // 18 tasks waiting in D-state

        writeFile("loadavg", "19.80 14.50 7.20 2/480 32190\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:         4000000 kB\n"
            "MemAvailable:   15000000 kB\n"
            "Buffers:          250000 kB\n"
            "Cached:         12000000 kB\n"
            "Active(file):    6000000 kB\n"
            "Inactive(file):  6000000 kB\n"
            "Active(anon):    8000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:           3500000 kB\n"
            "Writeback:       1500000 kB\n"
            "SReclaimable:    1000000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        // Disk nvme0n1: 15000 writes completed, 1,250,000 ms writing -> await ~ 83.3 ms!
        // ios_in_progress = 32, ms_doing_io = 98000 (saturated)
        writeFile("diskstats",
            " 259       0 nvme0n1 2000 0 20000 15000 15000 0 150000 1250000 32 98500 1265000\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 450000000  300000    0    0    0     0          0         0 400000000  280000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n");
    }
};

// ============================================================================
// Core USE Method Triage Engine
// ============================================================================

class USEDiagnosticsEngine {
public:
    explicit USEDiagnosticsEngine(ProcParser parser)
        : parser_(std::move(parser)) {}

    // Computes differential metrics between two samples or evaluates static telemetry snapshot
    IncidentReport analyzeSnapshot() {
        IncidentReport rep;
        auto now = std::chrono::system_clock::now();
        std::time_t now_c = std::chrono::system_clock::to_time_t(now);
        std::stringstream time_ss;
        time_ss << std::put_time(std::gmtime(&now_c), "%Y-%m-%dT%H:%M:%SZ");
        rep.timestamp = time_ss.str();

        // 1. Analyze CPU Subsystem
        uint32_t r = 0, b = 0;
        auto ticks_vec = parser_.parseStat(r, b);
        parser_.parseLoadavg(rep.cpu.load_1m, rep.cpu.load_5m, rep.cpu.load_15m);
        rep.cpu.procs_running = r;
        rep.cpu.procs_blocked = b;

        if (!ticks_vec.empty()) {
            const auto& total_cpu = ticks_vec[0];
            uint64_t total = total_cpu.getTotalTicks();
            if (total > 0) {
                rep.cpu.total_utilization_pct = (static_cast<double>(total_cpu.getActiveTicks()) / static_cast<double>(total)) * 100.0;
                rep.cpu.user_pct = (static_cast<double>(total_cpu.user + total_cpu.nice) / static_cast<double>(total)) * 100.0;
                rep.cpu.system_pct = (static_cast<double>(total_cpu.system) / static_cast<double>(total)) * 100.0;
                rep.cpu.iowait_pct = (static_cast<double>(total_cpu.iowait) / static_cast<double>(total)) * 100.0;
                rep.cpu.softirq_pct = (static_cast<double>(total_cpu.softirq) / static_cast<double>(total)) * 100.0;
                rep.cpu.steal_pct = (static_cast<double>(total_cpu.steal) / static_cast<double>(total)) * 100.0;
            }

            rep.cpu.num_cores = static_cast<uint32_t>(ticks_vec.size() > 1 ? ticks_vec.size() - 1 : 1);

            // Per-core softirq & util analysis
            rep.cpu.per_core_softirq_pct.resize(rep.cpu.num_cores, 0.0);
            rep.cpu.per_core_total_util.resize(rep.cpu.num_cores, 0.0);

            for (size_t i = 1; i < ticks_vec.size(); ++i) {
                uint64_t core_tot = ticks_vec[i].getTotalTicks();
                if (core_tot > 0) {
                    double sirq = (static_cast<double>(ticks_vec[i].softirq) / static_cast<double>(core_tot)) * 100.0;
                    double util = (static_cast<double>(ticks_vec[i].getActiveTicks()) / static_cast<double>(core_tot)) * 100.0;
                    rep.cpu.per_core_softirq_pct[i - 1] = sirq;
                    rep.cpu.per_core_total_util[i - 1] = util;

                    if (sirq > 40.0) {
                        rep.cpu.softirq_imbalance = true;
                        rep.cpu.imbalanced_core_id = static_cast<uint32_t>(i - 1);
                    }
                }
            }

            // Runnable queue saturation check
            if (rep.cpu.procs_running > rep.cpu.num_cores * 2) {
                rep.cpu.run_queue_saturated = true;
            }

            // D-state hang check: blocked tasks without high active CPU utilization
            if (rep.cpu.procs_blocked >= 5 && rep.cpu.iowait_pct > 15.0) {
                rep.cpu.d_state_hang = true;
            }
        }

        // 2. Analyze Memory Subsystem
        rep.memory = parser_.parseMeminfo();

        // 3. Analyze Disk Subsystem
        auto disk_raw = parser_.parseDiskstats();
        for (const auto& [dev_name, raw] : disk_raw) {
            DiskDeviceMetrics ddm;
            ddm.device_name = dev_name;
            uint64_t total_ios = raw.reads_completed + raw.writes_completed;
            uint64_t total_time_ms = raw.ms_reading + raw.ms_writing;

            if (total_ios > 0) {
                ddm.await_ms = static_cast<double>(total_time_ms) / static_cast<double>(total_ios);
            }
            if (raw.reads_completed > 0) {
                ddm.r_await_ms = static_cast<double>(raw.ms_reading) / static_cast<double>(raw.reads_completed);
            }
            if (raw.writes_completed > 0) {
                ddm.w_await_ms = static_cast<double>(raw.ms_writing) / static_cast<double>(raw.writes_completed);
            }

            // sectors are 512 bytes
            ddm.read_mb_s = (static_cast<double>(raw.sectors_read) * 512.0) / (1024.0 * 1024.0 * 10.0);
            ddm.write_mb_s = (static_cast<double>(raw.sectors_written) * 512.0) / (1024.0 * 1024.0 * 10.0);
            ddm.avg_queue_size = static_cast<double>(raw.ios_in_progress);

            // Normalized utilization heuristic based on active ms vs elapsed window
            if (raw.ms_doing_io > 0) {
                ddm.util_pct = std::min(100.0, (static_cast<double>(raw.ms_doing_io) / 1000.0));
            }

            if (ddm.util_pct > rep.disk.max_device_util_pct) {
                rep.disk.max_device_util_pct = ddm.util_pct;
                rep.disk.bottleneck_device = ddm.device_name;
            }
            if (ddm.await_ms > rep.disk.max_device_await_ms) {
                rep.disk.max_device_await_ms = ddm.await_ms;
            }

            rep.disk.devices.push_back(ddm);
        }

        if (rep.disk.max_device_await_ms > 30.0 || rep.disk.max_device_util_pct > 85.0) {
            rep.disk.disk_saturated = true;
        }

        // 4. Analyze Network & Socket Subsystems
        auto net_raw = parser_.parseNetDev();
        for (const auto& [iface, raw] : net_raw) {
            NetInterfaceMetrics nim;
            nim.interface_name = iface;
            nim.rx_drops = raw.rx_drop;
            nim.tx_drops = raw.tx_drop;
            nim.rx_errors = raw.rx_errs;
            nim.tx_errors = raw.tx_errs;
            rep.network.total_rx_drops += raw.rx_drop;
            rep.network.total_tx_drops += raw.tx_drop;
            rep.network.interfaces.push_back(nim);
        }

        auto sockets = parser_.parseNetTcp(false);
        for (const auto& sock : sockets) {
            if (sock.state == "LISTEN" && sock.recv_q > 0) {
                rep.network.listen_backlog_saturated = true;
                rep.network.saturated_port = sock.local_port;
                rep.network.critical_sockets.push_back(sock);
            } else if (sock.backlog_overflow) {
                rep.network.critical_sockets.push_back(sock);
            }
        }

        // 5. Evaluate Subsystem Status & Correlate Root Cause
        correlateIncident(rep);

        return rep;
    }

private:
    ProcParser parser_;

    void correlateIncident(IncidentReport& rep) const {
        // --- Subsystem Status Evaluation ---

        // CPU Status
        if (rep.cpu.softirq_imbalance || rep.cpu.run_queue_saturated || rep.cpu.d_state_hang) {
            rep.cpu_status = SubsystemStatus::CRITICAL;
        } else if (rep.cpu.total_utilization_pct > 80.0 || rep.cpu.procs_running > rep.cpu.num_cores) {
            rep.cpu_status = SubsystemStatus::WARNING;
        } else {
            rep.cpu_status = SubsystemStatus::HEALTHY;
        }

        // Memory Status
        if (rep.memory.available_pct < 5.0 || rep.memory.swap_used_pct > 80.0 || rep.memory.direct_reclaim_risk) {
            rep.memory_status = SubsystemStatus::CRITICAL;
        } else if (rep.memory.available_pct < 15.0 || rep.memory.dirty_pct > 15.0) {
            rep.memory_status = SubsystemStatus::WARNING;
        } else {
            rep.memory_status = SubsystemStatus::HEALTHY;
        }

        // Disk Status
        if (rep.disk.disk_saturated || rep.disk.max_device_await_ms > 50.0) {
            rep.disk_status = SubsystemStatus::CRITICAL;
        } else if (rep.disk.max_device_await_ms > 20.0 || rep.disk.max_device_util_pct > 70.0) {
            rep.disk_status = SubsystemStatus::WARNING;
        } else {
            rep.disk_status = SubsystemStatus::HEALTHY;
        }

        // Network Status
        if (rep.network.listen_backlog_saturated || rep.network.total_rx_drops > 1000) {
            rep.network_status = SubsystemStatus::CRITICAL;
        } else if (rep.network.total_rx_drops > 0) {
            rep.network_status = SubsystemStatus::WARNING;
        } else {
            rep.network_status = SubsystemStatus::HEALTHY;
        }

        // --- Cross-Subsystem Root Cause Correlation & Severity Assignment ---

        // Pattern 1: Socket Listen Backlog Overflow (Thread Pool Starvation / Accept Starvation)
        if (rep.network.listen_backlog_saturated) {
            rep.severity = IncidentSeverity::P0_CRITICAL;
            rep.root_cause_title = "Application Listen Backlog Exhaustion (Recv-Q Overflow)";
            rep.root_cause_details = "Service listening on port " + std::to_string(rep.network.saturated_port) +
                                    " has an accumulated Recv-Q in LISTEN state. Incoming TCP connections completed the 3-way handshake "
                                    "in kernel SYN queue but the application worker threads are blocked or deadlocked and failing to call accept().";
            rep.contributing_factors.push_back("Kernel SYN backlog completed connections not dequeued by user space.");
            rep.contributing_factors.push_back("Incoming client connections will be silently dropped or reset (ECONNREFUSED / ETIMEDOUT).");

            rep.immediate_mitigations.push_back("Inspect process thread dumps with `gstack <pid>` or `jstack <pid>` to detect thread pool deadlock.");
            rep.immediate_mitigations.push_back("Increase TCP listen backlog parameter in application `listen(fd, backlog)` up to `net.core.somaxconn`.");
            rep.immediate_mitigations.push_back("Dynamically elevate `sysctl -w net.core.somaxconn=4096 net.ipv4.tcp_max_syn_backlog=8192`.");

            rep.forensic_cli_commands.push_back("ss -tulpn state listening '( sport = :" + std::to_string(rep.network.saturated_port) + " )'");
            rep.forensic_cli_commands.push_back("netstat -s | grep -i listen");
            rep.forensic_cli_commands.push_back("pidstat -t -p <pid> 1");
            return;
        }

        // Pattern 2: Softirq Single-Core Pinning & Packet Loss
        if (rep.cpu.softirq_imbalance) {
            rep.severity = IncidentSeverity::P1_DEGRADED;
            rep.root_cause_title = "Single-Core Softirq Starvation (NIC IRQ Affinity Imbalance)";
            rep.root_cause_details = "CPU Core " + std::to_string(rep.cpu.imbalanced_core_id) +
                                    " is saturated with NET_RX_SOFTIRQ (" +
                                    std::to_string(static_cast<int>(rep.cpu.per_core_softirq_pct[rep.cpu.imbalanced_core_id])) +
                                    "%), causing ring-buffer drops while other cores remain idle.";
            rep.contributing_factors.push_back("Single hardware queue or RPS/RFS disabled for high-throughput NIC.");
            rep.contributing_factors.push_back("Driver interrupts pinned to single CPU core via /proc/irq/*/smp_affinity.");

            rep.immediate_mitigations.push_back("Enable Receive Packet Steering (RPS): `echo f > /sys/class/net/eth0/queues/rx-0/rps_cpus`.");
            rep.immediate_mitigations.push_back("Verify irqbalance service: `systemctl restart irqbalance`.");
            rep.immediate_mitigations.push_back("Distribute multi-queue interrupts: `ethtool -L eth0 combined <num_cores>`.");

            rep.forensic_cli_commands.push_back("mpstat -P ALL 1");
            rep.forensic_cli_commands.push_back("cat /proc/interrupts | grep -E 'CPU|eth|nvme'");
            rep.forensic_cli_commands.push_back("ethtool -S eth0 | grep -E 'drop|miss'");
            return;
        }

        // Pattern 3: Disk I/O Saturation & Fsync Stall
        if (rep.disk.disk_saturated && rep.cpu.d_state_hang) {
            rep.severity = IncidentSeverity::P0_CRITICAL;
            rep.root_cause_title = "Storage I/O Subsystem Saturation & Uninterruptible D-State Hang";
            rep.root_cause_details = "Device '" + rep.disk.bottleneck_device + "' average wait latency (await) reached " +
                                    std::to_string(static_cast<int>(rep.disk.max_device_await_ms)) +
                                    " ms. " + std::to_string(rep.cpu.procs_blocked) +
                                    " processes are trapped in TASK_UNINTERRUPTIBLE (D-state) waiting for storage write completion.";
            rep.contributing_factors.push_back("High dirty page flush or excessive synchronous fsync() storm.");
            rep.contributing_factors.push_back("Block layer request queue exhaustion or hardware storage controller saturation.");

            rep.immediate_mitigations.push_back("Identify offending processes with `iotop -oP` or `pidstat -d 1`.");
            rep.immediate_mitigations.push_back("Tune dirty page background ratios: `sysctl -w vm.dirty_background_ratio=5 vm.dirty_ratio=10`.");
            rep.immediate_mitigations.push_back("Throttling writeback bursts using cgroups v2 `io.max` or `ionice`.");

            rep.forensic_cli_commands.push_back("iostat -xz 1");
            rep.forensic_cli_commands.push_back("iotop -botqqq --iter=3");
            rep.forensic_cli_commands.push_back("cat /proc/sys/vm/dirty_ratio /proc/sys/vm/dirty_background_ratio");
            return;
        }

        // Pattern 4: Memory Exhaustion & Direct Reclaim / Page Cache Collapse
        if (rep.memory_status == SubsystemStatus::CRITICAL) {
            rep.severity = IncidentSeverity::P0_CRITICAL;
            rep.root_cause_title = "Memory Exhaustion & Synchronous Direct Reclaim Thrashing";
            rep.root_cause_details = "Available memory has collapsed to " +
                                    std::to_string(static_cast<int>(rep.memory.available_pct)) +
                                    "% of Total RAM. The kernel kswapd0 is unable to reclaim sufficient clean file cache, forcing application threads into direct memory reclaim.";
            rep.contributing_factors.push_back("Anonymous memory growth displacing VFS page cache.");
            rep.contributing_factors.push_back("Swap space exhaustion (" + std::to_string(static_cast<int>(rep.memory.swap_used_pct)) + "% used), risking kernel OOM-killer invocation.");

            rep.immediate_mitigations.push_back("Locate top memory consumer: `ps aux --sort=-%mem | head -n 10`.");
            rep.immediate_mitigations.push_back("Verify OOM score adjustments: `cat /proc/<pid>/oom_score`.");
            rep.immediate_mitigations.push_back("Gracefully terminate non-critical worker processes or expand cgroup memory limit.");

            rep.forensic_cli_commands.push_back("free -h");
            rep.forensic_cli_commands.push_back("vmstat -S M 1 5");
            rep.forensic_cli_commands.push_back("cat /proc/meminfo | grep -E 'MemAvailable|Active|Inactive|Dirty'");
            return;
        }

        // Pattern 5: CPU Run-queue Saturation & CFS Preemption Starvation
        if (rep.cpu.run_queue_saturated) {
            rep.severity = IncidentSeverity::P1_DEGRADED;
            rep.root_cause_title = "CPU Scheduler Run-Queue Saturation (CFS Preemption Starvation)";
            rep.root_cause_details = "Kernel runnable task count (r = " + std::to_string(rep.cpu.procs_running) +
                                    ") exceeds physical core capacity (" + std::to_string(rep.cpu.num_cores) +
                                    " cores) by > " + std::to_string(rep.cpu.procs_running / std::max(1u, rep.cpu.num_cores)) +
                                    "x. Threads spend critical time stalled waiting on the CFS run-queue.";
            rep.contributing_factors.push_back("Unbounded thread creation or CPU spinning in hot loops.");
            rep.contributing_factors.push_back("Elevated 1-minute load average (" + std::to_string(rep.cpu.load_1m) + ").");

            rep.immediate_mitigations.push_back("Identify CPU hogging threads: `top -H -b -n 1 | head -n 20`.");
            rep.immediate_mitigations.push_back("Throttle thread pools or constrain CPU quota in container spec.");
            rep.immediate_mitigations.push_back("Set thread core affinity with `taskset -cp <cores> <pid>`.");

            rep.forensic_cli_commands.push_back("vmstat 1 5");
            rep.forensic_cli_commands.push_back("pidstat 1 -u -w");
            rep.forensic_cli_commands.push_back("perf top -F 99");
            return;
        }

        // Default: Nominal / Healthy
        rep.severity = IncidentSeverity::HEALTHY;
        rep.root_cause_title = "Subsystems Operating Within Normal Parameters";
        rep.root_cause_details = "All primary OS resources (CPU, Memory, Disk, Network) exhibit healthy utilization, zero saturation, and zero error rates.";
        rep.contributing_factors.push_back("No actionable resource constraints detected.");
        rep.immediate_mitigations.push_back("Continue continuous baseline metric collection.");
        rep.forensic_cli_commands.push_back("sar -u 1 5; sar -r 1 5; sar -b 1 5");
    }
};

// ============================================================================
// Incident Report Renderer & Formatter
// ============================================================================

class ReportRenderer {
public:
    static void renderToConsole(const IncidentReport& rep) {
        std::cout << "\n" << Color::BOLD << Color::CYAN;
        std::cout << "================================================================================\n";
        std::cout << "       LINUX SRE REAL-TIME INCIDENT TRIAGE & DIAGNOSTIC ROOT-CAUSE REPORT       \n";
        std::cout << "================================================================================\n";
        std::cout << Color::RESET;

        // Incident Banner
        std::string sev_color = Color::BOLD_GREEN;
        std::string sev_bg = "";
        if (rep.severity == IncidentSeverity::P0_CRITICAL) {
            sev_color = Color::BOLD_RED;
            sev_bg = Color::BG_RED;
        } else if (rep.severity == IncidentSeverity::P1_DEGRADED) {
            sev_color = Color::BOLD_YELLOW;
            sev_bg = Color::BG_YELLOW;
        } else if (rep.severity == IncidentSeverity::P2_ELEVATED) {
            sev_color = Color::BOLD_CYAN;
        }

        std::cout << " Timestamp: " << Color::BOLD << rep.timestamp << Color::RESET << "\n";
        std::cout << " Severity:  " << sev_bg << " " << severityToString(rep.severity) << " " << Color::RESET << "\n";
        std::cout << " Incident:  " << sev_color << rep.root_cause_title << Color::RESET << "\n\n";

        // Subsystem USE Status Grid
        std::cout << Color::BOLD << "[ SUBSYSTEM USE STATUS MATRIX ]" << Color::RESET << "\n";
        std::cout << " +-------------------+----------------+----------------------------------------+\n";
        std::cout << " | Subsystem         | Status         | Key USE Invariants                     |\n";
        std::cout << " +-------------------+----------------+----------------------------------------+\n";

        printStatusRow("CPU Subsystem", rep.cpu_status,
            "Util: " + to_str_fixed(rep.cpu.total_utilization_pct, 1) + "% | Run-Q (r): " +
            std::to_string(rep.cpu.procs_running) + " | Blocked (b): " + std::to_string(rep.cpu.procs_blocked));

        printStatusRow("Memory Subsystem", rep.memory_status,
            "Avail: " + to_str_fixed(rep.memory.available_pct, 1) + "% | Dirty: " +
            to_str_fixed(rep.memory.dirty_pct, 1) + "% | Swap: " + to_str_fixed(rep.memory.swap_used_pct, 1) + "%");

        printStatusRow("Storage / Disk", rep.disk_status,
            "Max %util: " + to_str_fixed(rep.disk.max_device_util_pct, 1) + "% | Max await: " +
            to_str_fixed(rep.disk.max_device_await_ms, 1) + "ms (" + rep.disk.bottleneck_device + ")");

        printStatusRow("Network & Sockets", rep.network_status,
            "Drops: " + std::to_string(rep.network.total_rx_drops) + " | Backlog Sat: " +
            (rep.network.listen_backlog_saturated ? "YES (Port " + std::to_string(rep.network.saturated_port) + ")" : "NO"));

        std::cout << " +-------------------+----------------+----------------------------------------+\n\n";

        // Deep-Dive Diagnostic Narrative
        std::cout << Color::BOLD << "[ DIAGNOSTIC ROOT-CAUSE ANALYSIS ]" << Color::RESET << "\n";
        std::cout << " " << rep.root_cause_details << "\n\n";

        if (!rep.contributing_factors.empty()) {
            std::cout << Color::BOLD << " Contributing Factors:" << Color::RESET << "\n";
            for (const auto& factor : rep.contributing_factors) {
                std::cout << "   - " << factor << "\n";
            }
            std::cout << "\n";
        }

        // Actionable Mitigation Playbook
        std::cout << Color::BOLD << Color::BOLD_YELLOW << "[ IMMEDIATE MITIGATION PLAYBOOK ]" << Color::RESET << "\n";
        for (size_t i = 0; i < rep.immediate_mitigations.size(); ++i) {
            std::cout << "   " << (i + 1) << ". " << rep.immediate_mitigations[i] << "\n";
        }
        std::cout << "\n";

        // Forensic CLI Commands
        std::cout << Color::BOLD << Color::BOLD_CYAN << "[ RECOMMENDED FORENSIC CLI COMMANDS ]" << Color::RESET << "\n";
        for (const auto& cmd : rep.forensic_cli_commands) {
            std::cout << "   $ " << Color::GREEN << cmd << Color::RESET << "\n";
        }
        std::cout << "\n" << Color::BOLD << Color::CYAN;
        std::cout << "--------------------------------------------------------------------------------\n" << Color::RESET;
    }

private:
    static void printStatusRow(const std::string& name, SubsystemStatus status, const std::string& details) {
        std::string status_str = statusToString(status);
        std::string col = Color::GREEN;
        if (status == SubsystemStatus::CRITICAL) col = Color::BOLD_RED;
        else if (status == SubsystemStatus::WARNING) col = Color::BOLD_YELLOW;

        std::cout << " | " << std::left << std::setw(17) << name
                  << " | " << col << std::setw(14) << status_str << Color::RESET
                  << " | " << std::left << std::setw(38) << details << " |\n";
    }

    static std::string to_str_fixed(double val, int precision) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(precision) << val;
        return ss.str();
    }
};

// ============================================================================
// Hands-On Crucible Verification & Test Suite
// ============================================================================

class DiagnosticsCrucibleRunner {
public:
    static bool runFullVerificationSuite() {
        std::cout << Color::BOLD << "\n====================================================================\n";
        std::cout << "  STARTING DAY 51 LINUX DIAGNOSTICS TRIAGE SUITE VERIFICATION\n";
        std::cout << "====================================================================\n" << Color::RESET;

        SyntheticIncidentSimulator sim("/tmp/day51_test_proc");

        // Scenario 1: CPU Saturation
        std::cout << "\n[TEST 1] Verifying Scenario: CPU Saturation & Run-queue Starvation...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::CPU_SATURATION_RUNQUEUE_STARVATION);
        USEDiagnosticsEngine engine1(ProcParser(sim.getSandboxPath()));
        auto rep1 = engine1.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep1);
        if (rep1.severity != IncidentSeverity::P1_DEGRADED || !rep1.cpu.run_queue_saturated) {
            std::cerr << Color::BOLD_RED << "FAILED: CPU Saturation not correctly flagged.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: CPU Saturation correctly identified.\n" << Color::RESET;

        // Scenario 2: Softirq Imbalance
        std::cout << "\n[TEST 2] Verifying Scenario: Single-Core Softirq Pinning...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::SOFTIRQ_SINGLE_CORE_IMBALANCE);
        USEDiagnosticsEngine engine2(ProcParser(sim.getSandboxPath()));
        auto rep2 = engine2.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep2);
        if (rep2.severity != IncidentSeverity::P1_DEGRADED || !rep2.cpu.softirq_imbalance) {
            std::cerr << Color::BOLD_RED << "FAILED: Softirq Imbalance not correctly flagged.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Softirq Imbalance correctly identified on Core "
                  << rep2.cpu.imbalanced_core_id << ".\n" << Color::RESET;

        // Scenario 3: Memory Thrashing
        std::cout << "\n[TEST 3] Verifying Scenario: Memory Exhaustion & Direct Reclaim...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::MEMORY_PRESSURE_PAGE_CACHE_THRASH);
        USEDiagnosticsEngine engine3(ProcParser(sim.getSandboxPath()));
        auto rep3 = engine3.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep3);
        if (rep3.severity != IncidentSeverity::P0_CRITICAL || rep3.memory_status != SubsystemStatus::CRITICAL) {
            std::cerr << Color::BOLD_RED << "FAILED: Memory pressure not flagged as P0 Critical.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Memory Exhaustion correctly flagged.\n" << Color::RESET;

        // Scenario 4: Socket Listen Backlog Overflow
        std::cout << "\n[TEST 4] Verifying Scenario: Socket Listen Backlog Overflow...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::SOCKET_LISTEN_BACKLOG_OVERFLOW);
        USEDiagnosticsEngine engine4(ProcParser(sim.getSandboxPath()));
        auto rep4 = engine4.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep4);
        if (rep4.severity != IncidentSeverity::P0_CRITICAL || !rep4.network.listen_backlog_saturated) {
            std::cerr << Color::BOLD_RED << "FAILED: Socket backlog overflow not identified as P0.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Socket Listen Backlog Overflow identified on Port "
                  << rep4.network.saturated_port << ".\n" << Color::RESET;

        // Scenario 5: Disk I/O Saturation
        std::cout << "\n[TEST 5] Verifying Scenario: Disk I/O Bottleneck & D-state Hang...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::DISK_IO_FSYNC_STALL);
        USEDiagnosticsEngine engine5(ProcParser(sim.getSandboxPath()));
        auto rep5 = engine5.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep5);
        if (rep5.severity != IncidentSeverity::P0_CRITICAL || !rep5.disk.disk_saturated) {
            std::cerr << Color::BOLD_RED << "FAILED: Disk I/O bottleneck not identified.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Disk I/O Saturation correctly identified.\n" << Color::RESET;

        // Scenario 6: Nominal Healthy Baseline
        std::cout << "\n[TEST 6] Verifying Scenario: Nominal Healthy Baseline...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::NOMINAL_HEALTHY);
        USEDiagnosticsEngine engine6(ProcParser(sim.getSandboxPath()));
        auto rep6 = engine6.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep6);
        if (rep6.severity != IncidentSeverity::HEALTHY) {
            std::cerr << Color::BOLD_RED << "FAILED: Nominal state flagged false positive.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Nominal baseline confirmed healthy.\n" << Color::RESET;

        std::cout << Color::BOLD << Color::BOLD_GREEN;
        std::cout << "\n====================================================================\n";
        std::cout << "  ALL 6 DIAGNOSTIC INCIDENT TRIAGE SUITES PASSED WITH 100% ACCURACY \n";
        std::cout << "====================================================================\n" << Color::RESET;
        return true;
    }
};

} // namespace LinuxDiagnostics

// ============================================================================
// Main Entrypoint
// ============================================================================

int main(int argc, char* argv[]) {
    std::cout << LinuxDiagnostics::Color::BOLD << LinuxDiagnostics::Color::CYAN;
    std::cout << "================================================================================\n";
    std::cout << "    DAY 51 PRODUCTION LAB: LINUX CLI DIAGNOSTICS & INCIDENT TRIAGE HARNESS    \n";
    std::cout << "================================================================================\n";
    std::cout << LinuxDiagnostics::Color::RESET;

    bool run_live = false;
    std::string custom_proc_path = "/proc";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--live") {
            run_live = true;
        } else if (arg == "--proc" && i + 1 < argc) {
            custom_proc_path = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [OPTIONS]\n"
                      << "  --test        Run automated 6-scenario verification suite (default)\n"
                      << "  --live        Monitor local /proc filesystem in real time (Linux host)\n"
                      << "  --proc <dir>  Specify alternate /proc directory path\n";
            return 0;
        }
    }

    // If --live is requested and /proc/stat exists, run live monitor
    if (run_live && fs::exists(custom_proc_path + "/stat")) {
        std::cout << "Starting live monitoring on " << custom_proc_path << "...\n";
        LinuxDiagnostics::ProcParser live_parser(custom_proc_path);
        LinuxDiagnostics::USEDiagnosticsEngine engine(live_parser);
        for (int iter = 0; iter < 5; ++iter) {
            auto rep = engine.analyzeSnapshot();
            LinuxDiagnostics::ReportRenderer::renderToConsole(rep);
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        return 0;
    }

    // Default: Execute automated verification crucible across all failure vectors
    bool success = LinuxDiagnostics::DiagnosticsCrucibleRunner::runFullVerificationSuite();
    return success ? 0 : 1;
}

```

---

## 5. 🛡️ COMPREHENSIVE EDGE CASES, FAILURE MODES & PRODUCTION HARDENING

### 5.1 Silent Page Cache Thrashing & Synchronous Direct Memory Reclaim
* **The Failure Mode:** Total system RAM appears 95% consumed, but `free -h` indicates 60% is in `buff/cache`. An application suddenly allocates a 4GB anonymous memory array.
* **The Kernel Breakdown:** The buddy allocator discovers free memory is below the `min` watermark. Instead of `kswapd0` reclaiming pages asynchronously, the allocating thread is forced into **synchronous direct reclaim**. The application thread freezes for 500ms while traversing active/inactive file LRU lists, flushing dirty pages to NVMe.
* **Production Hardening:**
  * Configure `vm.min_free_kbytes` to reserve a generous headroom buffer (e.g., 5% of total RAM on high-throughput hosts: `sysctl -w vm.min_free_kbytes=1048576` for 1GB buffer).
  * Reduce `vm.vfs_cache_pressure` from 100 to 50 if directory inode caching is critical, or increase to 150 to evict dentries aggressively before anonymous pages.
  * Adjust `vm.dirty_background_ratio = 5` and `vm.dirty_ratio = 10` to initiate asynchronous disk flushes early, preventing massive dirty page writeback storms.

---

### 5.2 Single-Core Softirq Starvation & NIC Interrupt Storms
* **The Failure Mode:** Under a traffic surge, overall CPU utilization is only 15%, but incoming packets are dropped by the thousands (`rx_dropped` in `netstat -i`). P99 API latency increases by 10x.
* **The Kernel Breakdown:** The hardware network card has all MSI-X interrupt vectors pinned to CPU Core 0 via `/proc/irq/<irq>/smp_affinity`. Core 0 spends 90% of its execution time in `NET_RX_SOFTIRQ`. As Core 0 reaches 100% capacity, its RX ring buffer fills completely, and incoming packets are discarded at the hardware PHY layer before reaching kernel memory.
* **Production Hardening:**
  * Ensure the multi-queue NIC has sufficient combined queues: `ethtool -L eth0 combined $(nproc)`.
  * Enable Receive Packet Steering (RPS) to distribute softirq processing across all CPU cores in software:
    ```bash
    # Distribute eth0 RX queue 0 across CPU cores 0-15 (bitmask 0xffff)
    echo ffff > /sys/class/net/eth0/queues/rx-0/rps_cpus
    ```
  * Enable Receive Flow Steering (RFS) to route packet softirqs to the specific CPU core where the target application thread is executing, maximizing CPU L1/L2 cache locality:
    ```bash
    sysctl -w net.core.rps_sock_flow_entries=32768
    echo 2048 > /sys/class/net/eth0/queues/rx-0/rps_flow_cnt
    ```

---

### 5.3 The `strace` Observer Effect: Triggering Production Brownouts
* **The Failure Mode:** An on-call engineer attaches `strace -p <pid>` to a degrading production service to inspect slow syscalls. Within 15 seconds, the entire microservice fleet drops out of health checks, triggering a P0 site outage.
* **The Kernel Breakdown:** `strace` utilizes the `ptrace(PTRACE_SYSCALL)` mechanism. Every syscall executed by the tracee halts the thread, invokes two kernel context switches to the `strace` process, and serializes across the process `task_struct->ptrace` lock. A process executing 100,000 syscalls/sec is forced into 400,000 context switches/sec, inflating service latency from $2	ext{ ms}$ to $200	ext{ ms}$ and tripping upstream load balancer circuit breakers.
* **Production Hardening:**
  * Ban raw `strace` in production runbooks.
  * Mandate eBPF-based instrumentation:
    ```bash
    # Measure system call counts and latency distribution with zero context switches:
    bpftrace -e 'tracepoint:raw_syscalls:sys_enter { @[ksym(args->id)] = count(); }'
    ```
  * If `strace` is unavoidable, enforce safe flags: `timeout 5 strace -c -p <pid>`.

---

### 5.4 Unmonitored TCP SYN Backlog Overflows & Silent Drops
* **The Failure Mode:** Clients report sporadic connection timeout errors (`ETIMEDOUT`) during traffic spikes, but application logs show zero errors and low CPU.
* **The Kernel Breakdown:** The application initialized its listening socket with `listen(fd, 128)` while the system default `/proc/sys/net/core/somaxconn` was 128. Under concurrent traffic bursts, the complete connection queue exceeds 128 items. The kernel silently drops new SYN packets. Clients retry after exponential backoff ($1	ext{ s}, 3	ext{ s}, 7	ext{ s}$), severely degrading user experience.
* **Production Hardening:**
  * Inspect silent listen drops via `netstat -s | grep -i listen`:
    ```bash
    $ netstat -s | grep -i listen
        4528 times the listen queue of a socket overflowed
        4528 SYNs to LISTEN sockets dropped
    ```
  * Increase kernel listen backlog limits permanently in `/etc/sysctl.conf`:
    ```ini
    net.core.somaxconn = 4096
    net.ipv4.tcp_max_syn_backlog = 8192
    ```
  * Update application server configurations (e.g., Nginx `backlog=4096`, Netty, Tomcat) to request larger backlog capacities during `listen()`.

---

### 5.5 Inode Exhaustion vs Filesystem Disk Space Exhaustion
* **The Failure Mode:** Application writes fail with `ENOSPC: No space left on device`. The operator runs `df -h` and sees 250GB of free space.
* **The Kernel Breakdown:** Traditional Linux filesystems (ext4) allocate a fixed number of Inodes (index nodes representing file metadata) at filesystem format time (`mkfs.ext4`). Microservices that generate millions of tiny temporary files (e.g., unpurged session tokens or mail queues) can consume 100% of available inodes while consuming less than 5% of physical disk blocks.
* **Production Hardening:**
  * Always verify inode utilization during disk triage: `df -ih`.
  * Locate directories containing pathological inode counts:
    ```bash
    find / -xdev -printf '%h
' | sort | uniq -c | sort -k1 -n | tail -n 20
    ```

---

### 5.6 Uninterruptible D-State Process Hangs (`TASK_UNINTERRUPTIBLE`)
* **The Failure Mode:** System load average rises to 45.0 on an 8-core machine, but CPU utilization is 3%. Process cannot be terminated even with `kill -9 <pid>`.
* **The Kernel Breakdown:** Tasks in `TASK_UNINTERRUPTIBLE` (D-state) are waiting on hardware completion or kernel locks (e.g., deadlocked NFS mount, sleeping on a hung NVMe device, or blocked in `down_read(&mm->mmap_lock)`). Because they are uninterruptible, the kernel CFS scheduler counts them as contributing to load average, and signals cannot be delivered until the system call returns.
* **Production Hardening:**
  * Inspect the exact kernel call stack where the process is stalled:
    ```bash
    cat /proc/<pid>/stack
    ```
  * If stuck on an unresponsive NFS mount, mount with the `intr` and `soft` options to allow signals to interrupt blocked I/O operations.

---

## 6. 📊 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

| Dimension | Senior SRE / Systems Engineer (L5) | Staff / Principal Systems Architect (L6 / L7+) |
| :--- | :--- | :--- |
| **1. Triage Philosophy** | Runs familiar tools sequentially (`top`, `free`, `iostat`) based on intuition. Triage takes 15–30 minutes. | Executes the algorithmic **USE Method** across all subsystems within 120 seconds. Correlates multi-vector anomalies mathematically. |
| **2. Metric Interpretation** | Takes metrics at face value: assumes high cached memory is a leak, or 100% disk `%util` means an NVMe drive is deadlocked. | Understands underlying kernel accounting: differentiates `MemAvailable` from `free`, parses `await` vs `svctm`, and analyzes NVMe concurrency. |
| **3. Socket Diagnostics** | Relies on `netstat` to count connections. Confuses `Recv-Q` and `Send-Q` purposes. | Interrogates `ss -tulpn` / `/proc/net/tcp` knowing `Recv-Q` in `LISTEN` reveals application accept queue starvation and somaxconn drop risks. |
| **4. Profiling Safety** | Attaches raw `strace -p <pid>` directly to live production processes, risking observer-effect brownouts. | Replaces intrusive tracers with eBPF kprobes (`perf`, `bpftrace`); strictly enforces safe flags (`strace -c`) under constrained timeouts. |
| **5. Network Stack Deep Forensics** | Checks aggregate interface throughput (Mbps). Misses packet drops. | Inspects ring-buffer overrun metrics (`ethtool -S`), balances multi-queue RSS, and configures kernel RPS/RFS flow steering. |
| **6. Kernel Storage Plumbing** | Treats disk as a black box; issues service restarts when I/O slows down. | Analyzes `blk-mq` scheduling queues, dirty page writeback thresholds (`dirty_ratio`), and optimizes synchronous `fsync()` patterns. |
| **7. Production Remediation** | Performs reactive mitigation: restarts containers, increases node count, or vertically scales VM instance sizes. | Implements precise runtime tunings (`sysctl -w`), thread core affinity (`taskset`), cgroups v2 resource accounting, and root-cause fixes. |
| **8. Post-Incident Hardening** | Writes superficial incident summaries ("Server ran out of CPU; restarted service"). | Authors comprehensive architectural post-mortems with formal mathematical derivations, synthetic repro labs, and automated alert invariants. |

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

### Exercise 1: Inducing CPU Run-Queue Saturation & Diagnosing via `vmstat 1`
* **Objective:** Synthetically saturate the CFS scheduler run-queue and observe the divergence between CPU utilization and run-queue length (`r`).
* **Execution:**
  1. Determine logical core count: `nproc` (e.g., 4 cores).
  2. Spawn 32 busy-spin worker threads:
     ```bash
     for i in $(seq 1 32); do sha256sum /dev/zero & done
     ```
  3. Interrogate with `vmstat 1`:
     * Observe `r` climb to 32 while CPU utilization reaches 100%.
  4. Interrogate with `pidstat 1 -u`:
     * Observe `%wait` metric climbing to > 70%, proving that threads spend the majority of their lifecycle stalled on the CFS run-queue waiting for timeslices.
  5. Cleanup: `killall sha256sum`.

---

### Exercise 2: Simulating TCP Listen Backlog Saturation (`Recv-Q` Overflow)
* **Objective:** Reproduce application worker thread starvation and witness kernel accept queue exhaustion using `ss`.
* **Execution:**
  1. Compile and run a minimal socket listener in C++ or Python that sets `backlog=5` and **never calls `accept()`**:
     ```python
     import socket, time
     s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
     s.bind(('127.0.0.1', 9999))
     s.listen(5)
     time.sleep(300) # Sleep without accept()
     ```
  2. Fire 10 concurrent connection requests in another terminal:
     ```bash
     for i in $(seq 1 10); do nc -z 127.0.0.1 9999 & done
     ```
  3. Inspect socket state with `ss`:
     ```bash
     $ ss -tl '( sport = :9999 )'
     State      Recv-Q Send-Q Local Address:Port Peer Address:Port
     LISTEN     5      5          127.0.0.1:9999      0.0.0.0:*
     ```
  4. Notice `Recv-Q == Send-Q == 5`. The 6th through 10th connections are blocked or dropped.
  5. Check drop counters:
     ```bash
     netstat -s | grep -i "listen"
     ```

---

### Exercise 3: Simulating Storage Fsync Storms & Interpreting `iostat -xz 1`
* **Objective:** Trigger block device writeback saturation and observe `await` divergence from service time.
* **Execution:**
  1. Execute a heavy synchronous I/O workload using `fio`:
     ```bash
     fio --name=fsync-test --ioengine=sync --rw=write --bs=4k --numjobs=16          --size=512m --fsync=1 --direct=0 --filename=/tmp/fio_test.dat
     ```
  2. Monitor with `iostat -xz 1`:
     * Observe `w_await` jump from $0.5	ext{ ms}$ to $> 60.0	ext{ ms}$.
     * Observe `aqu-sz` (average queue size) climb into double digits.
  3. Monitor blocked tasks in `vmstat 1`:
     * Observe `b` climb to 10–16, indicating tasks trapped in `TASK_UNINTERRUPTIBLE` waiting for journal write commits.
  4. Cleanup: `rm -f /tmp/fio_test.dat`.

---

### Exercise 4: Diagnosing Page Cache Eviction vs Direct Reclaim Pressure
* **Objective:** Generate artificial memory pressure to trigger `kswapd0` and observe `MemAvailable` collapse.
* **Execution:**
  1. Create a large dirty page cache footprint:
     ```bash
     dd if=/dev/zero of=/tmp/cache_hog bs=1M count=4000
     ```
  2. Allocate anonymous memory close to host capacity:
     ```bash
     python3 -c "import time; x = bytearray(1024 * 1024 * 1024 * 2); time.sleep(60)"
     ```
  3. Interrogate with `cat /proc/vmstat | grep -E 'pgscan|pgsteal|allocstall'`:
     * `allocstall_normal`: Increments whenever an application thread enters synchronous direct reclaim.
     * `pgscan_kswapd`: Pages scanned asynchronously by background `kswapd0`.
     * `pgscan_direct`: Pages scanned synchronously by stalled application threads.

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

Mastering systems engineering requires articulating precise architectural diagnoses under intense executive pressure. Below are verbatim candidate vs Principal Bar Raiser transcripts.

### Scenario 1: The P99 Latency Spike with Low CPU (The D-State Trap)
* **Context:** An edge API gateway reports P99 latency spiking from $15	ext{ ms}$ to $4,500	ext{ ms}$. Average CPU utilization across the cluster is only $8\%$.

> **Principal Bar Raiser:** *"Candidate, our production cluster is burning SLO budget. P99 is up 300x, but CPU usage is under 10%. Your junior engineer says the servers are idle and wants to double the instance count. What is your immediate diagnostic sequence?"*
>
> **Candidate Response:**
> *"Doubling the instance count is counterproductive; the low aggregate CPU combined with high latency strongly suggests an off-CPU blocking bottleneck rather than compute exhaustion.*
>
> *Within thirty seconds, I run `vmstat 1 5`. Specifically, I inspect the `b` (blocked tasks) and `wa` (I/O wait) columns. If `b > 0` with elevated `wa`, worker threads are trapped in `TASK_UNINTERRUPTIBLE` (D-state) waiting for storage operations.*
>
> *Next, I execute `iostat -xz 1` to inspect block devices. I do not look at `%util` because NVMe drives can show high utilization under single-queue loads; instead, I inspect `await` and `w_await`. If `w_await > 30ms` with elevated `aqu-sz`, our backend storage is saturated—likely due to an unthrottled dirty page writeback flush or a synchronous `fsync()` storm.*
>
> *To isolate the offending process, I run `iotop -oP` or `pidstat -d 1`. Once identified, I check `/proc/<pid>/stack` to see the exact kernel wait-point (e.g., `jbd2` journal commits or `down_read` locks). If it's dirty page flushes, I temporarily tune `sysctl -w vm.dirty_background_ratio=5` to force smoother background writes and prevent direct reclaim stalls."*

---

### Scenario 2: The Saturated Core & Dropped Packets (The Softirq Trap)
* **Context:** A high-throughput gRPC proxy reports packet loss and connection timeouts. Monitoring dashboards show host CPU usage at $12.5\%$ on an 8-core machine.

> **Principal Bar Raiser:** *"Candidate, our 8-core gRPC proxy is dropping 5% of incoming packets, but Datadog reports CPU usage is only 12.5%. Why are we dropping packets, and how do you verify it?"*
>
> **Candidate Response:**
> *"A reported 12.5% utilization on an 8-core machine is mathematically equal to exactly $1.0 / 8.0$—indicating that exactly one CPU core is 100% saturated while the remaining seven cores sit completely idle.*
>
> *I immediately run `mpstat -P ALL 1`. I expect to see CPU Core 0 pinned at 90–100% in `%soft` (software interrupts) with 0% `%idle`, while Cores 1–7 show > 95% idle. This confirms single-core `NET_RX_SOFTIRQ` exhaustion.*
>
> *When network traffic surges, if the NIC hardware interrupts are pinned to CPU 0 via `/proc/irq/<irq>/smp_affinity`, or if the NIC lacks multi-queue support, CPU 0 becomes overwhelmed draining the hardware ring buffer. As CPU 0 saturates, the ring buffer overflows, causing hardware packet drops (`rx_dropped` in `ethtool -S eth0`).*
>
> *I verify this by checking `cat /proc/interrupts | grep eth0` and inspecting `ethtool -S eth0 | grep -E 'drop|miss'`. To remediate immediately, I enable Receive Packet Steering (RPS) by echoing `ffff` into `/sys/class/net/eth0/queues/rx-0/rps_cpus`, distributing softirq packet processing across all 8 cores and restoring line-rate throughput."*

---

### Scenario 3: The Mysteriously Refused Connections (The Socket Listen Trap)
* **Context:** Upstream clients report sporadic `ECONNREFUSED` and `ETIMEDOUT` errors. Server CPU, Memory, and Disk metrics are all completely green.

> **Principal Bar Raiser:** *"Candidate, clients connecting to port 443 are intermittently receiving connection refused and connection timed out errors, but host CPU, memory, and disk are healthy. How do you isolate the root cause?"*
>
> **Candidate Response:**
> *"This symptom pattern points directly to TCP listen backlog exhaustion.*
>
> *I immediately run `ss -tulpn state listening '( sport = :443 )'`. I inspect the `Recv-Q` and `Send-Q` columns. On a `LISTEN` socket, `Send-Q` represents the maximum listen backlog configured via `listen(fd, backlog)` capped by `net.core.somaxconn`, while `Recv-Q` represents the number of completed 3-way handshakes waiting in the kernel accept queue.*
>
> *If `Recv-Q >= Send-Q`, the accept queue is saturated. Any incoming SYN packets will be dropped by the kernel or answered with RST, producing the exact client errors reported.*
>
> *I confirm this by running `netstat -s | grep -i listen`, checking `ListenOverflows` and `ListenDrops`. If these counters are incrementing, the root cause is that the user-space application worker threads are blocked or deadlocked and failing to call `accept()`.*
>
> *I take thread dumps of the application using `gstack <pid>` or `jstack <pid>` to diagnose why workers are not dequeuing connections. For immediate mitigation, if the queue was undersized, I elevate `sysctl -w net.core.somaxconn=4096` and restart the listener with an expanded backlog."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

| Verification Item | Critical Target Invariant | Primary CLI Verification Command | Pass / Fail Condition |
| :--- | :--- | :--- | :--- |
| **1. CPU Run-Queue Saturation** | $r \le 	ext{num\_cores}$ | `vmstat 1 3 \| tail -n 1 \| awk '{print $1}'` | **PASS:** $r \le 	ext{nproc}$<br>**FAIL:** $r > 	ext{nproc}$ (CFS run-queue delay) |
| **2. Uninterruptible D-State Tasks** | $b = 0$ | `vmstat 1 3 \| tail -n 1 \| awk '{print $2}'` | **PASS:** $b = 0$<br>**FAIL:** $b > 0$ (Off-CPU I/O or lock stall) |
| **3. Softirq Core Balance** | Per-core `%soft` $< 40\%$ | `mpstat -P ALL 1 1 \| awk '$7 ~ /[0-9]/ {print $7}'` | **PASS:** All cores $< 40\%$<br>**FAIL:** Single core $> 70\%$ `%soft` |
| **4. True Memory Availability** | $	ext{MemAvailable} \ge 15\%$ | `awk '/MemAvailable/ {avail=$2} /MemTotal/ {tot=$2} END {print (avail/tot)*100}' /proc/meminfo` | **PASS:** $\ge 15\%$<br>**FAIL:** $< 10\%$ (Direct reclaim risk) |
| **5. Swapping Inactivity** | $si = 0$ and $so = 0$ | `vmstat 1 3 \| tail -n 1 \| awk '{print $7, $8}'` | **PASS:** $0 \quad 0$<br>**FAIL:** $si > 0$ or $so > 0$ (Memory thrashing) |
| **6. Storage Device Latency** | $	ext{await} \le 15.0	ext{ ms}$ | `iostat -xz 1 2 \| awk '/nvme\|sd/ {print $10}'` | **PASS:** $\le 15	ext{ ms}$<br>**FAIL:** $> 30	ext{ ms}$ (I/O saturation) |
| **7. Storage Queue Depth** | $	ext{aqu-sz} \le 4.0$ (SATA) / $\le 32$ (NVMe) | `iostat -xz 1 2 \| awk '/nvme\|sd/ {print $11}'` | **PASS:** Within limits<br>**FAIL:** Massive queue backlog |
| **8. TCP Listen Queue Clearance** | $	ext{Recv-Q} < 	ext{Send-Q}$ on `LISTEN` | `ss -tln \| awk 'NR>1 && $2>=$3 && $3>0 {print $0}'` | **PASS:** Zero saturated listen sockets<br>**FAIL:** $	ext{Recv-Q} \ge 	ext{Send-Q}$ |
| **9. Hardware Network Ring Drops** | Interface $rx\_drop = 0$ | `ip -s link \| grep -A 1 "RX:" \| tail -n 1 \| awk '{print $4}'` | **PASS:** $0$ drops<br>**FAIL:** Growing drops (Ring buffer overrun) |
| **10. Kernel Error Log Purity** | Zero OOM / hardware machine check faults | `dmesg -T \| grep -E -i 'oom-killer\|segfault\|mcelog\|error'` | **PASS:** Zero critical entries<br>**FAIL:** Active kernel faults detected |

---

> **Navigation:** [⬅️ Previous: Day 50: Linux Kernel Architecture, System Calls & Context Switch Physics](day-050-linux-kernel-architecture-syscalls-context-switch.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 8 Roadmap](linux-systems-observability-roadmap.md) | [Next: Day 52: eBPF Architecture, Kernel Probes & Real-Time Socket Profiling ➡️](day-052-ebpf-architecture-kernel-probes-socket-tracing.md)
