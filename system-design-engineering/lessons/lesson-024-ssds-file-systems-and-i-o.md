# **Lesson 024 — Storage Hardware, SSDs, File Systems and I/O**

# **1. Engineering Context and Motivation**

Storage is the foundation of persistent state in computer systems.

CPU registers, CPU caches and ordinary RAM provide fast access to instructions and data, but their contents generally do not survive power loss. Persistent storage allows systems to retain information across process termination, operating-system restarts and hardware power cycles.

For enterprise banking systems, storage is not merely a capacity resource. It is part of the financial correctness, transaction durability, performance and reliability architecture.

When a customer transfers money, the banking system must ensure that the transaction is recorded correctly, survives failures covered by its durability guarantees and can be recovered and reconciled.

Understanding storage engineering requires understanding the complete path between application code and persistent media.

End-to-end storage architecture, from application-level operations to persistent media.

The central distinction in this lesson is:

\\[ \boxed{ \text{Write completion} \ne \text{Physical persistence} \ne \text{Transaction durability} } \\]

These guarantees depend on the entire storage stack, not just the storage device.

## **1.1 Connection to previous lessons**

| Lesson                 | Engineering foundation                              |
| ---------------------- | --------------------------------------------------- |
| 019 — Queueing Theory  | I/O queues, saturation and waiting time             |
| 020 — Benchmarking     | Reliable storage performance measurement            |
| 021 — CPU Architecture | Instructions, execution and device interaction      |
| 022 — Memory Hierarchy | Caches, bandwidth and data locality                 |
| 023 — Virtual Memory   | Paging, memory mapping and page cache               |
| 024 — Storage and I/O  | Persistent data, storage performance and durability |

# **2. Prerequisites and Learning Objectives**

This lesson builds on virtual memory, CPU architecture, Little's Law, latency distributions and resource capacity planning.

By completing the lesson, you should understand the following engineering domains.

| Domain                  | Learning objective                                 |
| ----------------------- | -------------------------------------------------- |
| Storage hardware        | Understand HDD and SSD internal architecture       |
| NAND flash              | Understand programming, erasure and endurance      |
| Storage protocols       | Understand SATA, SAS, PCIe and NVMe                |
| Operating systems       | Understand the complete file and block I/O path    |
| File systems            | Understand metadata, allocation and crash recovery |
| Performance mathematics | Calculate IOPS, throughput and queue depth         |
| Durability              | Understand flushes, WAL and persistence boundaries |
| Reliability             | Understand RAID, replication and storage failures  |
| Programming             | Implement controlled storage experiments           |
| Solution architecture   | Design storage capacity for enterprise banking     |

# **3. Storage Hierarchy and Fundamental Terminology**

## **3.1 Storage hierarchy**

Computer systems organize storage into layers with different latency, capacity, cost and persistence characteristics.

| Storage layer  | Illustrative access latency | Persistence       |
| -------------- | --------------------------- | ----------------- |
| CPU registers  | Sub-nanosecond to ns        | Volatile          |
| L1 cache       | 1 ns                        | Volatile          |
| L2 cache       | 3–10 ns                     | Volatile          |
| L3 cache       | 10–40 ns                    | Volatile          |
| DRAM           | 60–150 ns                   | Volatile          |
| NVMe SSD       | 20–200 μs                   | Nonvolatile media |
| SATA SSD       | 80–500 μs                   | Nonvolatile media |
| HDD            | 3–20 ms                     | Nonvolatile media |
| Remote storage | Sub-ms to hundreds of ms    | Service-dependent |

These are illustrative orders of magnitude, not measured values or guaranteed specifications. Queueing, caching, access patterns and device configuration can change them substantially.

## **3.2 Volatile versus nonvolatile storage**

| Property                     | Volatile             | Nonvolatile                     |
| ---------------------------- | -------------------- | ------------------------------- |
| Survives ordinary power loss | No                   | Generally yes                   |
| Examples                     | SRAM, DRAM           | NAND, magnetic disks            |
| Typical role                 | Active computation   | Persistent data                 |
| Access granularity           | Bytes/cache lines    | Blocks or device-specific units |
| Write behavior               | Relatively symmetric | Media-dependent                 |

An SSD may contain volatile DRAM even though its NAND media is nonvolatile. Data accepted into that DRAM is not necessarily persistent.

## **3.3 Essential terminology**

| Term        | Definition                                            |
| ----------- | ----------------------------------------------------- |
| I/O         | Input/output operation                                |
| IOPS        | I/O operations per second                             |
| Throughput  | Data transferred per unit time                        |
| Bandwidth   | Available data-transfer capacity                      |
| Latency     | Time required to complete an operation                |
| Queue depth | Number of outstanding I/O requests in a defined scope |
| Block       | Logical unit of storage access                        |
| Sector      | Device-addressable or physical storage unit           |
| LBA         | Logical block address                                 |
| FTL         | Flash translation layer                               |
| DMA         | Direct memory access                                  |
| WAL         | Write-ahead log                                       |
| TBW         | Terabytes written endurance rating                    |
| DWPD        | Drive writes per day                                  |
| PLP         | Power-loss protection                                 |

## **3.4 Storage abstraction layers**

A single database read can involve several different units.

| Layer                 | Illustrative unit             |
| --------------------- | ----------------------------- |
| Database page         | 8 KiB                         |
| OS memory page        | 4 KiB                         |
| File-system block     | 4 KiB                         |
| Device logical sector | 512 B or 4 KiB                |
| NAND flash page       | 16 KiB, device-dependent      |
| NAND erase block      | Several MiB, device-dependent |

These units are independent abstractions.

An 8 KiB database page is not necessarily one physical NAND page or one device command.

# **4. Hard Disk Drive Architecture**

## **4.1 HDD internal components**

An HDD stores data magnetically on rotating platters.

Its major components include the spindle motor, magnetic platters, tracks, sectors, read/write heads, actuator, controller and internal cache.

## **4.2 HDD access latency**

A simplified HDD service-time model is:

\\[ T\_{\text{service}}= T\_{\text{seek}}+ T\_{\text{rotation}}+ T\_{\text{transfer}}+ T\_{\text{controller}} \\]

The total observed response time also includes queueing:

\\[ T\_{\text{response}}= T\_{\text{queue}}+T\_{\text{service}} \\]

### **Mechanical seek time**

Seek time is the time required to move the head to the appropriate track.

It depends on the distance moved, actuator behavior and command scheduling.

### **Rotational latency**

For a disk rotating at \\(R\\) revolutions per minute:

\\[ T\_{\text{revolution}}=\frac{60}{R} \\]

Assuming a uniformly distributed target rotational position:

\\[ \boxed{ E[T\_{\text{rotation}}]=\frac{30}{R} } \\]

In milliseconds:

\\[ \boxed{ E[T\_{\text{rotation,ms}}]=\frac{30000}{R} } \\]

| Rotation speed | Average rotational latency |
| -------------- | -------------------------- |
| 5,400 RPM      | 5.56 ms                    |
| 7,200 RPM      | 4.17 ms                    |
| 10,000 RPM     | 3.00 ms                    |
| 15,000 RPM     | 2.00 ms                    |

## **4.3 Worked HDD performance calculation**

Assume a 7,200 RPM disk with:

- Average seek time: 8 ms.
- Average rotational latency: 4.17 ms.
- Transfer bandwidth: 180 MiB/s.
- Request size: 8 KiB.
- Controller overhead: 0.1 ms.

Transfer time:

\\[ T\_{\text{transfer}}= \frac{8}{180(1024)}\times1000 =0.0434\text{ ms} \\]

Total service time:

\\[ T_s=8+4.1667+0.0434+0.1 \\]

\\[ \boxed{T_s\approx12.31\text{ ms}} \\]

For a simplified serial random-access workload:

\\[ IOPS\approx\frac{1000}{12.31} \\]

\\[ \boxed{IOPS\approx81.2} \\]

Random throughput:

\\[ 81.2(8\text{ KiB}) \approx0.634\text{ MiB/s} \\]

Despite a nominal sequential transfer bandwidth of 180 MiB/s, small random accesses achieve much lower throughput in this model.

The reason is mechanical positioning overhead.

## **4.4 Sequential versus random HDD access**

Sequential access amortizes positioning costs across large contiguous transfers. Random access repeatedly incurs positioning costs.

Modern disk firmware can reorder commands, so the simple serial model is not a complete prediction of queued HDD performance.

# **5. SSD and NAND Flash Internal Architecture**

## **5.1 SSD architecture**

An SSD stores data electronically in nonvolatile memory rather than on rotating magnetic platters.

Conceptual SSD controller and parallel NAND channels. Some SSDs also use dedicated DRAM or host memory buffers.

## **5.2 NAND flash cells**

NAND flash stores information by encoding different threshold-voltage states in memory cells.

For a cell storing \\(b\\) bits:

\\[ \boxed{N\_{\text{states}}=2^b} \\]

| Technology              | Bits per cell | Voltage states |
| ----------------------- | ------------- | -------------- |
| SLC                     | 1             | 2              |
| MLC, conventional usage | 2             | 4              |
| TLC                     | 3             | 8              |
| QLC                     | 4             | 16             |
| PLC                     | 5             | 32             |

Conceptual voltage-state encoding, not measured physical voltage distributions.

More bits per cell improve density but generally make programming, error correction and voltage-state discrimination more demanding.

| Property                 | SLC               | MLC   | TLC      | QLC                   |
| ------------------------ | ----------------- | ----- | -------- | --------------------- |
| Density                  | Lowest            | Lower | Higher   | Highest of these four |
| Native programming speed | Generally highest | High  | Lower    | Lower                 |
| Endurance                | Generally highest | High  | Moderate | Lower                 |
| Cost per capacity        | Higher            | High  | Lower    | Lower                 |

Actual SSD performance depends heavily on controller design, NAND generation, parallelism, firmware and workload.

## **5.3 NAND hierarchy**

```plaintext
SSD
 └── Channels
      └── Packages
           └── Dies
                └── Planes
                     └── Erase blocks
                          └── Flash pages
                               └── Memory cells
```

NAND flash has an important asymmetry:

- Data is read and programmed at page-related granularity.
- Erasure occurs at a much larger erase-block granularity.
- Arbitrary in-place overwrites are not generally supported.

## **5.4 Erase-before-write constraint**

Assume an illustrative NAND geometry:

\\[ P=16\text{ KiB} \\]

\\[ N=256\text{ pages per erase block} \\]

Then:

\\[ B=NP=256(16\text{ KiB}) \\]

\\[ \boxed{B=4\text{ MiB}} \\]

A logical overwrite of 16 KiB cannot simply erase its containing 4 MiB block without preserving other valid pages.

SSDs therefore use out-of-place writes and address translation.

# **6. Flash Translation Layer, Garbage Collection and Endurance**

## **6.1 Flash translation layer**

The FTL translates host-visible logical block addresses into internal flash locations.

\\[ LBA\longrightarrow PPA \\]

Where PPA represents a physical flash location.

Suppose the host writes logical block 100 twice.

**Initial write**

**After overwrite**

The old page becomes invalid and is reclaimed later.

FTL implementations may use page-level mappings, block-level mappings, hybrid schemes and cached mapping structures.

## **6.2 FTL mapping memory overhead**

For an illustrative 4 TiB SSD with 4 KiB mapping granularity:

\\[ N\_{\text{mapping}}= \frac{4(2^{40})}{4096} =2^{30} \\]

If each mapping entry requires 4 bytes:

\\[ M\_{\text{FTL}}=2^{30}(4) \\]

\\[ \boxed{M\_{\text{FTL}}=4\text{ GiB}} \\]

This is a simplified full page-mapping model. Real SSDs may compress, cache or organize mappings differently.

## **6.3 Garbage collection**

Garbage collection reclaims erase blocks containing invalid pages.

The SSD must read and rewrite valid pages before erasing the victim block.

This consumes internal bandwidth and contributes to write amplification.

## **6.4 Write amplification**

Write amplification factor (WAF) is:

\\[ \boxed{ WAF= \frac{\text{Bytes programmed to NAND}} {\text{Bytes written by host}} } \\]

Suppose the host writes 100 GiB and the controller programs 150 GiB:

\\[ WAF=\frac{150}{100}=1.5 \\]

Internal additional writes:

\\[ 150-100=50\text{ GiB} \\]

### **Simplified garbage-collection derivation**

Let:

- \\(B\\): pages in an erase block.
- \\(v\\): fraction of valid pages in the victim block.

The controller copies:

\\[ vB \\]

The net reclaimed capacity is:

\\[ (1-v)B \\]

When that capacity is filled by new host writes:

\\[ WAF= \frac{vB+(1-v)B}{(1-v)B} \\]

Therefore:

\\[ \boxed{WAF=\frac1{1-v}} \\]

| Valid fraction in victim block | Modeled WAF |
| ------------------------------ | ----------- |
| 0%                             | 1.00        |
| 20%                            | 1.25        |
| 50%                            | 2.00        |
| 75%                            | 4.00        |
| 90%                            | 10.00       |
| 95%                            | 20.00       |

0×6×12×18×24×025507595

This is a simplified steady-state reclamation model. Actual device WAF also depends on workload locality, mapping, metadata, wear leveling and firmware.

## **6.5 Overprovisioning**

Overprovisioning reserves physical NAND capacity beyond the capacity exposed to the host.

Using host capacity as the denominator:

\\[ OP= \frac{C\_{\text{physical}}-C\_{\text{host}}} {C\_{\text{host}}} \\]

For 4.4 TB physical NAND and 4 TB exposed capacity:

\\[ OP=\frac{4.4-4}{4}=10\\% \\]

More spare capacity can improve garbage-collection flexibility and sustained write behavior.

Different vendors may express overprovisioning using different denominators.

## **6.6 TRIM and discard**

When files are deleted, the SSD does not automatically know which logical blocks the file system no longer needs.

TRIM, NVMe deallocate and related discard operations communicate that selected logical ranges are no longer required.

File deletedFile system releases extentsDiscard / deallocateFTL marks ranges unusedLater garbage collection

Discard can reduce unnecessary copying during garbage collection.

It is not a secure-erasure guarantee.

## **6.7 Wear leveling**

NAND flash blocks tolerate a finite number of program/erase cycles.

Wear leveling distributes writes and erasures to avoid premature wear of a subset of blocks.

| Technique             | Purpose                                              |
| --------------------- | ---------------------------------------------------- |
| Dynamic wear leveling | Distribute new writes across available blocks        |
| Static wear leveling  | Occasionally relocate cold data to redistribute wear |
| Bad-block management  | Retire unusable blocks                               |
| ECC                   | Detect and correct supported error patterns          |
| Spare capacity        | Replace retired blocks and support reclamation       |

## **6.8 SSD endurance: TBW and DWPD**

TBW specifies a rated cumulative host-write volume under defined conditions.

DWPD describes how many times the exposed drive capacity can be written per day over a specified period.

\\[ \boxed{ DWPD= \frac{TBW}{C\_{\text{TB}}\times365\times Y} } \\]

For a 3.84 TB drive rated at 7,008 TBW over five years:

\\[ DWPD= \frac{7008}{3.84(365)(5)} \\]

\\[ \boxed{DWPD=1} \\]

A simplified physical NAND endurance model is:

\\[ W\_{\text{host,lifetime}}\approx \frac{C\_{\text{NAND}}N\_{\text{PE}}}{WAF} \\]

This is not a substitute for a vendor's rated endurance specification.

Importantly, when comparing workload host writes against a host-rated TBW specification, do not multiply the host writes by WAF again. That would mix different accounting boundaries.

# **7. Storage Controllers, Interfaces and NVMe Architecture**

## **7.1 Storage interface versus storage protocol**

A storage interface defines how devices connect and communicate with the host. A protocol defines commands, responses and associated behavior.

These concepts are related but not interchangeable.

| Technology | Primary role                                             |
| ---------- | -------------------------------------------------------- |
| SATA       | Serial storage interface                                 |
| SAS        | Enterprise serial storage interface and SCSI transport   |
| PCIe       | High-speed general-purpose interconnect                  |
| AHCI       | Host-controller interface commonly associated with SATA  |
| NVMe       | Storage command protocol designed for nonvolatile memory |
| SCSI       | Storage command architecture                             |
| NVMe-oF    | NVMe over network fabrics                                |

An NVMe SSD commonly connects through PCIe, but PCIe itself is not a storage command protocol.

Similarly, M.2 describes a physical form factor and connector specification. An M.2 SSD may use SATA or PCIe/NVMe.

## **7.2 SATA, SAS and NVMe comparison**

| Property            | SATA/AHCI                    | SAS                                 | PCIe/NVMe                               |
| ------------------- | ---------------------------- | ----------------------------------- | --------------------------------------- |
| Common application  | Consumer and general storage | Enterprise storage                  | High-performance storage                |
| Example link rate   | 6 Gb/s                       | 12 or 24 Gb/s generations           | Depends on PCIe generation and lanes    |
| Command concurrency | Relatively limited           | Tagged command queueing             | Multiple submission/completion queues   |
| Parallelism         | Moderate                     | Enterprise-oriented                 | High                                    |
| Multipath support   | Generally limited            | Common in enterprise systems        | Supported in appropriate configurations |
| Typical strength    | Compatibility and cost       | Reliability-oriented infrastructure | Low overhead and scalability            |

## **7.3 PCIe bandwidth derivation**

For PCIe 4.0:

- Transfer rate: 16 GT/s per lane.
- Encoding efficiency: \\(128/130\\).
- Four lanes.

The theoretical encoded data bandwidth in one direction is:

\\[ B= 16\times10^9 \times\frac{128}{130} \times4 \times\frac18 \\]

\\[ \boxed{B\approx7.877\text{ GB/s}} \\]

This excludes additional protocol overhead and device limitations.

| PCIe generation | Transfer rate per lane | Approximate x4 bandwidth per direction |
| --------------- | ---------------------- | -------------------------------------- |
| PCIe 3.0        | 8 GT/s                 | 3.94 GB/s                              |
| PCIe 4.0        | 16 GT/s                | 7.88 GB/s                              |
| PCIe 5.0        | 32 GT/s                | 15.75 GB/s                             |

A drive attached to a PCIe 4.0 x4 link does not necessarily achieve 7.88 GB/s. NAND, controller, firmware and workload constraints may become limiting first.

## **7.4 NVMe submission and completion queues**

NVMe is designed to support many outstanding operations with relatively low software overhead.

The host and controller communicate using submission queues and completion queues.

Illustrative per-core queue arrangement. Actual queue counts and mappings depend on the driver, controller and configuration.

NVMe supports a much larger queue architecture than traditional AHCI. The protocol permits up to 65,535 I/O submission queues and completion queues, with implementation-dependent supported limits and queue sizes.

This does not mean applications should configure tens of thousands of outstanding operations.

Excessive queue depth can increase latency without increasing useful throughput.

## **7.5 NVMe read execution sequence**

Completion queueNANDNVMe controllerSubmission queueKernel and driverApplicationCompletion queueNANDNVMe controllerSubmission queueKernel and driverApplicationSubmit readPopulate commandUpdate doorbellFetch commandResolve and read dataReturn dataDMA data into host bufferPost completionInterrupt or polling observationComplete operation

The controller may serve data from internal caches rather than directly reading NAND for every command.

## **7.6 Direct memory access**

DMA allows a device to transfer data between itself and host memory without requiring the CPU to copy every byte using ordinary load/store instructions.

The CPU still performs work to prepare commands, manage buffers, configure mappings, process completions and maintain synchronization.

An IOMMU can provide address translation and protection for device DMA.

```plaintext
CPU prepares command
        ↓
Device accesses DMA-mapped buffer
        ↓
Controller transfers data
        ↓
Device posts completion
        ↓
CPU processes completion
```

## **7.7 Interrupts versus polling**

| Mechanism                   | Advantage                               | Cost                              |
| --------------------------- | --------------------------------------- | --------------------------------- |
| Interrupt-driven completion | Efficient CPU usage during idle periods | Interrupt and scheduling overhead |
| Busy polling                | Potentially lower completion latency    | Consumes CPU continuously         |
| Hybrid polling              | Balances latency and CPU cost           | More complex tuning               |
| Interrupt coalescing        | Reduces interrupt frequency             | Can increase completion latency   |

For high-throughput financial systems, reducing I/O latency through polling may consume CPU capacity needed by transaction-processing workers.

The correct decision depends on the combined CPU-storage resource budget.

# **8. Block Devices, Logical Addressing and I/O Granularity**

## **8.1 Logical block addressing**

Storage devices expose logical blocks indexed by LBA.

For logical sector size \\(S\\):

\\[ \boxed{\text{Byte offset}=LBA\times S} \\]

For a 4 KiB logical sector and LBA 100,000:

\\[ Offset=100000(4096) \\]

\\[ \boxed{Offset=409,600,000\text{ bytes}} \\]

The host does not normally know the corresponding physical NAND location.

## **8.2 Logical versus physical sectors**

| Format | Logical sector | Reported physical sector |
| ------ | -------------- | ------------------------ |
| 512n   | 512 B          | 512 B                    |
| 512e   | 512 B          | 4,096 B                  |
| 4Kn    | 4,096 B        | 4,096 B                  |

512e devices expose 512-byte logical sectors while internally using larger physical sectors.

A partial physical-sector overwrite can require a read-modify-write operation.

## **8.3 Alignment and read-modify-write**

Consider a 4 KiB write starting 512 bytes into a physical 4 KiB sector.

The misaligned write spans two physical sectors.

The number of units touched by a request of size \\(B\\), starting at offset \\(O\\), with unit size \\(P\\), is:

\\[ \boxed{ N= \left\lceil \frac{(O\bmod P)+B}{P} \right\rceil } \\]

For the misaligned example:

\\[ N= \left\lceil\frac{512+4096}{4096}\right\rceil =2 \\]

This does not guarantee exactly two physical media operations, because caching, coalescing and device internals can alter the actual work.

## **8.4 Storage amplification boundaries**

Different layers can independently amplify work.

\\[ A\_{\text{application}}= \frac{\text{Database bytes written}} {\text{Business payload bytes}} \\]

\\[ A\_{\text{filesystem}}= \frac{\text{Host device bytes written}} {\text{Database bytes written}} \\]

\\[ A\_{\text{SSD}}= \frac{\text{NAND bytes programmed}} {\text{Host device bytes written}} \\]

When measured over compatible intervals and accounting boundaries:

\\[ \boxed{ A\_{\text{total}}= A\_{\text{application}} A\_{\text{filesystem}} A\_{\text{SSD}} } \\]

A 1 KiB business update might generate database WAL, index updates, modified data pages, file-system metadata and internal NAND copying.

Logical business payload is therefore insufficient for storage endurance planning.

# **9. Storage Performance Mathematics and Interactive Calculators**

## **9.1 IOPS and throughput**

For fixed-size operations:

\\[ \boxed{B=IOPS\times S} \\]

For mixed-size workloads:

\\[ \boxed{B=\sum_i IOPS_iS_i} \\]

| IOPS    | 4 KiB requests | 8 KiB requests | 64 KiB requests |
| ------- | -------------- | -------------- | --------------- |
| 1,000   | 3.91 MiB/s     | 7.81 MiB/s     | 62.50 MiB/s     |
| 10,000  | 39.06 MiB/s    | 78.13 MiB/s    | 625 MiB/s       |
| 100,000 | 390.63 MiB/s   | 781.25 MiB/s   | 6,250 MiB/s     |

A storage system can be IOPS-constrained while using only a small fraction of its nominal sequential bandwidth.

## **9.2 Queue depth and Little's Law**

From Lesson 019:

\\[ L=\lambda W \\]

For storage:

\\[ \boxed{QD=IOPS\times T\_{\text{response}}} \\]

When latency is expressed in milliseconds:

\\[ \boxed{ IOPS=\frac{1000QD}{T\_{\text{ms}}} } \\]

For a mean queue depth of 32 and mean response time of 0.5 ms:

\\[ IOPS=\frac{1000(32)}{0.5} \\]

\\[ \boxed{IOPS=64000} \\]

At 8 KiB per operation:

\\[ B=\frac{64000(8)}{1024} \\]

\\[ \boxed{B=500\text{ MiB/s}} \\]

The equation applies to stable averages measured over the same request population and system boundary. Configured maximum queue depth is not necessarily the observed average queue depth.

## **9.3 Interactive IOPS, queue-depth and bandwidth calculator**

Mean outstanding I/O

32

Mean latency (ms)

Request size8 KiB

Device IOPS ceiling100,000

Bandwidth ceiling

2,000 MiB/s

Little's Law estimate

# **64,000**

IOPS

Capacity-constrained estimate

# **64,000**

IOPS

Estimated throughput

# **500.0**

MiB/s

Limiting modeled constraint

### **Concurrency / latency**

Analytical capacity bound. Actual latency changes with load; the calculator is not a device-performance simulator.

## **9.4 Storage saturation**

For a simplified single-server storage queue:

\\[ \rho=\lambda E[S] \\]

Under M/M/1 assumptions:

\\[ E[R]=\frac{E[S]}{1-\rho} \\]

Suppose mean service time is 100 μs.

| Utilization | Mean response time | M/M/1 p99 |
| ----------- | ------------------ | --------- |
| 10%         | 0.111 ms           | 0.512 ms  |
| 50%         | 0.200 ms           | 0.921 ms  |
| 70%         | 0.333 ms           | 1.535 ms  |
| 80%         | 0.500 ms           | 2.303 ms  |
| 90%         | 1.000 ms           | 4.605 ms  |
| 95%         | 2.000 ms           | 9.210 ms  |
| 99%         | 10.000 ms          | 46.052 ms |

Mean latencyp99 latency

0 ms15 ms30 ms45 ms60 ms1035608599

Real SSDs have multiple internal channels, queues, firmware scheduling and heterogeneous service times. M/M/1 is a useful saturation mental model, not a literal description of a modern SSD.

## **9.5 Storage service-time variability**

The M/G/1 Pollaczek–Khinchine formula is:

\\[ E[W_q]= \frac{\lambda E[S^2]}{2(1-\rho)} \\]

Since:

\\[ E[S^2]=Var(S)+E[S]^2 \\]

higher service-time variability increases mean waiting time even when mean service demand is unchanged.

This matters when short database reads share a device with long writes, garbage collection or large analytical scans.

## **9.6 Interactive write amplification and endurance calculator**

Valid pages in GC victim block50%

Host writes per day

1.5 TB

Drive capacity3.84 TB

Rated DWPD1

Rating period

5 years

Modeled NAND WAF

# **2.00×**

Modeled NAND writes/day

# **3.00 TB**

Rated host-write endurance

# **7,008 TBW**

Workload DWPD

# **0.39**

Projected host-write budget consumption

39.1%

Host-rated endurance and modeled physical NAND writes are calculated separately. Endurance ratings do not guarantee a particular failure date.

# **10. File-System Fundamentals and Internal Architecture**

## **10.1 Why file systems exist**

Block devices expose logical storage blocks. Applications require higher-level abstractions:

- Named files and directories.
- File ownership and permissions.
- Logical file offsets.
- Space allocation.
- Concurrent access.
- Metadata management.
- Crash recovery.

A file system maps these abstractions onto persistent storage.

## **10.2 Conceptual file-system layout**

Conceptual organization. Actual file systems distribute and organize metadata differently.

## **10.3 Inodes and directory entries**

In Unix-like file systems, an inode represents a file-system object and contains or references metadata such as:

| Metadata                   | Purpose                                      |
| -------------------------- | -------------------------------------------- |
| File type                  | Regular file, directory, symbolic link, etc. |
| Owner and group            | Identity and access control                  |
| Permissions                | Allowed operations                           |
| Size                       | Logical file length                          |
| Timestamps                 | Access and modification information          |
| Link count                 | Number of relevant directory references      |
| Extent or block references | Locate file contents                         |

A directory associates names with file-system objects.

/bank/journalDirectory entryInodeExtent mappingData blocks

A file name is not generally stored as the primary identity inside its inode.

Multiple hard links can refer to the same inode.

## **10.4 Extents**

An extent describes a contiguous range of blocks.

Instead of storing one pointer for every block:

```plaintext
Block 1000
Block 1001
Block 1002
...
Block 1999
```

An extent can describe:

```plaintext
Start block: 1000
Length: 1000 blocks
```

For 4 KiB blocks:

\\[ M=1000(4096) \\]

\\[ \boxed{M=3.90625\text{ MiB}} \\]

Extents reduce mapping metadata and can improve sequential access.

## **10.5 File fragmentation**

File fragmentation occurs when a file is represented by multiple noncontiguous allocated ranges.

Fragmentation can increase extent lookups and split large I/O operations.

Its mechanical impact is particularly important on HDDs. SSDs avoid mechanical seeks, but fragmentation can still increase software and command overhead.

File-system fragmentation, physical NAND placement and memory allocator fragmentation are separate phenomena.

## **10.6 Sparse files**

Sparse files contain logical ranges that do not have corresponding allocated data blocks.

For example, a file may have a logical size of 100 GiB while only 1 GiB of its contents has been allocated.

Reads from unallocated holes normally return zeros.

Linux inspection:

```bash
ls -lh financial-data.bin
du -h financial-data.bin
stat financial-data.bin
```

The apparent file size and allocated storage consumption may differ substantially.

Sparse files are useful for virtual disk images, database provisioning and large logical datasets, but future writes can fail if physical capacity is exhausted.

## **10.7 File-system allocation techniques**

| Technique                | Purpose                                                 |
| ------------------------ | ------------------------------------------------------- |
| Bitmaps                  | Track free and allocated units                          |
| Extent trees             | Map large logical file ranges                           |
| Delayed allocation       | Defer physical allocation to improve placement          |
| Preallocation            | Reserve space before writes                             |
| Allocation groups        | Improve locality and allocation parallelism             |
| Copy-on-write allocation | Allocate new blocks rather than overwrite existing ones |

Database engines often preallocate files to reduce unpredictable allocation and metadata overhead during transaction processing.

# **11. VFS, File Descriptors and Operating-System I/O**

## **11.1 Virtual File System**

The Linux VFS provides a common interface across different file-system implementations.

Applicationopen / read / write / fsyncVirtual File Systemext4XFSBtrfsNetwork file systemBlock I/ONetwork transport

Applications can use common APIs without directly implementing ext4, XFS or network storage semantics.

However, identical APIs do not guarantee identical performance or failure behavior across file systems.

## **11.2 File descriptor architecture**

A file descriptor is a process-local integer referring to an open file description.

Duplicated descriptors may share the same open file description and current file offset.

This matters for concurrent I/O.

## **11.3 Positional I/O**

Traditional reads use the current file offset:

```c
read(fd, buffer, length);
```

Positional reads specify an explicit offset:

```c
pread(fd, buffer, length, offset);
```

Similarly:

```c
pwrite(fd, buffer, length, offset);
```

Positional I/O avoids races associated with separately changing a shared file offset before reading or writing.

It does not automatically provide transactional consistency for overlapping concurrent writes.

## **11.4 Buffered read path**

Application readVFS and file systemPage cache hit?Copy cached bytes to userbufferSubmit storage I/ODevice returns dataPopulate page cacheReturn to applicationYesNo

A buffered read can complete without accessing the storage device.

Consequently, an application benchmark can report throughput much higher than the device's physical bandwidth.

It may actually be measuring RAM, page-cache access, memory copies and system-call overhead.

## **11.5 Buffered write path**

Application writeCopy data into page cacheMark pages dirtyReturn write completionBackground writeback orexplicit syncFile-system and block layerStorage controllerPersistent media whenguaranteed

Ordinary buffered `write()` completion does not generally mean the data is durable.

Dirty pages may remain in RAM until background writeback or an explicit synchronization operation.

## **11.6 Read-ahead**

Read-ahead predicts future sequential accesses and loads data before the application explicitly requests it.

For sequential scans, read-ahead can hide storage latency and increase throughput.

For random access, excessive read-ahead can waste storage bandwidth and evict useful cached pages.

Applications can provide access-pattern hints on supported systems using mechanisms such as:

```c
posix_fadvise(fd, 0, 0, POSIX_FADV_SEQUENTIAL);
```

or:

```c
posix_fadvise(fd, 0, 0, POSIX_FADV_RANDOM);
```

These are advisory interfaces, not absolute guarantees.

## **11.7 Dirty pages and writeback**

Suppose a workload generates dirty pages at 400 MiB/s while sustainable writeback is 250 MiB/s.

\\[ \frac{dD}{dt}=400-250 \\]

\\[ \boxed{\frac{dD}{dt}=150\text{ MiB/s}} \\]

If 2 GiB of additional dirty-memory capacity is available:

\\[ T=\frac{2048}{150} \\]

\\[ \boxed{T\approx13.65\text{ seconds}} \\]

After that, the kernel may throttle writers, increase reclamation pressure or otherwise change the workload's observed performance.

Short write benchmarks can therefore measure burst absorption by RAM rather than sustainable storage performance.

# **12. Buffered, Direct, Synchronous and Asynchronous I/O**

## **12.1 Four independent I/O dimensions**

A common mistake is treating buffered, direct, synchronous and asynchronous I/O as mutually exclusive categories.

They describe different properties.

| Dimension        | Alternatives                                    |
| ---------------- | ----------------------------------------------- |
| Cache path       | Buffered or direct                              |
| Completion model | Blocking or asynchronous                        |
| Durability       | Ordinary completion or synchronized persistence |
| Access pattern   | Sequential or random                            |

For example, an application can use asynchronous direct I/O with explicit durability synchronization.

## **12.2 Buffered versus direct I/O**

Direct I/O commonly bypasses the ordinary file-data page cache, subject to file-system and platform behavior.

On Linux, it is often requested through `O_DIRECT`.

Potential requirements include:

- Aligned user buffers.
- Aligned file offsets.
- Aligned transfer lengths.
- File-system support.

The required alignment varies. Modern Linux systems may expose direct-I/O alignment information through `statx()` where supported.

Direct I/O does not itself guarantee durability.

## **12.3 Blocking versus asynchronous I/O**

A blocking operation waits for its result before the calling thread continues.

An asynchronous operation allows submission and completion to be separated.

Asynchronous I/O can increase concurrency without requiring one blocked application thread for every outstanding request.

It does not make the storage media intrinsically faster.

## **12.4 Linux io_uring**

`io_uring` provides shared submission and completion rings for asynchronous operations.

ApplicationSubmission ringKernel executionFile system / deviceCompletion ring

Important concepts include submission queue entries (SQEs), completion queue entries (CQEs), registered buffers, registered files, batching, submission polling and completion polling.

The architecture can reduce system-call overhead and support efficient I/O concurrency.

However, not every operation executes without blocking internally, and not every application benefits equally.

# **13. Durability, fsync, WAL and Crash Consistency**

## **13.1 Persistence boundaries**

Consider a banking application recording a transfer.

An operation must reach the appropriate persistence domain before the application can safely make the corresponding durability promise.

## **13.2 Synchronization APIs**

| API or flag                   | General purpose                                               |
| ----------------------------- | ------------------------------------------------------------- |
| `write()`                     | Submit data through the file I/O path                         |
| `fsync()`                     | Synchronize file data and required file metadata              |
| `fdatasync()`                 | Synchronize data and metadata necessary for data retrieval    |
| `O_SYNC`                      | Request synchronized file-integrity completion                |
| `O_DSYNC`                     | Request synchronized data-integrity completion                |
| `msync(MS_SYNC)`              | Synchronize modified mapped regions                           |
| .NET `FileStream.Flush(true)` | Request flushing through intermediate file buffers to storage |

Exact guarantees depend on the OS, file system, device, virtualization layer and error handling.

## **13.3 Device flush commands and FUA**

Storage protocols provide mechanisms for controlling volatile write caches and persistence ordering.

**Flush:** requests synchronization of relevant previously submitted writes into nonvolatile storage.

**Force Unit Access (FUA):** requests the relevant write completion semantics without leaving the data only in a volatile cache, according to the protocol and device capabilities.

File systems and database engines use these mechanisms through the operating-system storage stack.

## **13.4 Power-loss protection**

Enterprise SSDs may include capacitors or other mechanisms that allow protected in-flight data and controller metadata to be persisted during sudden power loss.

PLP can improve durability predictability and synchronized-write latency.

However:

- PLP coverage differs by device.
- Firmware correctness remains important.
- A device's advertised persistence behavior must be respected by the entire storage stack.
- PLP is not a substitute for replication or backups.

## **13.5 Write-ahead logging**

WAL establishes an ordering invariant:

\\[ \boxed{ \text{Required WAL durable} \quad\text{before}\quad \text{corresponding dirty data page persisted} } \\]

A database can modify pages in RAM while recording recovery information in its log.

For a conventional fully durable commit:

StorageWALBuffer poolDatabaseBanking APIStorageWALBuffer poolDatabaseBanking APIDirty data pages may be flushed laterCommit transferModify account pagesAppend recovery and commit recordsWrite and synchronize WALPersistence completionRequired log durableCommit successful

This separates transaction commit latency from the immediate need to persist every modified data page.

## **13.6 Group commit**

Suppose one durable log synchronization takes 2 ms.

Without grouping, a strictly serial commit path supports approximately:

\\[ TPS=\frac{1000}{2}=500 \\]

If 16 transactions share each synchronization:

\\[ TPS\_{\text{ideal}}=\frac{16(1000)}2 \\]

\\[ \boxed{TPS\_{\text{ideal}}=8000} \\]

This is an upper-bound model ignoring log bandwidth, transaction execution, batching delays and contention.

Group commit improves throughput by amortizing synchronization cost across transactions.

It can also add waiting time while transactions accumulate into a group.

## **13.7 Atomic file replacement**

A common crash-consistency pattern for replacing a small file is:

```plaintext
Create temporary file in the same directory
Write complete new contents
Synchronize temporary file
Rename temporary file over target
Synchronize parent directory
```

The rename can provide atomic namespace replacement, while the synchronization steps address persistence.

This is not equivalent to a multi-file ACID transaction.

## **13.8 Torn writes and checksums**

A crash may interrupt a larger write such that only part of the intended data becomes persistent.

Database engines may protect against torn pages through mechanisms including WAL recovery, full-page images, doublewrite buffers, checksums and hardware-supported atomic-write facilities.

A checksum detects certain corruption patterns; it does not itself repair corrupted data.

## **13.9 File-system journaling versus database WAL**

| Property                       | File-system journal         | Database WAL                  |
| ------------------------------ | --------------------------- | ----------------------------- |
| Primary responsibility         | File-system consistency     | Database transaction recovery |
| Typical contents               | Metadata and sometimes data | Database recovery records     |
| Recovery scope                 | File-system structures      | Database state                |
| Business transaction awareness | No                          | Yes                           |
| Replaces database WAL          | No                          | Not applicable                |

A journaling file system can recover a structurally consistent file system while the database still requires its own recovery procedure.

# **14. File-System Implementations, Linux Block Layer and RAID**

## **14.1 Journaling file systems**

A journaling file system records recovery information before applying certain changes to their final locations.

A simplified metadata transaction proceeds as follows:

```plaintext
Prepare metadata changes
        ↓
Write journal records
        ↓
Commit journal transaction
        ↓
Apply changes to final locations
        ↓
Reclaim journal space
```

After a crash, the file system can replay committed journal transactions and handle incomplete transactions according to its recovery rules.

## **14.2 ext4 architecture**

ext4 is a widely used Linux file system.

Important features include:

| Component            | Responsibility                      |
| -------------------- | ----------------------------------- |
| Block groups         | Organize allocation and metadata    |
| Inodes               | Represent file-system objects       |
| Extent trees         | Map logical file ranges             |
| JBD2                 | Journaling subsystem                |
| Delayed allocation   | Improve allocation decisions        |
| Multiblock allocator | Allocate contiguous block ranges    |
| Metadata checksums   | Detect selected metadata corruption |

Common ext4 journaling modes include:

| Mode             | General behavior                                             |
| ---------------- | ------------------------------------------------------------ |
| `data=journal`   | Journal file data and metadata                               |
| `data=ordered`   | Order relevant data writes before associated metadata commit |
| `data=writeback` | Weaker data-ordering relationship with metadata journaling   |

These modes do not remove the need for application-level synchronization when durability is required.

## **14.3 XFS architecture**

XFS is designed for scalable file-system operations and large datasets.

Important features include allocation groups, extent-based allocation, B-tree metadata structures, metadata journaling, delayed allocation and parallel allocation mechanisms.

Allocation groups allow portions of the file system to manage allocation independently, reducing some global contention.

XFS is frequently used for large database files, analytical workloads and high-capacity storage systems.

## **14.4 NTFS architecture**

NTFS is a major Windows file system.

Its architectural components include:

| Component               | Responsibility                |
| ----------------------- | ----------------------------- |
| Master File Table (MFT) | File and directory records    |
| `$LogFile`              | File-system recovery logging  |
| `$Bitmap`               | Allocation tracking           |
| Data runs               | Map nonresident file contents |
| Security descriptors    | Access control                |
| USN journal             | File-system change tracking   |

The USN change journal is not the same as the file-system recovery log.

## **14.5 Copy-on-write file systems**

Copy-on-write file systems generally allocate new blocks for modified data rather than overwriting existing blocks immediately.

The old version can remain available while the new version is constructed and committed.

Examples include Btrfs and OpenZFS.

Potential advantages include snapshots, checksums, efficient cloning and transactional metadata updates.

Potential disadvantages include fragmentation, additional metadata writes, write amplification and interactions with database engines that already implement their own copy-on-write or logging mechanisms.

## **14.6 File-system comparison**

| Feature                     | ext4                       | XFS                        | NTFS                         | Btrfs          | OpenZFS          |
| --------------------------- | -------------------------- | -------------------------- | ---------------------------- | -------------- | ---------------- |
| Primary ecosystem           | Linux                      | Linux                      | Windows                      | Linux          | Multiple         |
| Metadata journaling         | Yes                        | Yes                        | Yes                          | CoW mechanisms | CoW mechanisms   |
| Extent-based allocation     | Yes                        | Yes                        | Data runs                    | Yes            | Block-tree model |
| Integrated snapshots        | No general native facility | No general native facility | External/platform facilities | Yes            | Yes              |
| General file-data checksums | No                         | No                         | No                           | Yes, normally  | Yes, normally    |
| Large-file support          | Yes                        | Yes                        | Yes                          | Yes            | Yes              |

The choice of file system for a banking database must consider the database vendor's support matrix, operational tooling, crash-recovery guarantees, workload characteristics and backup strategy.

## **14.7 Linux multiqueue block layer**

The Linux block layer transforms file-system I/O into block-device requests.

Simplified Linux blk-mq architecture.

Important mechanisms include BIO construction, request merging, request splitting, software submission queues, hardware dispatch contexts, request tags, scheduling and completion handling.

## **14.8 I/O schedulers**

| Scheduler     | General objective                              |
| ------------- | ---------------------------------------------- |
| `none`        | Minimal additional scheduling                  |
| `mq-deadline` | Control starvation and request ordering        |
| BFQ           | Fair bandwidth distribution and responsiveness |
| Kyber         | Manage queueing toward latency objectives      |

Availability depends on the kernel and device.

Inspect the active scheduler:

```bash
cat /sys/block/<device>/queue/scheduler
```

A scheduler suitable for mechanical disks may not be optimal for a highly parallel NVMe device.

## **14.9 RAID fundamentals**

RAID combines multiple devices to improve capacity, performance, redundancy or a combination of these properties.

For \\(N\\) equal-capacity drives of capacity \\(C\\):

| RAID                   | Usable capacity  | Typical failure tolerance        |
| ---------------------- | ---------------- | -------------------------------- |
| RAID 0                 | \\(NC\\)         | None                             |
| RAID 1, two-way mirror | \\(C\\) per pair | One drive per pair               |
| RAID 5                 | \\((N-1)C\\)     | One drive                        |
| RAID 6                 | \\((N-2)C\\)     | Two drives                       |
| RAID 10                | \\(NC/2\\)       | Depends on failed mirror members |

## **14.10 RAID write penalty**

For small random writes, simplified read-modify-write operation counts are:

| RAID        | Backend operations per logical write |
| ----------- | ------------------------------------ |
| RAID 0      | 1                                    |
| RAID 1 / 10 | 2 writes                             |
| RAID 5      | 2 reads + 2 writes                   |
| RAID 6      | 3 reads + 3 writes                   |

Full-stripe writes, caching and controller optimizations can change these penalties.

Suppose a RAID 5 array receives:

- 8,000 logical reads/s.
- 2,000 small random writes/s.

The simplified backend demand is:

\\[ IOPS\_{\text{backend}}= 8000+4(2000) \\]

\\[ \boxed{IOPS\_{\text{backend}}=16000} \\]

This is significantly higher than the 10,000 logical IOPS presented by the workload.

## **14.11 RAID is not backup**

RAID does not independently protect against accidental deletion, application-level corruption, ransomware, administrative mistakes, all controller failures or site-wide disasters.

Enterprise banking storage requires multiple independent protection layers: device redundancy, database recovery, replication, immutable backups, restore testing and disaster-recovery procedures.

# **15. Standalone Implementations and Actual Controlled Storage Experiments**

The following experiments investigate storage behavior using temporary regular files. No raw devices or existing financial data are modified.

## **15.1 Actual execution environment**

I inspected the execution environment and ran native C and Python storage experiments.

| Property                    | Actual observation           |
| --------------------------- | ---------------------------- |
| CPU architecture            | x86-64                       |
| C compiler                  | GCC available                |
| Python                      | Available                    |
| .NET SDK                    | Not found on executable path |
| Test file-system type       | Overlay                      |
| Exposed cgroup memory limit | 4 GiB                        |
| Native `O_DIRECT` reads     | Successfully executed        |
| Test dataset size           | 32 MiB per read experiment   |
| Physical storage model      | Not verified                 |
| Physical RAID configuration | Not verified                 |
| NAND type and PLP           | Not verified                 |

The overlay file system may sit above additional storage and virtualization layers.

Therefore, these results describe the observed environment's I/O behavior. They are not verified measurements of a particular physical NVMe SSD, SATA SSD or HDD.

## **15.2 Python — sequential and random I/O benchmark**

This standalone benchmark creates a fully written 32 MiB temporary file, synchronizes it and measures positional reads.

```python
import os
import tempfile
import time
import random
import statistics

FILE_SIZE = 32 * 1024 * 1024

BLOCK_SIZES = [
    4096,
    16384,
    131072
]

REPETITIONS = 3


def benchmark(fd, block_size, pattern):
    offsets = list(
        range(0, FILE_SIZE, block_size)
    )

    if pattern == "random":
        random.Random(24).shuffle(offsets)

    samples = []

    for _ in range(REPETITIONS):
        total = 0
        start = time.perf_counter()

        for offset in offsets:
            data = os.pread(
                fd,
                block_size,
                offset
            )

            total += len(data)

        elapsed = (
            time.perf_counter() - start
        )

        assert total == FILE_SIZE

        samples.append(
            total / 2**20 / elapsed
        )

    return statistics.median(samples)


with tempfile.TemporaryDirectory() as directory:
    path = os.path.join(directory, "data.bin")

    with open(path, "wb") as file:
        for _ in range(32):
            file.write(
                os.urandom(1024 * 1024)
            )

        file.flush()
        os.fsync(file.fileno())

    fd = os.open(path, os.O_RDONLY)

    try:
        for block_size in BLOCK_SIZES:
            for pattern in ("sequential", "random"):
                throughput = benchmark(
                    fd,
                    block_size,
                    pattern
                )

                print(
                    block_size,
                    pattern,
                    f"{throughput:.2f} MiB/s"
                )
    finally:
        os.close(fd)
```

### **Actual executed results**

Each reported value is the median of three traversals.

| Block size | Sequential      | Random permutation |
| ---------- | --------------- | ------------------ |
| 4 KiB      | 4,520.03 MiB/s  | 3,013.85 MiB/s     |
| 16 KiB     | 5,163.84 MiB/s  | 7,935.59 MiB/s     |
| 128 KiB    | 10,616.18 MiB/s | 3,076.07 MiB/s     |

Sequential

Random

0 MiB/s3K MiB/s6K MiB/s9K MiB/s12K MiB/s4 KiB16 KiB128 KiB

### **Interpretation**

The file was written immediately before the read experiments and fits comfortably within the exposed memory limit.

The very high buffered-read throughput is consistent with substantial caching.

The experiment does not establish that the physical device can deliver 10,616 MiB/s.

The random 16 KiB result exceeding the sequential result also illustrates why short cached benchmarks must not be interpreted as universal storage rankings. Scheduling, cache state, measurement duration and execution variability were not fully controlled.

## **15.3 Native C — buffered versus direct I/O**

The native experiment uses aligned memory and `O_DIRECT` to compare ordinary buffered reads with direct-I/O requests.

```c
#define _GNU_SOURCE

#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

#define FILE_SIZE (32UL * 1024 * 1024)
#define MAX_BLOCK (128UL * 1024)

static double now(void)
{
    struct timespec t;

    clock_gettime(
        CLOCK_MONOTONIC,
        &t
    );

    return t.tv_sec + t.tv_nsec * 1e-9;
}

int main(void)
{
    char path[] = "./storage-lab-XXXXXX";

    int fd = mkstemp(path);

    if (fd < 0)
    {
        perror("mkstemp");
        return 1;
    }

    void *buffer = NULL;

    if (posix_memalign(
            &buffer, 4096, MAX_BLOCK) != 0)
    {
        close(fd);
        unlink(path);
        return 1;
    }

    memset(buffer, 37, MAX_BLOCK);

    for (size_t i = 0;
         i < FILE_SIZE / MAX_BLOCK;
         i++)
    {
        if (write(fd, buffer, MAX_BLOCK)
            != MAX_BLOCK)
        {
            perror("write");
            goto cleanup;
        }
    }

    if (fsync(fd) != 0)
    {
        perror("fsync");
        goto cleanup;
    }

    close(fd);
    fd = -1;

    size_t sizes[] = {
        4096,
        16384,
        131072
    };

    for (int direct = 0;
         direct < 2;
         direct++)
    {
        fd = open(
            path,
            O_RDONLY |
            (direct ? O_DIRECT : 0)
        );

        if (fd < 0)
        {
            perror("open");
            continue;
        }

        for (int k = 0; k < 3; k++)
        {
            size_t block = sizes[k];
            size_t count = FILE_SIZE / block;

            for (int permuted = 0;
                 permuted < 2;
                 permuted++)
            {
                double start = now();

                size_t completed = 0;

                for (size_t i = 0;
                     i < count;
                     i++)
                {
                    size_t index = permuted
                        ? (i * 7919) % count
                        : i;

                    ssize_t result = pread(
                        fd,
                        buffer,
                        block,
                        (off_t)(index * block)
                    );

                    if (result != (ssize_t)block)
                    {
                        perror("pread");
                        break;
                    }

                    completed += result;
                }

                double elapsed = now() - start;

                if (completed == FILE_SIZE)
                {
                    printf(
                        "direct=%d "
                        "block=%zu "
                        "permuted=%d "
                        "MiB/s=%.2f\n",
                        direct,
                        block,
                        permuted,
                        completed /
                            1048576.0 /
                            elapsed
                    );
                }
            }
        }

        close(fd);
        fd = -1;
    }

cleanup:
    if (fd >= 0)
        close(fd);

    unlink(path);
    free(buffer);

    return 0;
}
```

Compile and run on Linux:

```bash
gcc -O2 -Wall storage_lab.c -o storage_lab

./storage_lab
```

The permuted traversal uses a deterministic modular stride. Because the tested block counts are powers of two and 7,919 is odd, each block is visited once.

It is not an independently sampled uniform random workload.

### **Actual native measurements**

I compiled and executed an equivalent native implementation for all 12 configurations.

| Block size | Access pattern | Buffered       | Direct       |
| ---------- | -------------- | -------------- | ------------ |
| 4 KiB      | Sequential     | 5,047.29 MiB/s | 5.05 MiB/s   |
| 4 KiB      | Permuted       | 1,050.04 MiB/s | 8.21 MiB/s   |
| 16 KiB     | Sequential     | 1,817.18 MiB/s | 37.17 MiB/s  |
| 16 KiB     | Permuted       | 1,967.79 MiB/s | 36.86 MiB/s  |
| 128 KiB    | Sequential     | 2,165.11 MiB/s | 219.61 MiB/s |
| 128 KiB    | Permuted       | 1,520.87 MiB/s | 222.33 MiB/s |

Sequential direct I/O

Permuted direct I/O

0 MiB/s60 MiB/s120 MiB/s180 MiB/s240 MiB/s4 KiB16 KiB128 KiB

The direct-I/O measurements demonstrate a substantial block-size effect.

## **15.4 Deriving IOPS and mean operation time from actual measurements**

The native benchmark issues one blocking read at a time.

Therefore, its throughput can be converted into application-observed operation rates:

\\[ IOPS=\frac{B\_{\text{MiB/s}}\times1024}{S\_{\text{KiB}}} \\]

And the amortized elapsed time per operation:

\\[ T\_{\text{ms}}=\frac{1000}{IOPS} \\]

Using the measured sequential direct-I/O results:

| Block size | Throughput   | Derived IOPS | Amortized time/op |
| ---------- | ------------ | ------------ | ----------------- |
| 4 KiB      | 5.05 MiB/s   | 1,293        | 0.774 ms          |
| 16 KiB     | 37.17 MiB/s  | 2,379        | 0.420 ms          |
| 128 KiB    | 219.61 MiB/s | 1,757        | 0.569 ms          |

The 128 KiB workload delivers approximately:

\\[ \frac{219.61}{5.05}\approx43.49 \\]

times the throughput of the 4 KiB workload.

4 KiB sequential direct read

# **5.05 MiB/s**

Approximately 1,293 operations/s

128 KiB sequential direct read

# **219.61 MiB/s**

Approximately 1,757 operations/s

The improvement is primarily associated with transferring more bytes per operation, although the measured operation rates also differ.

These derived times include system calls, software overhead, scheduling and storage-path behavior. They are not isolated NAND service latencies.

## **15.5 Python — concurrent I/O experiment**

The following experiment compares one worker with four workers using positional reads.

```python
import os
import random
import time
from concurrent.futures import ThreadPoolExecutor


def concurrent_read(path, workers):
    block = 4096
    size = os.path.getsize(path)

    offsets = list(
        range(0, size, block)
    )

    random.Random(24).shuffle(offsets)

    partitions = [
        offsets[i::workers]
        for i in range(workers)
    ]

    fd = os.open(path, os.O_RDONLY)

    def read_partition(partition):
        return sum(
            len(os.pread(fd, block, offset))
            for offset in partition
        )

    try:
        start = time.perf_counter()

        with ThreadPoolExecutor(
            max_workers=workers
        ) as executor:
            total = sum(
                executor.map(
                    read_partition,
                    partitions
                )
            )

        elapsed = (
            time.perf_counter() - start
        )

        assert total == size

        return total / 2**20 / elapsed

    finally:
        os.close(fd)
```

Use this function with the temporary 32 MiB file from Section 15.2 before its temporary directory is removed.

### **Actual executed results**

| Worker count | Buffered random-read throughput |
| ------------ | ------------------------------- |
| 1            | 1,134.32 MiB/s                  |
| 4            | 789.80 MiB/s                    |

Four workers achieved approximately 69.6% of the one-worker throughput.

This is a thread-based concurrent I/O experiment, not a native `io_uring` experiment.

The results include executor startup, Python runtime overhead, scheduling, system calls and caching. The workload was too small and insufficiently replicated to establish a general concurrency-scaling curve.

Nevertheless, it demonstrates that increasing concurrency does not necessarily increase useful throughput.

## **15.6 Python — WAL synchronization and group-commit experiment**

The following standalone program writes 256 records of 4 KiB each.

Total data written per configuration:

\\[ 256(4096)=1\text{ MiB} \\]

The synchronization frequency changes while the logical write volume remains constant.

```python
import os
import tempfile
import time
import statistics

RECORD_SIZE = 4096
RECORD_COUNT = 256

record = b"x" * RECORD_SIZE


def run(path, batch_size):
    fd = os.open(
        path,
        os.O_CREAT |
        os.O_TRUNC |
        os.O_WRONLY,
        0o600
    )

    sync_times = []

    try:
        start = time.perf_counter()

        for i in range(RECORD_COUNT):
            written = os.write(fd, record)

            assert written == RECORD_SIZE

            if (i + 1) % batch_size == 0:
                sync_start = time.perf_counter()

                os.fsync(fd)

                sync_times.append(
                    (time.perf_counter()
                     - sync_start) * 1000
                )

        if RECORD_COUNT % batch_size:
            sync_start = time.perf_counter()

            os.fsync(fd)

            sync_times.append(
                (time.perf_counter()
                 - sync_start) * 1000
            )

        elapsed = (
            time.perf_counter() - start
        )

        print({
            "batch_size": batch_size,
            "sync_count": len(sync_times),
            "elapsed_ms": elapsed * 1000,
            "median_sync_ms":
                statistics.median(sync_times),
            "max_sync_ms": max(sync_times),
            "records_per_second":
                RECORD_COUNT / elapsed
        })

    finally:
        os.close(fd)


with tempfile.TemporaryDirectory() as directory:
    path = os.path.join(directory, "wal.bin")

    for batch_size in (1, 16, 256):
        run(path, batch_size)
```

### **Actual executed results**

| Records per sync | Sync calls | Total elapsed | Median sync | Maximum sync |
| ---------------- | ---------- | ------------- | ----------- | ------------ |
| 1                | 256        | 658.362 ms    | 1.988 ms    | 13.955 ms    |
| 16               | 16         | 17.578 ms     | 0.898 ms    | 2.799 ms     |
| 256              | 1          | 3.012 ms      | 1.575 ms    | 1.575 ms     |

0 ms200 ms400 ms600 ms800 msSync every recordSync every 16Sync every 256

Derived record-processing rates:

| Records per sync | Records/s | Relative throughput |
| ---------------- | --------- | ------------------- |
| 1                | 389       | 1×                  |
| 16               | 14,564    | 37.45×              |
| 256              | 84,993    | 218.58×             |

The synchronization calls returned successfully in the executed experiment.

However, no power-loss or crash-recovery experiment was performed. The results measure synchronization API behavior and timing, not independently verified physical persistence.

## **15.7 Understanding the group-commit result**

The batch-16 configuration reduced the number of synchronization calls by:

\\[ \frac{256}{16}=16 \\]

Yet the measured total elapsed time improved by approximately 37.45 times.

This is possible because individual synchronization costs were not constant across configurations.

Other factors include file-system behavior, writeback, allocation, scheduling and the state of the underlying storage stack.

The batch-256 configuration is not necessarily suitable for an online banking service.

At 400 transaction arrivals per second, accumulating 256 transactions takes approximately:

\\[ \frac{256}{400}=0.64\text{ seconds} \\]

A batch-only policy could therefore violate a 300 ms transaction latency objective.

A production group-commit design normally combines maximum batch size with maximum waiting time.

## **15.8 C# — asynchronous positional file reads**

Create a standalone console application:

```bash
dotnet new console -n StorageReadLab

cd StorageReadLab
```

Replace `Program.cs`:

```csharp
using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using Microsoft.Win32.SafeHandles;

const int BlockSize = 4096;
const int FileSize = 32 * 1024 * 1024;

string path = Path.Combine(
    Path.GetTempPath(),
    $"storage-{Guid.NewGuid():N}.bin"
);

try
{
    byte[] initial = new byte[1024 * 1024];

    new Random(24).NextBytes(initial);

    using (var stream = new FileStream(
        path,
        FileMode.CreateNew,
        FileAccess.Write))
    {
        for (int i = 0;
             i < FileSize / initial.Length;
             i++)
        {
            stream.Write(initial);
        }

        stream.Flush(flushToDisk: true);
    }

    using SafeFileHandle handle =
        File.OpenHandle(
            path,
            FileMode.Open,
            FileAccess.Read,
            FileShare.Read,
            FileOptions.Asynchronous
        );

    int blocks = FileSize / BlockSize;

    foreach (int workers in new[] { 1, 4, 16 })
    {
        var sw = Stopwatch.StartNew();

        Task<long>[] tasks =
            Enumerable.Range(0, workers)
                .Select(worker => ReadPartition(
                    handle,
                    worker,
                    workers,
                    blocks))
                .ToArray();

        long[] totals =
            await Task.WhenAll(tasks);

        sw.Stop();

        long bytes = totals.Sum();

        if (bytes != FileSize)
            throw new Exception("Short read");

        double seconds =
            sw.Elapsed.TotalSeconds;

        Console.WriteLine(
            $"Workers: {workers}, " +
            $"MiB/s: {bytes / 1048576.0 / seconds:F2}, " +
            $"IOPS: {blocks / seconds:F2}"
        );
    }
}
finally
{
    File.Delete(path);
}

static async Task<long> ReadPartition(
    SafeFileHandle handle,
    int worker,
    int workers,
    int blocks)
{
    const int Size = 4096;

    byte[] buffer = new byte[Size];

    long total = 0;

    for (int i = worker;
         i < blocks;
         i += workers)
    {
        long offset = (long)i * Size;

        int received = 0;

        while (received < Size)
        {
            int n = await RandomAccess.ReadAsync(
                handle,
                buffer.AsMemory(received),
                offset + received
            );

            if (n == 0)
                throw new EndOfStreamException();

            received += n;
        }

        total += received;
    }

    return total;
}
```

Run:

```bash
dotnet run -c Release
```

This program bounds the number of logical concurrent read operations using the worker count.

The underlying runtime may use different mechanisms depending on the OS and file-handle implementation. An asynchronous .NET API does not necessarily imply native hardware queueing or `io_uring`.

## **15.9 C# — synchronized financial journal batching**

```csharp
using System;
using System.Diagnostics;
using System.IO;
using System.Buffers.Binary;

const int RecordSize = 32;
const int RecordCount = 100_000;
const int BatchSize = 128;

string path = Path.Combine(
    Path.GetTempPath(),
    $"journal-{Guid.NewGuid():N}.bin"
);

try
{
    long expected = 0;

    var sw = Stopwatch.StartNew();

    using (var stream = new FileStream(
        path,
        FileMode.CreateNew,
        FileAccess.Write))
    {
        byte[] record = new byte[RecordSize];

        for (int i = 0; i < RecordCount; i++)
        {
            long transactionId = i + 1;
            long accountId = i % 10_000;
            long amountCents = i % 50_000;

            BinaryPrimitives.WriteInt64LittleEndian(
                record.AsSpan(0, 8),
                transactionId
            );

            BinaryPrimitives.WriteInt64LittleEndian(
                record.AsSpan(8, 8),
                accountId
            );

            BinaryPrimitives.WriteInt64LittleEndian(
                record.AsSpan(16, 8),
                amountCents
            );

            BinaryPrimitives.WriteInt64LittleEndian(
                record.AsSpan(24, 8),
                1
            );

            stream.Write(record);

            expected = checked(
                expected + amountCents
            );

            if ((i + 1) % BatchSize == 0)
            {
                stream.Flush(
                    flushToDisk: true
                );
            }
        }

        stream.Flush(flushToDisk: true);
    }

    sw.Stop();

    long actual = 0;

    using (var stream = File.OpenRead(path))
    {
        byte[] record = new byte[RecordSize];

        for (int i = 0; i < RecordCount; i++)
        {
            stream.ReadExactly(record);

            long amount =
                BinaryPrimitives
                    .ReadInt64LittleEndian(
                        record.AsSpan(16, 8)
                    );

            actual = checked(actual + amount);
        }

        if (stream.Position != stream.Length)
            throw new Exception("Unexpected data");
    }

    if (expected != actual)
        throw new Exception("Incorrect total");

    Console.WriteLine($"Total: {actual}");
    Console.WriteLine(
        $"Write time: {sw.Elapsed.TotalMilliseconds:F2} ms"
    );
}
finally
{
    File.Delete(path);
}
```

This demonstrates fixed-size binary records, explicit byte ordering, synchronized batching and financial result equivalence.

It is not a production transaction journal. It lacks transaction framing, checksums, concurrency control, idempotency, recovery of partial records and replicated commit semantics.

Both C# examples are supplied for local execution and were not compiled or executed here because the .NET SDK was unavailable.

# **16. Complete Enterprise Banking Storage Performance and Capacity Case Study**

## **16.1 Banking reference architecture**

We continue with the 2,000 RPS banking workload used in Lessons 015–023, extending the CPU and memory capacity models into persistent storage.

All figures in this case study are illustrative engineering assumptions, not production banking measurements.

## **16.2 Workload definition**

| Operation       | Throughput    | Mean latency            | App CPU demand             |
| --------------- | ------------- | ----------------------- | -------------------------- |
| Balance inquiry | 1,400 RPS     | 20 ms                   | 2 ms                       |
| Transfer        | 400 TPS       | 100 ms                  | 8 ms                       |
| Statement       | 200 RPS       | 200 ms                  | 12 ms                      |
| **Total**       | **2,000 RPS** | **54 ms weighted mean** | **4.2 ms weighted demand** |

Existing resource assumptions:

| Resource                        | Provisioned capacity |
| ------------------------------- | -------------------- |
| Application CPU                 | 24 cores             |
| Application instances           | 3                    |
| Memory per application instance | 8 GiB                |
| Database CPU                    | 16 cores             |
| Database RAM                    | 128 GiB              |
| Database buffer pool            | 80 GiB               |
| Data storage capacity           | 12,000 IOPS          |
| Log write capacity              | 20 MiB/s             |

The data-storage IOPS capacity is assumed to be sustainable for the relevant workload mix, rather than a manufacturer peak specification.

## **16.3 Database logical page accesses**

Assume an 8 KiB database page and the following logical read demands.

| Operation       | Logical page reads/request | Logical reads/s |
| --------------- | -------------------------- | --------------- |
| Balance inquiry | 20                         | 28,000          |
| Transfer        | 40                         | 16,000          |
| Statement       | 120                        | 24,000          |
| **Total**       | —                          | **68,000**      |

The logical database read bandwidth is:

\\[ B\_{\text{logical}}= 68000(8\text{ KiB}) \\]

\\[ \boxed{B\_{\text{logical}}=531.25\text{ MiB/s}} \\]

Most of these accesses may be satisfied by the database buffer pool.

Logical page access is not the same as physical storage I/O.

## **16.4 Buffer-pool hit ratio and physical reads**

Assume the following class-specific hit ratios.

| Operation       | Hit ratio | Misses/s  |
| --------------- | --------- | --------- |
| Balance inquiry | 98%       | 560       |
| Transfer        | 95%       | 800       |
| Statement       | 85%       | 3,600     |
| **Total**       | —         | **4,960** |

Weighted hit ratio:

\\[ H=1-\frac{4960}{68000} \\]

\\[ \boxed{H=92.706\\%} \\]

Assuming one 8 KiB device-level read per miss and no additional merging, read-ahead or OS-cache hits:

\\[ IOPS\_{\text{read}}=4960 \\]

Physical read bandwidth:

\\[ B\_{\text{read}}= \frac{4960(8)}{1024} \\]

\\[ \boxed{B\_{\text{read}}=38.75\text{ MiB/s}} \\]

Statement processing accounts for:

\\[ \frac{3600}{4960}=72.58\\% \\]

of the modeled physical reads, despite representing only 10% of request throughput.

Balance inquiry

Statement

Transfer

This illustrates why workload composition matters more than aggregate RPS alone.

## **16.5 Database dirty-page writes**

Assume each transfer produces an average of 3.6 effective 8 KiB data-page writes after buffer-pool coalescing and background flushing.

\\[ IOPS\_{\text{write}}=400(3.6) \\]

\\[ \boxed{IOPS\_{\text{write}}=1440} \\]

Write bandwidth:

\\[ B\_{\text{write}}= \frac{1440(8)}{1024} \\]

\\[ \boxed{B\_{\text{write}}=11.25\text{ MiB/s}} \\]

Total data-storage demand:

\\[ IOPS\_{\text{data}}=4960+1440 \\]

\\[ \boxed{IOPS\_{\text{data}}=6400} \\]

Total data bandwidth:

\\[ B\_{\text{data}}=38.75+11.25 \\]

\\[ \boxed{B\_{\text{data}}=50\text{ MiB/s}} \\]

This deliberately reconciles with the 6,400 IOPS storage baseline established in the earlier capacity lessons.

## **16.6 Data-storage utilization**

For a sustainable mixed-workload capacity of 12,000 IOPS:

\\[ U\_{\text{IOPS}}= \frac{6400}{12000} \\]

\\[ \boxed{U\_{\text{IOPS}}=53.33\\%} \\]

Assuming an illustrative bandwidth capacity of 500 MiB/s:

\\[ U_B=\frac{50}{500}=10\\% \\]

IOPS capacity

53.3%

6,400 / 12,000 IOPS

Bandwidth capacity

10.0%

50 / 500 MiB/s

The workload is much closer to its IOPS constraint than its bandwidth constraint.

Purchasing storage based only on advertised sequential GB/s would therefore be insufficient.

## **16.7 Buffer-pool degradation scenario**

Suppose memory pressure reduces the aggregate hit ratio to 85%, while logical read demand remains unchanged.

\\[ IOPS'\_{\text{read}}= 68000(1-0.85) \\]

\\[ =10200 \\]

Adding data writes:

\\[ IOPS'\_{\text{total}}=10200+1440 \\]

\\[ \boxed{IOPS'\_{\text{total}}=11640} \\]

Storage utilization becomes:

\\[ U'=\frac{11640}{12000}=97\\% \\]

| Buffer-pool hit ratio | Data IOPS | IOPS utilization |
| --------------------- | --------- | ---------------- |
| 99%                   | 2,120     | 17.7%            |
| 95%                   | 4,840     | 40.3%            |
| 92.706%               | 6,400     | 53.3%            |
| 90%                   | 8,240     | 68.7%            |
| 85%                   | 11,640    | 97.0%            |
| 80%                   | 15,040    | 125.3%           |

Data-storage demandStorage capacity

0 IOPS4.5K IOPS9K IOPS13.5K IOPS18K IOPS8085909599

A relatively modest reduction in cache hit ratio can move the storage system from healthy operation to near saturation.

This directly connects Lesson 023's RAM capacity planning with storage engineering.

## **16.8 Deriving the minimum buffer-pool hit ratio**

Let:

- \\(L\\): logical page reads/s.
- \\(H\\): cache hit ratio.
- \\(W\\): effective data writes/s.
- \\(C\\): storage IOPS capacity.
- \\(u\\): planning utilization target.

The constraint is:

\\[ L(1-H)+W\le uC \\]

Rearranging:

\\[ 1-H\le\frac{uC-W}{L} \\]

\\[ \boxed{ H\_{\min}=1-\frac{uC-W}{L} } \\]

At a 70% storage planning target:

\\[ H\_{\min}= 1-\frac{0.7(12000)-1440}{68000} \\]

\\[ \boxed{H\_{\min}\approx89.765\\%} \\]

The baseline hit ratio of 92.706% provides approximately 2.94 percentage points of modeled hit-ratio headroom before the selected IOPS planning threshold.

This is not a guarantee that allocating a particular amount of additional RAM will produce a specific hit ratio. That relationship must be measured from the workload's page-reference distribution.

## **16.9 Transaction-log bandwidth**

Assume each transfer generates 8 KiB of WAL.

\\[ B\_{\text{WAL}}=400(8\text{ KiB}) \\]

\\[ \boxed{B\_{\text{WAL}}=3.125\text{ MiB/s}} \\]

At 20 MiB/s sustainable log capacity:

\\[ U\_{\text{WAL}}=\frac{3.125}{20} \\]

\\[ \boxed{U\_{\text{WAL}}=15.625\\%} \\]

However, low log bandwidth utilization does not guarantee low transaction commit latency.

Durable synchronization latency is a separate constraint.

## **16.10 Log synchronization capacity**

Assume one serial log synchronization takes 2 ms on average.

For 400 commits/s without grouping:

\\[ \rho=400(0.002)=0.8 \\]

Under a simplified M/M/1 model:

\\[ E[R]=\frac{0.002}{1-0.8} \\]

\\[ \boxed{E[R]=10\text{ ms}} \\]

The modeled p99 is:

\\[ R\_{99}= \frac{-\ln(0.01)}{500-400} \\]

\\[ \boxed{R\_{99}\approx46.05\text{ ms}} \\]

Thus the log path can experience substantial queueing even while using only 15.625% of its byte-throughput capacity.

## **16.11 Group-commit planning**

Assume a maximum batch size of eight transactions and a maximum collection window of 5 ms.

At 400 TPS, the expected number of arrivals during a 5 ms window is:

\\[ E[N]=400(0.005)=2 \\]

The actual group size depends on the batching algorithm, arrival process, synchronization overlap and whether a group begins with an already waiting transaction.

It is incorrect to assume that every synchronization will contain eight transactions.

Production design must measure:

| Metric                           | Purpose                      |
| -------------------------------- | ---------------------------- |
| Transactions per synchronization | Actual batching efficiency   |
| WAL bytes per synchronization    | Log bandwidth demand         |
| Batch collection delay           | Additional commit waiting    |
| Synchronization p99              | Tail durability latency      |
| Pending commits                  | Queue saturation             |
| Commit acknowledgment latency    | Customer-visible performance |

## **16.12 Database I/O queue depth**

Suppose the data storage observes:

- 4,960 reads/s at 0.5 ms mean latency.
- 1,440 writes/s at 1 ms mean latency.

By Little's Law:

\\[ QD\_{\text{read}}= 4960(0.0005)=2.48 \\]

\\[ QD\_{\text{write}}= 1440(0.001)=1.44 \\]

\\[ \boxed{QD\_{\text{total}}=3.92} \\]

Under an overload scenario, if mean read latency becomes 5 ms and write latency becomes 10 ms at unchanged completed throughput:

\\[ QD'=4960(0.005)+1440(0.01) \\]

\\[ \boxed{QD'=39.2} \\]

A tenfold latency increase implies a tenfold increase in outstanding operations for the same stable throughput.

This also increases the amount of retained I/O buffers and application state.

## **16.13 Storage tail-latency amplification**

Suppose a statement request requires 18 physical page reads, corresponding to the illustrative average statement miss demand.

Assume each read independently has a 1% probability of taking longer than 10 ms.

The probability that at least one read exceeds 10 ms is:

\\[ P=1-(1-0.01)^{18} \\]

\\[ \boxed{P\approx16.55\\%} \\]

| Physical reads per request | Probability of at least one slow read |
| -------------------------- | ------------------------------------- |
| 1                          | 1.00%                                 |
| 4                          | 3.94%                                 |
| 8                          | 7.73%                                 |
| 18                         | 16.55%                                |
| 32                         | 27.50%                                |
| 100                        | 63.40%                                |

For parallel reads, this affects the maximum completion time. For sequential reads, cumulative service time also matters.

Real storage delays may be correlated because requests share the same device, firmware and queues. The independent model can therefore differ substantially from production behavior.

## **16.14 Storage write amplification and endurance**

At continuous peak workload, data-page writes are:

\\[ 11.25\text{ MiB/s} \\]

Daily host-write volume:

\\[ W\_{\text{data}}= 11.25(2^{20})(86400) \\]

\\[ \boxed{W\_{\text{data}}\approx1.0192\text{ TB/day}} \\]

Daily WAL writes:

\\[ W\_{\text{WAL}}= 3.125(2^{20})(86400) \\]

\\[ \boxed{W\_{\text{WAL}}\approx0.2831\text{ TB/day}} \\]

Combined:

\\[ \boxed{W\_{\text{host}}\approx1.3023\text{ TB/day}} \\]

This assumes peak throughput for all 24 hours and excludes additional file-system metadata, maintenance and other writes.

For an illustrative 3.84 TB, 1 DWPD drive:

\\[ DWPD\_{\text{workload}}= \frac{1.3023}{3.84} \\]

\\[ \boxed{DWPD\_{\text{workload}}\approx0.339} \\]

Five-year host-write volume:

\\[ 1.3023(365)(5)\approx2376.6\text{ TB} \\]

Against a 7,008 TBW rating:

\\[ \boxed{\text{Rated budget consumption}\approx33.9\\%} \\]

If internal WAF is 1.8:

\\[ W\_{\text{NAND}}= 1.3023(1.8) \\]

\\[ \boxed{W\_{\text{NAND}}\approx2.344\text{ TB/day}} \\]

The NAND-write estimate is separate from the host-rated endurance comparison.

## **16.15 RAID and replication write demand**

Suppose the data volume uses RAID 10 with two-way mirroring.

Logical data writes:

\\[ 1440\text{ writes/s} \\]

Simplified backend write demand:

\\[ 1440(2)=2880 \\]

Adding reads:

\\[ IOPS\_{\text{backend}}= 4960+2880 \\]

\\[ \boxed{IOPS\_{\text{backend}}=7840} \\]

For four evenly loaded drives:

\\[ IOPS\_{\text{per drive}}\approx1960 \\]

Actual load balancing and read distribution depend on the RAID implementation.

For one primary and two database replicas, aggregate WAL transmission payload from the primary, assuming direct fan-out to both replicas, is:

\\[ B\_{\text{network}}= 2(3.125)=6.25\text{ MiB/s} \\]

This excludes protocol overhead, compression, retransmissions and other replication traffic.

Each replica also incurs its own storage and replay demand.

## **16.16 Backup and analytical scan capacity**

Suppose the banking database contains 2 TiB of data.

At a sustained backup read rate of 200 MiB/s:

\\[ T\_{\text{backup}}= \frac{2(1024)(1024)}{200} \\]

\\[ =10485.76\text{ seconds} \\]

\\[ \boxed{T\_{\text{backup}}\approx2.91\text{ hours}} \\]

At 400 MiB/s:

\\[ T\approx1.46\text{ hours} \\]

However, backup bandwidth is not free.

With a 500 MiB/s shared storage bandwidth capacity:

| Workload        | Bandwidth     |
| --------------- | ------------- |
| Online database | 50 MiB/s      |
| Backup          | 200 MiB/s     |
| Analytical scan | 150 MiB/s     |
| **Total**       | **400 MiB/s** |

\\[ U_B=\frac{400}{500}=80\\% \\]

The 70% planning threshold is exceeded.

If backup and analytical scans use 128 KiB device requests, their additional IOPS are:

\\[ IOPS\_{\text{backup}}= \frac{200(1024)}{128}=1600 \\]

\\[ IOPS\_{\text{analytics}}= \frac{150(1024)}{128}=1200 \\]

Combined modeled IOPS:

\\[ 6400+1600+1200=9200 \\]

\\[ U\_{\text{IOPS}}=76.67\\% \\]

Both IOPS and bandwidth targets are exceeded.

The assumption that the same IOPS ceiling applies across mixed request sizes is a simplified planning model. Production testing must characterize the actual mixed-workload performance envelope.

## **16.17 Storage backlog drainage**

Suppose an incident produces a 60 GiB dirty-page or replication backlog.

Normal incoming write demand is 40 MiB/s, while recovery processing can sustain 100 MiB/s.

Net drainage rate:

\\[ D=100-40=60\text{ MiB/s} \\]

Drainage time:

\\[ T=\frac{60(1024)}{60} \\]

\\[ \boxed{T=1024\text{ seconds}\approx17.07\text{ minutes}} \\]

If normal workload increases to 90 MiB/s:

\\[ D=100-90=10\text{ MiB/s} \\]

\\[ T=\frac{61440}{10} \\]

\\[ \boxed{T=102.4\text{ minutes}} \\]

If incoming demand equals or exceeds recovery capacity, the backlog cannot drain under the assumed operating conditions.

## **16.18 Combined CPU-memory-storage capacity planning**

Using the previous lessons' resource baseline:

| Resource                        | Baseline demand | Capacity  | Utilization |
| ------------------------------- | --------------- | --------- | ----------- |
| Application CPU                 | 8.4 cores       | 24 cores  | 35.0%       |
| Database CPU                    | 5.8 cores       | 16 cores  | 36.25%      |
| Application memory per instance | 4.419 GiB       | 8 GiB     | 55.24%      |
| Database connections            | 43.2 mean       | 180       | 24.0%       |
| Data-storage IOPS               | 6,400           | 12,000    | 53.33%      |
| Data bandwidth                  | 50 MiB/s        | 500 MiB/s | 10.0%       |
| WAL bandwidth                   | 3.125 MiB/s     | 20 MiB/s  | 15.625%     |
| Messaging                       | 800/s           | 2,000/s   | 40.0%       |

Application CPU

35.0%

Database CPU

36.3%

Application memory

55.2%

Database connections

24.0%

Storage IOPS

53.3%

Storage bandwidth

10.0%

WAL bandwidth

15.6%

Messaging

40.0%

Orange marker: illustrative 70% planning target.

Assuming unchanged workload mix, service demand, cache hit ratio and linear resource scaling where applicable:

\\[ X\_{\text{capacity}}= X\_{\text{baseline}} \frac{U\_{\text{target}}}{U\_{\text{baseline}}} \\]

| Resource             | Capacity at 70% target |
| -------------------- | ---------------------- |
| Application CPU      | 4,000 RPS              |
| Database CPU         | 3,862 RPS              |
| Database connections | 5,833 RPS              |
| Data-storage IOPS    | 2,625 RPS              |
| Data bandwidth       | 14,000 RPS             |
| WAL bandwidth        | 8,960 RPS              |
| Messaging            | 3,500 RPS              |

The storage IOPS constraint is the most restrictive of these linear throughput bounds.

\\[ \boxed{X\_{\text{modeled}}\le2625\text{ RPS}} \\]

The application-memory constraint is not included in this linear table because much of the application memory budget is fixed or cache-dependent rather than proportional to throughput. It requires the separate memory model from Lesson 023.

The 2,625 RPS estimate also excludes nonlinear latency, log synchronization, external payment dependencies and other bottlenecks. It is a planning bound, not an end-to-end capacity guarantee.

## **16.19 Interactive banking storage capacity planner**

Banking workload

2,000 RPS

Database buffer-pool hit ratio92.71%

Storage IOPS capacity12,000

Backup read bandwidth

0 MiB/s

Analytical scan bandwidth

0 MiB/s

Available application instances

12345

Data-storage demand

# **6,400**

IOPS

Data bandwidth

# **50.0**

MiB/s

Physical page reads

# **4,960/s**

WAL bandwidth

# **3.13 MiB/s**

Application CPU

35.0%

Database CPU

36.3%

Data-storage IOPS

53.3%

Data bandwidth

10.0%

WAL bandwidth

15.6%

All displayed resources remain within the selected planning target.

Assumes 8 KiB database I/O, 128 KiB backup and analytical requests, fixed workload mix, 500 MiB/s data bandwidth and 20 MiB/s WAL capacity. It does not model changing device latency or guarantee feasible steady-state throughput.Reset banking baseline

## **16.20 Banking storage failure and cascading overload**

Backup or checkpointincreases I/OStorage queue depth risesDatabase page reads slowdownTransactions hold resourceslongerConnection and lock queuesgrowApplication latency increasesMore in-flight requests andretriesApplication memory pressureGC, reclaim or cachereductionAdditional database andstorage demandWAL synchronization delaysTransfer commit latencyincreases

Preventing this failure requires coordinated resource management rather than isolated disk tuning.

| Control                                   | Engineering purpose                      |
| ----------------------------------------- | ---------------------------------------- |
| Separate data and log performance domains | Reduce interference with durable commits |
| Bound analytical concurrency              | Protect transactional I/O                |
| Throttle backups                          | Preserve foreground latency              |
| Maintain buffer-pool headroom             | Prevent excessive physical reads         |
| Limit retries                             | Prevent demand amplification             |
| Bound application concurrency             | Control retained memory                  |
| Monitor WAL synchronization latency       | Protect commit SLOs                      |
| Maintain redundant storage                | Survive covered device failures          |
| Verify recovery procedures                | Preserve financial durability            |

Separate logical volumes do not necessarily provide physical isolation. They may share a controller, storage array, cloud throughput quota or physical device.

# **17. Practical Laboratories**

The following laboratories extend the executed experiments into a more rigorous storage-engineering investigation.

They are proposed local experiments, not additional measurements claimed from this lesson.

## **Laboratory 024.1 — Inspect the storage stack**

On Linux:

```bash
lsblk -o NAME,TYPE,SIZE,ROTA,TRAN,MODEL

lsblk -o NAME,LOG-SEC,PHY-SEC,MIN-IO,OPT-IO

findmnt

df -hT

cat /proc/mounts
```

Investigate the block-device queue:

```bash
cat /sys/block/<device>/queue/logical_block_size

cat /sys/block/<device>/queue/physical_block_size

cat /sys/block/<device>/queue/rotational

cat /sys/block/<device>/queue/scheduler

cat /sys/block/<device>/queue/nr_requests

cat /sys/block/<device>/queue/read_ahead_kb
```

In virtualized environments, these values may describe a virtual device rather than the underlying physical media.

## **Laboratory 024.2 — fio sequential and random reads**

`fio` is a widely used storage workload generator.

Use a dedicated temporary test directory with sufficient free space. Do not target a raw device, existing database file or production volume.

Prepare a test file:

```bash
mkdir -p ./storage-lab

fio \
  --name=prepare \
  --filename=./storage-lab/test.bin \
  --size=512M \
  --rw=write \
  --bs=1M \
  --ioengine=psync \
  --direct=1 \
  --end_fsync=1
```

Sequential read:

```bash
fio \
  --name=sequential-read \
  --filename=./storage-lab/test.bin \
  --size=512M \
  --rw=read \
  --bs=128k \
  --ioengine=psync \
  --direct=1 \
  --readonly \
  --time_based=1 \
  --runtime=30 \
  --ramp_time=5 \
  --group_reporting
```

Random read:

```bash
fio \
  --name=random-read \
  --filename=./storage-lab/test.bin \
  --size=512M \
  --rw=randread \
  --bs=4k \
  --ioengine=psync \
  --direct=1 \
  --readonly \
  --time_based=1 \
  --runtime=30 \
  --ramp_time=5 \
  --group_reporting
```

If direct I/O is unsupported, report that limitation instead of silently interpreting buffered results as physical-device measurements.

## **Laboratory 024.3 — Block-size sweep**

Run the same workload across the following block sizes.

| Block size | Representative investigation |
| ---------- | ---------------------------- |
| 512 B      | Small-sector overhead        |
| 4 KiB      | Small random I/O             |
| 8 KiB      | Database page access         |
| 16 KiB     | Larger database pages        |
| 64 KiB     | Batched access               |
| 128 KiB    | Read-ahead and scans         |
| 256 KiB    | Large sequential transfers   |
| 1 MiB      | Backup and bulk transfer     |

Collect IOPS, throughput, mean latency, p50, p95, p99, p99.9 and CPU utilization.

The expected result is not necessarily monotonically increasing IOPS. Larger requests generally transfer more bytes per operation but can have higher individual service times.

## **Laboratory 024.4 — Native asynchronous queue-depth sweep**

Where `fio` and `io_uring` are supported:

```bash
for depth in 1 2 4 8 16 32 64 128
do
  fio \
    --name="qd-${depth}" \
    --filename=./storage-lab/test.bin \
    --size=512M \
    --rw=randread \
    --bs=4k \
    --ioengine=io_uring \
    --iodepth="${depth}" \
    --direct=1 \
    --readonly \
    --time_based=1 \
    --runtime=30 \
    --ramp_time=5 \
    --group_reporting
done
```

The key investigation is identifying the point at which increasing queue depth produces little additional throughput but substantial additional latency.

Conceptual saturation curve. Throughput and latency use independent normalized scales; this is not measured device data.

## **Laboratory 024.5 — Buffered versus direct I/O**

Repeat the same read workload with:

```bash
--direct=0
```

and:

```bash
--direct=1
```

Control the dataset size, access pattern, queue depth, test duration and read/write mixture.

For buffered I/O, distinguish warm-cache from cold-cache behavior.

Avoid globally dropping the operating-system page cache on shared or production systems.

## **Laboratory 024.6 — Synchronized-write latency**

Use a separate disposable file:

```bash
fio \
  --name=durable-write \
  --filename=./storage-lab/sync.bin \
  --size=64M \
  --rw=write \
  --bs=4k \
  --ioengine=psync \
  --fsync=1 \
  --group_reporting
```

Compare synchronization every 1, 4, 16 and 64 writes.

Collect synchronization latency separately from ordinary write latency.

The workload models aspects of a transaction-log writer but does not reproduce a complete database commit protocol.

## **Laboratory 024.7 — Mixed banking storage workload**

Use separate fio jobs to represent different storage consumers.

| Job              | Access pattern                | Block size | Example demand |
| ---------------- | ----------------------------- | ---------- | -------------- |
| OLTP reads       | Random read                   | 8 KiB      | 4,960 IOPS     |
| Dirty-page flush | Random write                  | 8 KiB      | 1,440 IOPS     |
| WAL              | Sequential synchronized write | 8 KiB      | 400 records/s  |
| Backup           | Sequential read               | 128 KiB    | 200 MiB/s      |
| Analytics        | Sequential read               | 128 KiB    | 150 MiB/s      |

First measure each workload independently. Then run combinations to quantify interference.

Use different temporary files for different jobs, while placing them on the same test storage domain when investigating shared-device contention.

## **Laboratory 024.8 — Sparse files and extents**

```bash
truncate -s 1G ./storage-lab/sparse.bin

ls -lh ./storage-lab/sparse.bin

du -h ./storage-lab/sparse.bin

stat ./storage-lab/sparse.bin
```

Allocate some data:

```bash
dd if=/dev/zero \
   of=./storage-lab/sparse.bin \
   bs=1M \
   count=16 \
   seek=128 \
   conv=notrunc
```

Inspect again:

```bash
du -h ./storage-lab/sparse.bin

filefrag -v ./storage-lab/sparse.bin
```

This demonstrates the difference between logical file length and allocated storage, where the file system supports sparse files and extent reporting.

## **Laboratory 024.9 — Crash-consistency investigation**

Implement a small file-replacement program using the temporary-file, synchronization, rename and directory-synchronization pattern from Section 13.

Test process termination at different stages and verify that recovered files contain either the complete old version or the complete new version under the expected namespace semantics.

Process termination tests do not simulate physical power failure because the operating system and its page cache remain alive.

Power-loss testing requires an isolated environment with an appropriate fault-injection mechanism.

## **Laboratory 024.10 — SSD health and endurance investigation**

Where device access and permissions permit:

```bash
nvme list

nvme smart-log /dev/nvme0

smartctl -a /dev/<device>
```

Investigate:

| Metric               | Engineering relevance                 |
| -------------------- | ------------------------------------- |
| Data units written   | Host-write volume                     |
| Percentage used      | Device-reported endurance consumption |
| Available spare      | Remaining spare capacity indicator    |
| Media errors         | Potential storage integrity problems  |
| Unsafe shutdowns     | Power-loss exposure                   |
| Temperature          | Thermal behavior                      |
| Controller busy time | Device activity                       |

Do not infer precise remaining drive lifetime from one SMART field.

# **18. Experimental Verification and Result Analysis**

## **18.1 Actual experimental findings**

Native sequential direct I/O

# **43.49×**

Throughput ratio of 128 KiB to 4 KiB requests.

Synchronization batching

# **37.45×**

Elapsed-time improvement when batching 16 records.

Cached Python read

# **10.37 GiB/s**

Highest measured sequential buffered-read throughput.

Concurrent buffered reads

# **−30.4%**

Throughput change from one to four Python workers.

## **18.2 Analytical versus experimental evidence**

| Observation                                   | Engineering interpretation                                           |
| --------------------------------------------- | -------------------------------------------------------------------- |
| Buffered reads were extremely fast            | Caching likely dominated much of the observed behavior               |
| Direct I/O was slower                         | The direct-I/O path exposed substantially different costs            |
| Larger direct-I/O blocks improved bandwidth   | Per-operation overhead was amortized across more bytes               |
| Four workers reduced throughput               | Concurrency introduced costs that exceeded its benefits in this test |
| Synchronization batching reduced elapsed time | Persistence-related operation overhead was amortized                 |
| Maximum sync time exceeded median sync time   | Synchronization latency was variable                                 |

These findings are specific to the executed workloads and environment.

## **18.3 Benchmarking pitfalls**

### **Cache contamination**

Writing a file immediately before reading it can populate the page cache.

Repeated reads of a small dataset may measure RAM performance rather than storage-media performance.

### **Insufficient test duration**

A short SSD write benchmark may measure a fast temporary write cache rather than sustained NAND programming.

### **Inadequate preconditioning**

A newly allocated or mostly empty SSD can behave differently from a heavily utilized device undergoing garbage collection.

### **Coordinated omission**

A closed-loop benchmark that waits for each operation to complete before issuing the next may stop generating requests during a storage stall.

It can underrepresent the latency experienced by an independent arrival process.

### **Uncontrolled concurrency**

Application worker count, configured queue depth and actual hardware queue occupancy are different metrics.

### **Unrepresentative data**

Repeated zero-filled or identical data can interact with compression, deduplication, sparse allocation or storage optimization.

### **Invalid durability comparisons**

Comparing ordinary buffered writes with synchronized writes without distinguishing their guarantees is not a fair comparison.

## **18.4 Statistical experiment design**

A production-quality storage benchmark should include independent replications, warm-up periods, stable measurement windows, controlled cache state, workload preconditioning where relevant and confidence intervals.

For \\(n\\) independent replication means:

\\[ \bar{x}=\frac1n\sum\_{i=1}^{n}x_i \\]

Sample variance:

\\[ s^2= \frac{\sum\_{i=1}^{n}(x_i-\bar{x})^2}{n-1} \\]

A conventional 95% Student-t confidence interval is:

\\[ \boxed{ \bar{x}\pm t\_{0.975,n-1}\frac{s}{\sqrt n} } \\]

Individual I/O latency observations are often temporally correlated. Treating every operation as an independent sample can underestimate uncertainty.

For this lesson, the Python buffered-read experiment used three traversals per configuration. The native direct-I/O sweep and synchronization-batch comparisons used one measured run per configuration.

That is insufficient for reliable confidence intervals or strong claims about production performance.

## **18.5 Verification boundaries**

| Investigation                               | Status                 |
| ------------------------------------------- | ---------------------- |
| Execution environment inspection            | Executed               |
| Native C compilation                        | Executed               |
| Python sequential and random reads          | Executed               |
| Block-size sweep                            | Executed               |
| Native buffered versus direct reads         | Executed               |
| Thread-based concurrent reads               | Executed               |
| Synchronization and batching measurements   | Executed               |
| Read-byte-count assertions                  | Passed                 |
| C# asynchronous I/O example                 | Supplied; not executed |
| C# financial journal example                | Supplied; not executed |
| Native `io_uring` benchmark                 | Proposed laboratory    |
| Hardware queue-depth sweep                  | Proposed laboratory    |
| Physical NAND write amplification           | Analytical only        |
| Physical SSD endurance measurement          | Not performed          |
| Physical power-loss durability verification | Not performed          |
| RAID rebuild experiment                     | Not performed          |
| Enterprise banking workload                 | Analytical case study  |

The principal blockers were the unavailable .NET SDK and the inability to verify the physical storage hardware beneath the overlay file system.

I also selected bounded 32 MiB read datasets and a 1 MiB synchronized-write workload to limit resource consumption. These sizes are appropriate for demonstrating I/O mechanisms but are too small to characterize sustained physical SSD performance.

# **19. Production Best Practices, Anti-Patterns and Troubleshooting**

## **19.1 Storage observability**

Useful Linux investigation commands include:

```bash
iostat -xz 1

vmstat 1

pidstat -d 1

iotop

cat /proc/diskstats

cat /proc/pressure/io
```

For cgroup v2:

```bash
cat /sys/fs/cgroup/io.stat

cat /sys/fs/cgroup/io.max

cat /sys/fs/cgroup/io.pressure
```

Availability depends on installed tools, permissions and cgroup configuration.

## **19.2 Important storage metrics**

| Metric                  | Meaning                                     |
| ----------------------- | ------------------------------------------- |
| `r/s`, `w/s`            | Completed read and write rates              |
| `rkB/s`, `wkB/s`        | Read and write throughput                   |
| `r_await`, `w_await`    | Average observed request latency            |
| `aqu-sz`                | Average outstanding request count           |
| `%util`                 | Device busy-time indicator                  |
| I/O PSI                 | Task stalls associated with I/O pressure    |
| Dirty memory            | Modified pages awaiting writeback           |
| Major page faults       | Faults requiring storage-related resolution |
| WAL flush latency       | Durability-path latency                     |
| Database physical reads | Buffer-pool miss-related storage activity   |

On parallel SSDs and storage arrays, 100% device busy time does not necessarily mean maximum achievable throughput. Interpret utilization together with latency, queue depth and completed work.

## **19.3 Storage troubleshooting decision matrix**

| Symptom                               | Possible cause                             | Investigation                      |
| ------------------------------------- | ------------------------------------------ | ---------------------------------- |
| High IOPS, low bandwidth              | Small random requests                      | Block-size distribution            |
| Low IOPS, high bandwidth              | Large sequential requests                  | Transfer-size distribution         |
| High latency, high queue depth        | Storage contention                         | Saturation and competing workloads |
| High latency, low queue depth         | Slow individual operations                 | Device and storage-path latency    |
| High WAL latency, low log bandwidth   | Synchronization bottleneck                 | Flush latency and group commit     |
| High database reads                   | Buffer-pool misses                         | Query plans and cache residency    |
| High write latency during checkpoints | Dirty-page flush bursts                    | Checkpoint scheduling              |
| Write throughput declines over time   | Cache exhaustion, GC or throttling         | Sustained-write benchmark          |
| Periodic latency spikes               | Firmware, writeback or competing workloads | Time-correlated telemetry          |
| Very high buffered-read bandwidth     | Page-cache hits                            | Direct-I/O comparison              |
| OOM during bulk I/O                   | Page cache or retained buffers             | Cgroup and memory accounting       |
| Slow backup recovery                  | Restore bandwidth or replay bottleneck     | End-to-end restore testing         |

## **19.4 Storage technology selection**

| Workload             | Important storage characteristics                       |
| -------------------- | ------------------------------------------------------- |
| OLTP database        | Low random-access latency, predictable p99, endurance   |
| Transaction log      | Durable synchronization latency, PLP, sequential writes |
| Analytical warehouse | Sustained bandwidth, parallel reads, capacity           |
| Financial journal    | Durability, integrity, recovery and retention           |
| Backup repository    | Capacity, sequential throughput, immutability           |
| Archive              | Retention cost, retrieval guarantees, integrity         |
| Cache persistence    | Write behavior, recovery time, endurance                |
| Replication          | Write latency, bandwidth and failure isolation          |

## **19.5 Common storage anti-patterns**

| Anti-pattern                                | Correct engineering approach                    |
| ------------------------------------------- | ----------------------------------------------- |
| Choose storage using only GB/s              | Model IOPS, latency, bandwidth and workload mix |
| Assume SSD latency is constant              | Measure distributions and sustained behavior    |
| Treat `write()` as durable commit           | Establish explicit persistence guarantees       |
| Assume `O_DIRECT` implies durability        | Use appropriate synchronization semantics       |
| Maximize queue depth indiscriminately       | Optimize throughput subject to latency SLOs     |
| Treat async I/O as faster media             | Separate concurrency from device service time   |
| Use RAID instead of backups                 | Implement independent recovery layers           |
| Ignore database buffer-pool behavior        | Model memory and storage together               |
| Benchmark tiny cached files                 | Control cache state and dataset size            |
| Ignore SSD endurance                        | Measure host writes and compare with rated TBW  |
| Disable synchronization to improve TPS      | Preserve required financial durability          |
| Run destructive tests on production storage | Use isolated, bounded test environments         |

## **19.6 Integrated production investigation workflow**

Customer-facing latencyincreasesInspect database andapplication telemetryStorage-related waits?Investigate CPU, locks,network and runtimeIdentify data reads, writes orWAL syncMeasure IOPS, bandwidthand latencyInspect queue depth and I/OpressureCheck buffer pool andmemory pressureIdentify competingworkloadsInspect file system anddevice healthApply targeted optimizationVerify correctness anddurabilityRepeat representativeworkload benchmarkNoYes

A solution architect must optimize the storage system against business requirements rather than isolated device specifications.

For a banking transaction, improving latency by weakening required durability is not a valid performance optimization.

# **20. Summary, Formula Handbook, References and Next Lesson**

## **20.1 Complete storage engineering formula handbook**

| Concept                     | Formula                                                     |
| --------------------------- | ----------------------------------------------------------- |
| HDD revolution time         | \\(60/RPM\\)                                                |
| Average rotational latency  | \\(30000/RPM\\) ms                                          |
| HDD service time            | \\(T\_{seek}+T\_{rotation}+T\_{transfer}+T\_{controller}\\) |
| Transfer time               | \\(Bytes/Bandwidth\\)                                       |
| NAND voltage states         | \\(2^{bits/cell}\\)                                         |
| Erase-block capacity        | \\(Pages\times PageSize\\)                                  |
| FTL mapping count           | \\(Capacity/MappingSize\\)                                  |
| Write amplification         | \\(NANDWrites/HostWrites\\)                                 |
| Simplified GC WAF           | \\(1/(1-v)\\)                                               |
| Overprovisioning            | \\((C\_{physical}-C\_{host})/C\_{host}\\)                   |
| Rated TBW                   | \\(DWPD\times Capacity\times365\times Years\\)              |
| Workload DWPD               | \\(DailyHostWrites/DriveCapacity\\)                         |
| LBA byte offset             | \\(LBA\times SectorSize\\)                                  |
| Storage units touched       | \\(\lceil((O\bmod P)+B)/P\rceil\\)                          |
| Fixed-size throughput       | \\(IOPS\times BlockSize\\)                                  |
| Mixed throughput            | \\(\sum_iIOPS_iS_i\\)                                       |
| Mean queue depth            | \\(IOPS\times LatencySeconds\\)                             |
| IOPS from queue depth       | \\(1000QD/LatencyMs\\)                                      |
| Storage utilization         | \\(Demand/Capacity\\)                                       |
| M/M/1 response time         | \\(E[S]/(1-\rho)\\)                                         |
| M/M/1 p99                   | \\(-\ln(0.01)/(\mu-\lambda)\\)                              |
| Physical read demand        | \\(LogicalReads(1-H)\\)                                     |
| Total data IOPS             | \\(PhysicalReads+DataWrites\\)                              |
| Minimum cache hit ratio     | \\(1-(uC-W)/L\\)                                            |
| Ideal group-commit capacity | \\(BatchSize/SyncTime\\)                                    |
| Dirty-memory growth         | \\(WriteArrivalRate-WritebackRate\\)                        |
| Backlog drainage time       | \\(Backlog/(Capacity-ArrivalRate)\\)                        |
| Backup duration             | \\(DataSize/SustainedThroughput\\)                          |
| RAID backend IOPS           | \\(Reads+WritePenalty\times Writes\\)                       |

### **Five essential storage equations**

**Storage throughput:**

\\[ \boxed{B=\sum_i IOPS_iS_i} \\]

**I/O concurrency:**

\\[ \boxed{QD=XW} \\]

**Storage endurance:**

\\[ \boxed{TBW=DWPD\times C\times365\times Y} \\]

**Database physical I/O demand:**

\\[ \boxed{ IOPS\_{\text{data}}= L(1-H)+W } \\]

**Combined system capacity:**

\\[ \boxed{ X\_{\max}\le \min \begin{pmatrix} X\_{\text{CPU}},X\_{\text{RAM}},\\\ X\_{\text{IOPS}},X\_{\text{bandwidth}},\\\ X\_{\text{durable commit}},X\_{\text{dependencies}} \end{pmatrix} } \\]

## **20.2 Integrated computer architecture mental model**

The first four lessons of Phase 03 establish the hardware and memory foundations needed to understand operating-system internals.

## **20.3 Recommended reference books**

| Book                                             | Author(s)                       | Relevant scope                             |
| ------------------------------------------------ | ------------------------------- | ------------------------------------------ |
| *Operating Systems: Three Easy Pieces*           | Remzi and Andrea Arpaci-Dusseau | HDDs, SSDs, file systems, RAID, journaling |
| *Computer Systems: A Programmer's Perspective*   | Bryant and O'Hallaron           | System-level I/O                           |
| *Systems Performance, 2nd Edition*               | Brendan Gregg                   | Disk, file-system and I/O performance      |
| *The Linux Programming Interface*                | Michael Kerrisk                 | File descriptors, synchronization and I/O  |
| *Database Internals*                             | Alex Petrov                     | Storage engines, WAL and page management   |
| *Designing Data-Intensive Applications*          | Martin Kleppmann                | Storage, replication and durability        |
| *Computer Architecture: A Quantitative Approach* | Hennessy and Patterson          | Storage hierarchy and performance          |
| *Understanding Flash Memory*                     | Rino Micheloni and coauthors    | NAND flash technology                      |

## **20.4 Technical documentation and source-code investigation**

The following are reference entry points for deeper investigation.

| Resource                                                                                                            | Investigation scope                   |
| ------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/?utm_source=chatgpt.com)              | Storage and file-system foundations   |
| [NVM Express specifications](https://nvmexpress.org/specifications/?utm_source=chatgpt.com)                         | NVMe commands and queue architecture  |
| [Linux block-layer documentation](https://docs.kernel.org/block/index.html?utm_source=chatgpt.com)                  | Block I/O and multiqueue architecture |
| [Linux file-system documentation](https://docs.kernel.org/filesystems/index.html?utm_source=chatgpt.com)            | VFS and file-system internals         |
| [ext4 documentation](https://docs.kernel.org/filesystems/ext4/index.html?utm_source=chatgpt.com)                    | Extents, metadata and journaling      |
| [Linux fsync manual](https://man7.org/linux/man-pages/man2/fsync.2.html?utm_source=chatgpt.com)                     | File synchronization semantics        |
| [Linux open manual](https://man7.org/linux/man-pages/man2/open.2.html?utm_source=chatgpt.com)                       | File flags and direct I/O             |
| [fio documentation](https://fio.readthedocs.io/en/latest/fio_doc.html?utm_source=chatgpt.com)                       | Controlled storage benchmarking       |
| [SPDK documentation](https://spdk.io/doc/?utm_source=chatgpt.com)                                                   | User-space storage architecture       |
| [OpenZFS documentation](https://openzfs.github.io/openzfs-docs/?utm_source=chatgpt.com)                             | CoW, checksums and storage pools      |
| [.NET RandomAccess API](https://learn.microsoft.com/en-us/dotnet/api/system.io.randomaccess?utm_source=chatgpt.com) | Positional file I/O                   |
| [PostgreSQL WAL reliability](https://www.postgresql.org/docs/current/wal-reliability.html?utm_source=chatgpt.com)   | Database persistence guarantees       |

### **Linux kernel source-code investigation map**

| Source location       | Investigation                    |
| --------------------- | -------------------------------- |
| `fs/read_write.c`     | Read and write system-call paths |
| `fs/open.c`           | File opening and descriptors     |
| `fs/namei.c`          | Path resolution                  |
| `fs/sync.c`           | Synchronization operations       |
| `mm/filemap.c`        | Page-cache access                |
| `mm/page-writeback.c` | Dirty-page writeback             |
| `block/bio.c`         | BIO management                   |
| `block/blk-mq.c`      | Multiqueue block layer           |
| `block/mq-deadline.c` | Deadline scheduler               |
| `drivers/nvme/host/`  | NVMe host driver                 |
| `fs/ext4/`            | ext4 implementation              |
| `fs/jbd2/`            | Journaling implementation        |
| `fs/xfs/`             | XFS implementation               |
| `io_uring/`           | Asynchronous ring-based I/O      |

Internal source organization can change between kernel versions.

## **20.5 Next lesson — Lesson 025**

# **Operating Systems, Processes and System Calls**

Lesson 024 explained how applications retrieve and persist data through the storage stack.

Lesson 025 will investigate the operating system itself: how it manages processes, execution contexts, privileged operations, virtual address spaces, system calls, interrupts and resource ownership.

### **Complete next lesson prompt**

Start Lesson 025 — Operating Systems, Processes and System Calls.

Continue Phase 03 — Computer Architecture, OS and Runtime of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.

Teach me in full technical detail, including operating-system fundamentals, operating-system responsibilities, kernel architecture, monolithic kernels, microkernels, hybrid kernels, user space, kernel space, CPU privilege levels, protection rings, privileged instructions, system calls, system-call ABI, x86-64 SYSCALL and SYSRET, system-call dispatch, kernel entry and exit, interrupts, hardware interrupts, software interrupts, exceptions, traps, faults, interrupt handlers, interrupt descriptor tables, interrupt controllers, APIC, MSI and MSI-X, process fundamentals, process address spaces, process control blocks, Linux task_struct, process identifiers, parent-child relationships, process creation, fork, clone, exec, wait, exit, copy-on-write process creation, process lifecycle, process states, runnable and blocked processes, zombie processes, orphan processes, process termination, signals, signal delivery, process context, CPU register state, context switching fundamentals, process scheduling fundamentals, file descriptor inheritance, resource ownership, process isolation, permissions, capabilities, namespaces, cgroups, resource limits, interprocess communication, anonymous pipes, named pipes, shared memory, Unix domain sockets, message queues, memory-mapped IPC, process synchronization fundamentals, Linux and Windows process architecture, kernel observability and system-call performance investigation.

Include detailed mathematical derivations, internal operating-system architecture diagrams, process-state diagrams, system-call execution timelines, interrupt-handling diagrams, process creation and termination sequences, interactive process-state and system-call overhead calculators, standalone C#/.NET and Python implementations, native C implementations, controlled process-creation experiments, system-call overhead measurements, user-space versus kernel-space experiments, process memory and copy-on-write investigation, IPC performance comparisons, strace and perf investigation where supported, enterprise banking scenarios and practical laboratories.

Include a complete enterprise banking operating-system and process architecture case study covering application processes, database processes, worker processes, process isolation, process memory, file descriptors, connection resources, system-call overhead, process startup, process termination, IPC, container namespaces, cgroups, resource limits, process failures, graceful shutdown, financial transaction safety and combined CPU-memory-storage-process capacity planning.

Distinguish actual execution results from theoretical models and illustrative assumptions. Report unsupported experiments and environmental limitations explicitly.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

**The central engineering principle of Lesson 024:** storage performance is not simply disk speed. It is the combined behavior of access granularity, caching, queueing, file-system allocation, controller scheduling, persistence guarantees, write amplification and workload interference.

For enterprise banking systems, the ultimate objective is to maximize sustainable transaction throughput and predictable latency while preserving financial correctness, durability, recoverability and failure isolation.
