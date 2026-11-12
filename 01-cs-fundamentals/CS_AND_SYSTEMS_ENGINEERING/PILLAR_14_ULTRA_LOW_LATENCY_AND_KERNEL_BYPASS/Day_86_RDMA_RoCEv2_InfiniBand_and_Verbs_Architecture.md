# ⚡ DAY 86: REMOTE DIRECT MEMORY ACCESS (RDMA): ROCEV2, INFINIBAND & VERBS ARCHITECTURE

> **Navigation:** [⬅️ Previous: Day 85: Kernel Bypass Networking: DPDK, Poll Mode Drivers & User-Space DMA](Day_85_Kernel_Bypass_Networking_DPDK_and_User_Space_DMA.md) | [🏠 Master Navigation Hub](../CS_AND_SYSTEMS_ENGINEERING_ROADMAP.md) | [📖 Pillar 14 Roadmap](ROADMAP.md) | [Next: Day 87: Lock-Free Mechanical Sympathy: LMAX Disruptor & Cache Line Engineering ➡️](Day_87_Lock_Free_Mechanical_Sympathy_LMAX_Disruptor_and_Cache_Lines.md)

---

```
========================================================================================================================
             PILLAR 14 — DAY 86: REMOTE DIRECT MEMORY ACCESS (RDMA), ROCEV2 & VERBS ARCHITECTURE
========================================================================================================================

    [ LINUX SOCKET LATENCY TAX ]       System Calls + softirqs + sk_buff Allocation + copy_to_user ──► 5,000–15,000 ns
                                                                │
    [ THE RDMA PARADIGM SHIFT ]        Dual Kernel Bypass + Remote CPU Bypass ──► Sub-Microsecond Wire-to-RAM (300–800 ns)
                                                                │
    [ VERBS API CORE ARCHITECTURE ]    Queue Pairs (QP = SQ + RQ) ──► Completion Queues (CQ) ──► Pinned Memory Regions (MR)
                                                                │
    [ ONE-SIDED VS TWO-SIDED VERBS ]   RDMA_WRITE / RDMA_READ (Zero Remote CPU) vs SEND / RECEIVE (Target CPU WQE Consumed)
                                                                │
    [ LOSSLESS ETHERNET FABRICS ]      RoCEv2 (UDP 4791) ──► Priority Flow Control (PFC 802.1Qbb) ──► ECN / DCQCN Congestion
                                                                │
    [ SILICON HARDENING & PITFALLS ]   PFC Deadlocks ──► Headroom Buffer Exhaustion ──► rkey Protection Faults ──► CQ Overflow
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

In high-performance computing (HPC), planetary-scale distributed AI training clusters, and ultra-low-latency electronic trading venues, the legacy operating system network stack is not merely an overhead—it is an insurmountable architectural barrier. Traditional network architectures, designed around the BSD socket abstraction, multiplex packet transmission through kernel-space abstractions, hardware interrupts, page caches, and context switches. 

While techniques such as **DPDK (Data Plane Development Kit)** eliminate the local operating system kernel through user-space Poll Mode Drivers (PMD), they fail to address the fundamental computational penalty on the receiving host: **the remote CPU must still execute cycles, service memory descriptors, and schedule threads to parse incoming packets.**

**Remote Direct Memory Access (RDMA)** shatters this paradigm by enabling a local network interface controller to directly access the physical high-bandwidth memory (HBM or DRAM) of a remote computing node over a high-speed network fabric—bypassing both the local operating system kernel, the remote operating system kernel, and **the remote central processing unit entirely**.

---

### 1.1 The Inadequacy of the Linux Kernel Networking Stack

To appreciate why RDMA is the foundational fabric of modern distributed AI (e.g., NVIDIA GPUDirect RDMA over InfiniBand) and High-Frequency Trading (HFT) ticker-plant replication, one must deconstruct the microarchitectural penalties of the standard Linux network stack.

When an application invokes `send()` or `recv()` on a standard POSIX socket, execution traverses the following path:

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              THE POSIX SOCKET DATA PATH (5,000 – 15,000 ns TAX)                        │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

  HOST A (Sender Node)                                  HOST B (Receiver Node)
 ┌──────────────────────────────────────┐              ┌──────────────────────────────────────┐
 │ User Application Memory Buffer       │              │ User Application Memory Buffer       │
 └──────────────────┬───────────────────┘              └──────────────────▲───────────────────┘
                    │ copy_from_user() (Ring 3 -> 0)                      │ copy_to_user() (Ring 0 -> 3)
 ┌──────────────────▼───────────────────┐              ┌──────────────────┴───────────────────┐
 │ Kernel Socket Buffer (sk_buff Alloc) │              │ Kernel Socket Receive Buffer (skb)   │
 └──────────────────┬───────────────────┘              └──────────────────▲───────────────────┘
                    │ TCP/IP Stack Processing                             │ NET_RX_SOFTIRQ (ksoftirqd)
 ┌──────────────────▼───────────────────┐              ┌──────────────────┴───────────────────┐
 │ Kernel Device Driver TX Ring Buffer  │              │ Top-Half Hardware IRQ Handler        │
 └──────────────────┬───────────────────┘              └──────────────────▲───────────────────┘
                    │ PCIe DMA Write                                      │ PCIe DMA Write (Ring Buffer)
 ┌──────────────────▼───────────────────┐              ┌──────────────────┴───────────────────┐
 │ Local Network Interface Card (NIC)   │ ───Network──►│ Remote Network Interface Card (NIC)  │
 └──────────────────────────────────────┘     Wire     └──────────────────────────────────────┘
```

1. **User-to-Kernel Privilege Crossing:** Traversing the user-to-kernel boundary via `syscall` / `sysenter` forces register spilling, pipeline flushes, and Translation Lookaside Buffer (TLB) context swaps (particularly under Kernel Page Table Isolation [KPTI] mitigations for Meltdown/Spectre), introducing $100–300\,\text{ns}$ of latency per call.
2. **Buffer Metadata Allocation (`sk_buff`):** For every packet transmitted or received, the kernel dynamically allocates an `sk_buff` descriptor structure ($\sim 240\,\text{bytes}$ plus head/data pointers). This incurs heap allocation overhead, atomic reference counter mutations, and cache line misses.
3. **Double Memory Copying:** Data is copied from user memory into kernel memory on the transmitting host (`copy_from_user`), and copied from kernel page cache into user memory on the receiving host (`copy_to_user`). At $100\,\text{Gbps}$ line rates, copying memory saturates CPU memory bus bandwidth and evicts hot data from L1/L2/LLC caches.
4. **Hardware Interrupt Servicing:** When packets arrive at the receiver NIC, hardware interrupts (IRQs) fire, preempting the running thread, saving architectural state, executing the top-half interrupt service routine, and scheduling the bottom-half software interrupt (`NET_RX_SOFTIRQ` via `ksoftirqd`). This pipeline disruption costs $2,000–6,000\,\text{ns}$ and induces severe latency jitter ($P_{99.99} > 50\,\mu\text{s}$).
5. **Operating System Scheduling Stalls:** The receiving application thread sleeps waiting on `epoll_wait` or `select`. When data is queued, the kernel scheduler awakens the thread, triggering a context switch ($1,000–3,000\,\text{ns}$).

**The RDMA Invariant:** RDMA replaces this entire pipeline with direct hardware memory-to-memory data transfers orchestrated by an **RDMA Network Interface Card (RNIC)**. Data moves directly between user-space memory and the network wire via hardware Direct Memory Access (DMA), achieving transfer latencies under **$1.0\,\mu\text{s}$** without invoking a single system call or consuming a single CPU cycle on the remote target node.

---

### 1.2 The Evolution of RDMA: InfiniBand, RoCEv1, and RoCEv2

RDMA technology originated in specialized high-performance computing clusters before migrating to commodity Ethernet data centers. Three distinct physical and transport implementations define the state of the art:

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              RDMA PROTOCOL HIERARCHY & WIRE ENCAPSULATIONS                            │
├──────────────────────┬──────────────────────────────┬──────────────────────────────┬──────────────────┤
│ Protocol Dimension   │ Native InfiniBand (IB)       │ RoCEv1                       │ RoCEv2           │
├──────────────────────┼──────────────────────────────┼──────────────────────────────┼──────────────────┤
│ Physical Layer (L1)  │ InfiniBand SDR/EDR/HDR/NDR   │ Standard Ethernet (10G–400G) │ Standard Ethernet│
│ Link Layer (L2)      │ InfiniBand Link Layer        │ IEEE 802.3 Ethernet (VLAN)   │ IEEE 802.3 Eth   │
│ EtherType            │ N/A (Native InfiniBand)      │ 0x8915 (RoCE)                │ 0x0800 (IPv4)    │
│ Network Layer (L3)   │ InfiniBand Subnet Routing    │ None (Non-Routable L2 only!) │ IPv4 / IPv6      │
│ Transport Layer (L4) │ InfiniBand Transport Layer   │ InfiniBand Transport Layer   │ UDP (Port 4791)  │
│ Routing Capability   │ Subnet Manager Switches      │ Single Layer 2 Broadcast Dom │ Full L3 IP Routed│
│ Flow Control         │ Credit-based (Hardware Link) │ Priority Flow Control (PFC)  │ PFC + ECN/DCQCN  │
└──────────────────────┴──────────────────────────────┴──────────────────────────────┴──────────────────┘
```

#### 1. Native InfiniBand (IB)
Native InfiniBand is a purpose-built, end-to-end serial computer networking communications standard defined by the InfiniBand Trade Association (IBTA). 
* **Credit-Based Link-Layer Flow Control:** InfiniBand switches and HCAs communicate via hardware credit tokens. A sender transmits a packet *only* if the receiving port has advertised sufficient buffer credits. This guarantees a mathematically **lossless** transmission medium at Layer 2 without packet drops, retransmission timeouts, or buffer overflows.
* **Subnet Management:** Network routing is orchestrated centrally by a Subnet Manager (SM), which assigns Local Identifiers (LID) and pre-computes forwarding tables.
* **Drawback:** Requires proprietary, specialized InfiniBand switches, cables (QSFP), and adapters (e.g., NVIDIA Quantum-2 InfiniBand), preventing direct integration with commodity IP/Ethernet data center fabrics.

#### 2. RoCEv1 (RDMA over Converged Ethernet Version 1)
RoCEv1 was developed to run the InfiniBand transport layer over standard Ethernet fabrics. It substitutes the InfiniBand Layer 2 link framing with standard IEEE 802.3 Ethernet framing using EtherType `0x8915`.
* **Fatal Architectural Limitation:** RoCEv1 lacks an IP header (Network Layer 3). Consequently, RoCEv1 packets cannot traverse IP routers and are strictly confined to a single Layer 2 broadcast domain or VLAN. Furthermore, standard Ethernet switches do not support native credit-based flow control, making RoCEv1 fragile and prone to packet drops.

#### 3. RoCEv2 (Routable RoCE)
RoCEv2 solves the routability limitation by encapsulating the InfiniBand transport payload inside a standard **UDP/IP packet**.
* **L3/L4 Wire Framing:** RoCEv2 packets utilize standard IPv4 (EtherType `0x0800`) or IPv6 headers, followed by a UDP header addressed strictly to destination UDP port **4791**.
* **IP Fabric Traversal:** Because RoCEv2 frames appear to intermediate networking equipment as standard UDP/IP datagrams, they traverse standard leaf-spine IP fabrics (ECMP, BGP, OSPF) seamlessly.
* **Hardware Entropy & ECMP Hashing:** The sending RNIC computes a pseudo-random hash of the Queue Pair number (QPN) and packet sequence number (PSN) and assigns it as the UDP Source Port. Standard switch hash engines use this UDP source port to distribute flows evenly across Equal-Cost Multi-Path (ECMP) links, preventing link polarization.

---

### 1.3 The Verbs Architectural Abstraction (libibverbs / rdma-core)

RDMA programming is defined by the **Verbs API**, standardized by the IBTA and implemented in Linux via `rdma-core` (`libibverbs`). The Verbs architecture enforces a strict decoupling between control-plane administrative setup and data-plane zero-copy transmission.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              THE VERBS ARCHITECTURE: CONTROL VS DATA PLANE                            │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

    USER SPACE (Ring 3)                                      KERNEL SPACE (Ring 0)
   ┌─────────────────────────────────────────┐              ┌─────────────────────────────────────────┐
   │ High-Frequency Application Logic        │              │ Linux rdma-core / ib_core Subsystem     │
   │ [ Direct Memory-Mapped I/O (MMIO) ]     │              │ [ Resource Allocations, Permissions ]   │
   └───────┬───────────────────────┬─────────┘              └────────────────────▲────────────────────┘
           │                       │                                             │
   Control Path (Slow, Setup)      │ Data Path (Zero-Syscall Fast Path)          │ Driver Passthrough
   ibv_alloc_pd(), ibv_reg_mr()    │ ibv_post_send(), ibv_poll_cq()              │ (sys_ioctl, sys_mmap)
           │                       │                                             │
           ▼                       ▼                                             │
   ┌─────────────────────────────────────────┐                                   │
   │ libibverbs User-Space Driver (mlx5_ib)  │───────────────────────────────────┘
   └───────────────────┬─────────────────────┘
                       │ Direct PCIe MMIO Doorbell Write (Registers 0x...)
   ┌───────────────────▼─────────────────────────────────────────────────────────────────────────────┐
   │                                  RNIC SILICON HARDWARE (e.g. ConnectX-7)                        │
   │  ┌──────────────────────┐  ┌──────────────────────┐  ┌───────────────────────────────────────┐  │
   │  │ Hardware Doorbell    │  │ Memory Translation   │  │ PCIe Gen 5 DMA Engine                 │  │
   │  │ Register Bank        │  │ Table (MTT) Cache    │  │ (Direct Virtual-to-Physical Fetch)    │  │
   │  └──────────────────────┘  └──────────────────────┘  └───────────────────────────────────────┘  │
   └─────────────────────────────────────────────────────────────────────────────────────────────────┘
```

The fundamental Verbs resources comprise:

#### 1. Protection Domain (PD)
A Protection Domain is an administrative container that binds Memory Regions to Queue Pairs. A Queue Pair can only access Memory Regions that were registered within the same Protection Domain, enforcing strict intra-process and inter-tenant memory isolation.

#### 2. Memory Region (MR) and Virtual Paging Pinning
Before an RNIC can read or write host RAM via DMA, the application must register the memory buffer with the kernel via `ibv_reg_mr()`. This operation:
1. **Pins the Virtual Memory:** Instructs the operating system kernel memory manager (`mm`) to pin the backing physical pages into physical RAM (`get_user_pages()`), disabling OS virtual memory swapping and page migrations.
2. **Generates the Translation Table:** Constructs a virtual-to-physical address translation table mapping user virtual addresses (VA) to 48-bit PCIe physical bus addresses (PA).
3. **Programs the RNIC MTT:** Loads these physical translation descriptors into the RNIC's onboard **Memory Translation Table (MTT)** cache or device memory.
4. **Issues Cryptographic Hardware Keys:** Produces two hardware protection keys:
   * **Local Key (`lkey`):** Checked by the local RNIC when processing local Scatter/Gather elements (`sge`) during send or receive operations.
   * **Remote Key (`rkey`):** Distributed out-of-band to remote nodes. Remote nodes present this key during one-sided RDMA reads and writes to authorize hardware memory access.

#### 3. Queue Pairs (QP): Send Queue (SQ) & Receive Queue (RQ)
RDMA communication is connection-oriented and queue-based. Communication occurs over a **Queue Pair (QP)**, which consists of two hardware FIFO queues:
* **Send Queue (SQ):** Holds Work Requests (WR) for outbound data operations (`RDMA_WRITE`, `RDMA_READ`, `SEND`, `ATOMIC`).
* **Receive Queue (RQ):** Holds Work Requests describing inbound memory buffers allocated to receive two-sided `SEND` messages.

Work Requests posted to a QP are converted by the user-space driver into hardware-formatted **Work Queue Elements (WQEs)**. The application signals the RNIC that new WQEs are pending by writing to a memory-mapped hardware address called the **Doorbell Register**. Once the doorbell is rung, the RNIC's DMA engine independently fetches the WQE, accesses the host memory via PCIe DMA, and transmits the packet over the wire—**with zero operating system syscalls**.

#### 4. Completion Queue (CQ) & Work Completion (WC)
When the RNIC finishes processing a WQE, it creates a **Completion Queue Element (CQE)** and writes it via DMA into a **Completion Queue (CQ)**. The application polls the CQ in user-space using `ibv_poll_cq()`:
* **Busy-Wait Polling Mode:** In ultra-low-latency configurations, a dedicated CPU core spins in a 100% busy-wait loop calling `ibv_poll_cq()`. This yields deterministic completion notification latencies under $100\,\text{ns}$ by avoiding interrupt overhead.
* **Event-Driven Mode:** For background or power-sensitive workloads, the CQ can be bound to a completion channel (`ibv_comp_channel`), allowing the thread to sleep until the RNIC triggers an MSI-X interrupt.

---

### 1.4 One-Sided vs Two-Sided Verbs Operations

The fundamental operational distinction in RDMA programming lies between **One-Sided Operations** and **Two-Sided Operations**:

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                         ONE-SIDED (RDMA_WRITE) VS TWO-SIDED (SEND/RECEIVE) ARCHITECTURE                │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

 [ ONE-SIDED RDMA WRITE ] ── ZERO REMOTE CPU INTERACTION!
  Initiator Node (Host A)                                 Target Node (Host B)
 ┌──────────────────────────────────────┐                ┌──────────────────────────────────────┐
 │ Initiator Thread Posts RDMA_WRITE    │                │ Target Application Thread            │
 │ Specifies: Remote VA + Remote rkey   │                │ (EXECUTES ZERO INSTRUCTIONS!         │
 └──────────────────┬───────────────────┘                │  COULD BE 100% IDLE OR IN SLEEP)     │
                    │ MMIO Doorbell Ring                 └──────────────────▲───────────────────┘
 ┌──────────────────▼───────────────────┐                                   │
 │ Local RNIC DMA Fetches Data          │                                   │ ZERO CPU NOTIFICATION
 └──────────────────┬───────────────────┘                                   │
                    │ RoCEv2 Network Packet                                 │
                    ▼                                    ┌──────────────────┴───────────────────┐
       ==============================                    │ Pinned Memory Region                 │
       [ LOSSLESS ETHERNET FABRIC   ] ──────────────────►│ [ Hardware Overwritten Direct to RAM]│
       ==============================                    └──────────────────▲───────────────────┘
                                                                            │ PCIe Gen 5 DMA Write
                                                         ┌──────────────────┴───────────────────┐
                                                         │ Target RNIC Hardware Engine          │
                                                         │ (Validates rkey & Updates RAM)       │
                                                         └──────────────────────────────────────┘

 [ TWO-SIDED SEND / RECEIVE ] ── BOTH CPUS ACTIVELY INVOLVED!
  Sender Node (Host A)                                    Receiver Node (Host B)
 ┌──────────────────────────────────────┐                ┌──────────────────────────────────────┐
 │ Sender Thread Posts SEND WR          │                │ Receiver Thread MUST Pre-Post RECV WR│
 └──────────────────┬───────────────────┘                └──────────────────▲───────────────────┘
                    │                                                       │
 ┌──────────────────▼───────────────────┐                ┌──────────────────┴───────────────────┐
 │ Sender RNIC Encapsulates & Sends     │ ───Network────►│ Receiver RNIC Consumes Pre-Posted WQE│
 └──────────────────────────────────────┘                └──────────────────┬───────────────────┘
                                                                            │
                                                         ┌──────────────────▼───────────────────┐
                                                         │ Receiver Thread MUST Poll CQ for WC  │
                                                         └──────────────────────────────────────┘
```

```
┌─────────────────────────┬───────────────────────────────────┬──────────────────────────────────────────┐
│ Operational Dimension   │ One-Sided Verbs (WRITE / READ)    │ Two-Sided Verbs (SEND / RECEIVE)         │
├─────────────────────────┼───────────────────────────────────┼──────────────────────────────────────────┤
│ Remote Host Involvement │ ZERO CPU cycles. Target OS/CPU    │ Remote CPU must pre-post Receive WQEs    │
│                         │ is completely unaware of transfer.│ and actively poll CQ to process message. │
├─────────────────────────┼───────────────────────────────────┼──────────────────────────────────────────┤
│ Addressing Metadata     │ Initiator must know target remote │ Receiver determines target buffer address│
│                         │ virtual address and valid `rkey`. │ locally via its Receive WQE SGE list.    │
├─────────────────────────┼───────────────────────────────────┼──────────────────────────────────────────┤
│ Buffer Synchronization  │ Blind memory overwrite. Requires  │ Explicit message boundaries; completion  │
│                         │ software out-of-band signaling or │ generated on both sender and receiver.   │
│                         │ `RDMA_WRITE_WITH_IMM` for notice. │                                          │
├─────────────────────────┼───────────────────────────────────┼──────────────────────────────────────────┤
│ Hardware Atomic Support │ Supports remote atomic CAS and    │ No atomic operations supported.          │
│                         │ atomic Fetch-and-Add operations.  │                                          │
├─────────────────────────┼───────────────────────────────────┼──────────────────────────────────────────┤
│ Primary Use Cases       │ Distributed shared memory, model  │ RPC request/response protocols, control  │
│                         │ weight updates, HFT order books.  │ messaging, connection handshakes.        │
└─────────────────────────┴───────────────────────────────────┴──────────────────────────────────────────┘
```

---

### 1.5 Lossless Ethernet Fabrics: Priority Flow Control (PFC) & ECN

Standard TCP achieves reliability through packet loss detection and window backoff (e.g., Cubic, BBR). When congestion occurs, switches drop packets; TCP detects packet drops via sequence gaps or triple-duplicate ACKs and halves its congestion window.

In contrast, **RoCEv2 is built on the InfiniBand transport layer, which historically assumed a physical lossless medium.** Under standard RoCEv2 implementations, if a packet is dropped due to switch buffer overrun, the receiving RNIC detects a sequence gap and issues a **Negative Acknowledgment (NAK)**. The transmitting RNIC must then execute **Go-Back-N retransmission**, re-sending the dropped packet and all subsequent packets in flight. Under high throughput, Go-Back-N retransmission triggers catastrophic **throughput collapse** and millisecond-scale latency spikes.

To prevent packet drops, RoCEv2 mandates a **Lossless Ethernet Fabric** powered by two complementary mechanisms:

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                        LOSSLESS FABRIC ARCHITECTURE: PFC (REACTIVE) & ECN (PREVENTATIVE)              │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

       [ INGRESS BUFFER QUEUE AT SWITCH PORT ]
       ┌──────────────────────────────────────────────────────────────────────────────────┐
       │ Ingress Buffer Space (Shared Memory Pool)                                        │
       ├─────────────────────────────────┬───────────────────────┬────────────────────────┤
       │ Headroom Buffer (PFC In-Flight) │ XOFF Threshold (Pause)│ ECN Marking Zone (RED) │
       │ [ Absorbs Wire Drain Packets ]  │ [ Generates 802.1Qbb ]│ [ Sets CE = 11 in IP ] │
       └─────────────────────────────────┴───────────────────────┴────────────────────────┘
                       ▲                             ▲                       ▲
                       │                             │                       │
               Buffer Limit (Drop!)            PFC XOFF Active         Buffer > Kmin
```

#### 1. Priority Flow Control (PFC, IEEE 802.1Qbb)
PFC is a hop-by-hop, link-level flow control mechanism that operates at the Ethernet Link Layer (Layer 2). Instead of pausing the entire physical link (as in legacy IEEE 802.3x PAUSE), PFC creates **8 independent virtual traffic classes (Class of Service, CoS 0–7)** mapped to 802.1Q VLAN Priority Code Point (PCP) bits:
* In typical AI and low-latency deployments, **CoS 3** is strictly dedicated to lossless RoCEv2 traffic, while CoS 0 carries loss-tolerant best-effort LAN traffic.
* When switch buffer occupancy for CoS 3 exceeds the **XOFF threshold**, the switch transmits an IEEE 802.1Qbb **PFC PAUSE frame** upstream to the sender.
* The upstream device (switch or RNIC) immediately pauses transmission of CoS 3 traffic for the specified pause quanta (expressed in units of 512 bit-times) while continuing to transmit best-effort traffic on other priority queues.
* When buffer occupancy falls below the **XON threshold**, a resume frame is sent, or the pause timer expires.

#### 2. Explicit Congestion Notification (ECN, RFC 3168) & DCQCN
While PFC prevents packet drops, excessive reliance on PFC induces severe pathologies, including **PFC Deadlocks** and **Pause Frame Storms**. To prevent buffers from reaching the PFC XOFF threshold, production fabrics deploy **Data Center Quantized Congestion Notification (DCQCN)**:
* Switches monitor queue depths. When buffer occupancy exceeds $K_{\min}$, the switch marks the 2-bit ECN field in the IP header of traversing packets with **Congestion Encountered (CE = `11`)** using a Random Early Detection (RED) algorithm.
* When the destination RNIC receives a packet with CE marked, it generates a high-priority **Congestion Notification Packet (CNP)** and routes it back to the transmitting RNIC.
* The transmitting RNIC throttles its injection rate using an additive-increase multiplicative-decrease (AIMD) hardware rate limiter, reducing queue build-up before PFC is ever triggered.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 One-Sided RDMA Latency Breakdown: Theoretical & Microarchitectural Bounds

The end-to-end latency of a one-sided RDMA Write ($T_{\text{RDMA\_WRITE}}$) is strictly deterministic and governed by physical PCIe bus transactions, serialization, and optical propagation delay.

$$\large T_{\text{RDMA\_WRITE}} = T_{\text{doorbell}} + T_{\text{PCIe\_DMA\_local}} + T_{\text{serialize}} + T_{\text{propagation}} + T_{\text{switch}} + T_{\text{PCIe\_DMA\_remote}}$$

Where:

1. **Doorbell Register MMIO Write ($T_{\text{doorbell}}$):** Time required for the CPU to execute an uncached write combining instruction (`sfence` + 64-bit store) to the RNIC PCIe BAR:
   $$T_{\text{doorbell}} \approx 30 - 50\,\text{ns}$$
2. **Local PCIe DMA Read ($T_{\text{PCIe\_DMA\_local}}$):** Time for the local RNIC to issue a PCIe Memory Read request, traverse the PCIe Root Complex, perform MTT page translation, and fetch payload data:
   $$T_{\text{PCIe\_DMA\_local}} = T_{\text{TLP\_overhead}} + T_{\text{MTT\_lookup}} + \frac{S}{\text{BW}_{\text{PCIe}}}$$
   For PCIe Gen 5 x16 ($\text{BW} \approx 64\,\text{GB/s}$), fetching a $64\,\text{byte}$ financial tick or tensor descriptor:
   $$T_{\text{PCIe\_DMA\_local}} = 100\,\text{ns} + 10\,\text{ns} + \frac{64\,\text{bytes}}{64\,\text{GB/s}} = 111\,\text{ns}$$
3. **Serialization Latency ($T_{\text{serialize}}$):** Time to push packet bits onto the physical medium:
   $$T_{\text{serialize}} = \frac{S_{\text{wire}}}{R_{\text{link}}}$$
   At $100\,\text{Gbps}$ line rate ($R_{\text{link}} = 12.5\,\text{bytes/ns}$), for a $64\,\text{B}$ payload + $54\,\text{B}$ RoCEv2 header + $8\,\text{B}$ preamble/FCS ($S_{\text{wire}} = 126\,\text{bytes}$):
   $$T_{\text{serialize}} = \frac{126\,\text{bytes}}{12.5\,\text{bytes/ns}} = 10.08\,\text{ns}$$
4. **Wire Propagation Latency ($T_{\text{propagation}}$):** Governed by the speed of light in optical fiber ($\approx 5.0\,\text{ns/meter}$) or direct attach copper DAC ($\approx 4.5\,\text{ns/meter}$):
   $$T_{\text{propagation}} = D \times \tau_{\text{medium}}$$
   For a $10\,\text{meter}$ data center intra-rack DAC link:
   $$T_{\text{propagation}} = 10\,\text{m} \times 4.5\,\text{ns/m} = 45\,\text{ns}$$
5. **Switch Cut-Through Latency ($T_{\text{switch}}$):** Modern high-performance switches (e.g., Broadcom Tomahawk 4/5, NVIDIA Quantum-2) operate in cut-through mode, forwarding packets as soon as destination headers are parsed:
   $$T_{\text{switch}} \approx 100 - 250\,\text{ns}$$
6. **Remote PCIe DMA Write ($T_{\text{PCIe\_DMA\_remote}}$):** Target RNIC receives the packet, validates the `rkey` in hardware ($< 10\,\text{ns}$), translates the destination virtual address via target MTT ($10\,\text{ns}$ hit), and executes a posted PCIe Memory Write TLP into target Host RAM:
   $$T_{\text{PCIe\_DMA\_remote}} \approx 80 - 120\,\text{ns}$$

#### Cumulative Latency Budget Comparison

$$\begin{aligned}
T_{\text{RDMA\_WRITE}} &= 40\,\text{ns} + 111\,\text{ns} + 10.08\,\text{ns} + 45\,\text{ns} + 150\,\text{ns} + 100\,\text{ns} \\
&= \mathbf{456.08\,\text{ns}} \quad (\mathbf{< 0.5\,\mu\text{s}})
\end{aligned}$$

Contrast this with standard POSIX TCP/IP on identical hardware:

$$T_{\text{POSIX\_TCP}} = T_{\text{syscall}} + T_{\text{TCP\_stack}} + T_{\text{interrupt}} + T_{\text{ksoftirqd}} + T_{\text{copy}} + T_{\text{context\_switch}} \approx \mathbf{6,500 - 12,000\,\text{ns}}$$

**One-sided RDMA delivers an order-of-magnitude ($> 15\times$) latency reduction and strictly bounds tail variance by eliminating software scheduling entirely.**

---

### 2.2 PFC Buffer Headroom Sizing and Propagation Mathematical Derivation

In a lossless Ethernet network, the switch buffer must be dimensioned with extreme mathematical precision. If the buffer is undersized, incoming packets will be dropped when PFC pause frames are in transit, triggering catastrophic RoCEv2 Go-Back-N retransmissions. If oversized, memory available for dynamic absorption is depleted, leading to premature congestion spread.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              THE PFC BUFFER HEADROOM DRAIN TIMELINE                                    │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

 Time ──────────────────────────────────────────────────────────────────────────────────────────────────►
 
 T0: Switch buffer crosses XOFF threshold. Switch issues 802.1Qbb PAUSE frame.
     │
     └──► T1: PAUSE frame serialization delay (T_tx_pause = 64 bytes / Link_Rate)
          │
          └──► T2: One-way propagation delay from Switch to Sender (D * tau)
               │
               └──► T3: Upstream Sender RNIC processes PAUSE frame (T_rnic_rx_delay)
                    │
                    └──► T4: Sender stops transmitting. BUT packets already in flight drain!
                         │   - Sender pipeline drain (T_tx_pipeline)
                         │   - In-flight packets already on wire (D * tau)
                         │
                         └──► T5: Last bit of in-flight data arrives at switch ingress buffer.
```

The minimum **Headroom Buffer ($B_{\text{headroom}}$)** is the exact volume of data that can arrive at the switch port after the buffer occupancy has breached the XOFF threshold:

$$\large B_{\text{headroom}} \ge C \times \left( 2 \cdot T_{\text{prop}} + T_{\text{switch\_tx\_pause}} + T_{\text{NIC\_reaction}} + T_{\text{NIC\_drain\_lag}} \right) + \text{MTU}$$

Where:
* $C$: Link transmission bandwidth (e.g., $100\,\text{Gbps} = 12.5\,\text{GB/s} = 12.5\,\text{bytes/ns}$).
* $T_{\text{prop}}$: Physical propagation delay over cable length $D$:
  $$T_{\text{prop}} = D \times \tau_{\text{cable}} \quad (\tau_{\text{cable}} \approx 5.0\,\text{ns/m for optical fiber}, 4.5\,\text{ns/m for copper})$$
* $T_{\text{switch\_tx\_pause}}$: Time for switch to transmit 64-byte pause frame:
  $$T_{\text{switch\_tx\_pause}} = \frac{64\,\text{bytes}}{C}$$
* $T_{\text{NIC\_reaction}}$: Hardware latency for RNIC MAC/ASIC to parse pause frame and halt scheduler ($\approx 50 - 150\,\text{ns}$).
* $T_{\text{NIC\_drain\_lag}}$: Time to complete transmission of packet already undergoing serialization in RNIC MAC FIFO:
  $$T_{\text{NIC\_drain\_lag}} = \frac{\text{MTU}}{C}$$
* $\text{MTU}$: Maximum Transmission Unit (typically $4096\,\text{bytes}$ or $9000\,\text{bytes}$ Jumbo Frames).

#### Production Numerical Example: 200GbE Optical Link (100 Meters)
* Link Bandwidth: $C = 200\,\text{Gbps} = 25.0\,\text{bytes/ns}$
* Cable Distance: $D = 100\,\text{meters}$ (optical, $\tau = 5.0\,\text{ns/m}$)
  $$T_{\text{prop}} = 100 \times 5.0 = 500\,\text{ns}$$
* Round-Trip Cable Delay: $2 \cdot T_{\text{prop}} = 1,000\,\text{ns}$
* Pause Frame Tx Time: $\frac{64\,\text{B}}{25\,\text{B/ns}} = 2.56\,\text{ns}$
* NIC Reaction Time: $T_{\text{NIC\_reaction}} = 120\,\text{ns}$
* Jumbo Frame MTU: $\text{MTU} = 9,216\,\text{bytes}$
* NIC Drain Lag: $\frac{9,216\,\text{B}}{25\,\text{B/ns}} = 368.64\,\text{ns}$

Substituting into the headroom formula:

$$\begin{aligned}
T_{\text{total\_drain}} &= 1,000\,\text{ns} + 2.56\,\text{ns} + 120\,\text{ns} + 368.64\,\text{ns} = 1,491.2\,\text{ns} \\
B_{\text{headroom}} &\ge (25.0\,\text{bytes/ns} \times 1,491.2\,\text{ns}) + 9,216\,\text{bytes} \\
B_{\text{headroom}} &\ge 37,280\,\text{bytes} + 9,216\,\text{bytes} = \mathbf{46,496\,\text{bytes}} \approx \mathbf{45.4\,\text{KB}}
\end{aligned}$$

**Engineering Invariant:** A network architect configuring a $200\,\text{Gbps}$ switch port over a $100\,\text{m}$ link must reserve **at least $46.5\,\text{KB}$ of dedicated headroom buffer per lossless priority queue**. Any buffer size configured below this mathematical threshold will drop packets during peak micro-bursts, violating the lossless contract.

---

### 2.3 Queue Pair Work Request Queue State Transition Model

The InfiniBand Architecture Specification dictates that an RNIC Queue Pair must transition through a deterministic Finite State Machine (FSM) before it is authorized to emit or consume network packets:

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              QUEUE PAIR (QP) FINITE STATE MACHINE (FSM)                                │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

               ┌────────────────────────────────────────────────────────┐
               │                        RESET (0)                       │
               │           [ Initial unconfigured state ]               │
               └───────────────────────────┬────────────────────────────┘
                                           │ ibv_modify_qp()
                                           ▼
               ┌────────────────────────────────────────────────────────┐
               │                        INIT (1)                        │
               │   [ Bound to Port & PKey; Receive WQEs can be posted ] │
               └───────────────────────────┬────────────────────────────┘
                                           │ ibv_modify_qp()
                                           ▼
               ┌────────────────────────────────────────────────────────┐
               │                        RTR (2)                         │
               │                 [ Ready To Receive ]                   │
               │      [ Configured with Remote QPN, GID, DLID ]         │
               └───────────────────────────┬────────────────────────────┘
                                           │ ibv_modify_qp()
                                           ▼
               ┌────────────────────────────────────────────────────────┐
               │                        RTS (3)                         │
               │                   [ Ready To Send ]                    │
               │   [ Send WQEs processed; One-Sided Operations Enabled ]│
               └───────────────┬────────────────────────┬───────────────┘
                               │                        │
       Orderly Drain Transition│                        │ Hardware Transmission Error / Retry Exceeded
                               ▼                        ▼
               ┌───────────────────────────┐  ┌───────────────────────────┐
               │          SQD (4)          │  │          ERR (6)          │
               │   [ Send Queue Drain ]    │  │   [ Catastrophic Error ]  │
               └───────────────────────────┘  │ [ All posted WQEs Flushed]│
                                              └───────────────────────────┘
```

The state transition logic satisfies the following formal invariants:
1. $\text{State}(QP) \in \{\text{RESET}, \text{INIT}, \text{RTR}, \text{RTS}, \text{SQD}, \text{SQE}, \text{ERR}\}$.
2. $\text{post\_send}(QP)$ is valid **if and only if** $\text{State}(QP) \in \{\text{RTS}, \text{SQD}\}$.
3. $\text{post\_recv}(QP)$ is valid **if and only if** $\text{State}(QP) \in \{\text{INIT}, \text{RTR}, \text{RTS}\}$.
4. If a reliable transport transaction exceeds the maximum retry limit without an ACK ($\text{retry\_cnt} > \text{retry\_max}$), the hardware automatically executes an atomic transition:
   $$\text{State}(QP) \longleftarrow \mathbf{ERR}$$
   All pending WQEs in both SQ and RQ are flushed to the Completion Queue with status:
   $$\text{Status}(WC) = \mathbf{IBV\_WC\_WR\_FLUSH\_ERR}$$

---

## 3. 🖼️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

### 3.1 End-to-End Remote Host Zero-CPU Memory Access Topology

```
+========================================================================================================================+
|                              END-TO-END ZERO-CPU ONE-SIDED RDMA WRITE HARDWARE ARCHITECTURE                            |
+========================================================================================================================+

    HOST A (Initiator / Compute Node)                                   HOST B (Target / Memory Node)
 +-----------------------------------------------+                 +-----------------------------------------------+
 | USER APPLICATION (Ring 3)                     |                 | USER APPLICATION (Ring 3)                     |
 | - Local Buffer: VA = 0x7FFF0000               |                 | - Pinned Target Buffer: VA = 0x7FFF8000       |
 | - Initiates: ibv_post_send(RDMA_WRITE)        |                 | - ZERO CPU INTERACTION DURING WRITE           |
 |   sg_list: [0x7FFF0000, len=1024, lkey=0x11]  |                 | - Host B CPU can run at 0% or execute compute |
 |   remote_addr: 0x7FFF8000, rkey=0x99          |                 +-----------------------------------------------+
 +-----------------------┬-----------------------+                                         ▲
                         │ Direct MMIO Doorbell Write                                      │ PCIe Gen 5 DMA Write
                         │ (Bypasses Local OS Kernel!)                                     │ (Target CPU Bypassed!)
 +-----------------------▼-----------------------+                 +-----------------------┴-----------------------+
 | LOCAL RNIC (e.g. NVIDIA ConnectX-7)           |                 | TARGET RNIC (e.g. NVIDIA ConnectX-7)           |
 | ┌───────────────────────────────────────────┐ |                 | ┌───────────────────────────────────────────┐ |
 | │ Hardware Doorbell FIFO Queue              │ |                 | │ Remote Key (rkey) Security Validation Unit│ |
 | └─────────────────────┬─────────────────────┘ |                 | │ - Checks rkey=0x99 against PD Permissions │ |
 |                       │ Hardware Trigger      |                 | └─────────────────────┬─────────────────────┘ |
 | ┌─────────────────────▼─────────────────────┐ |                 |                       │ Key Validated         |
 | │ PCIe DMA Engine                           │ |                 | ┌─────────────────────▼─────────────────────┐ |
 | │ - Issues PCIe Memory Read to Host A RAM   │ |                 | │ Memory Translation Table (MTT) Engine     │ |
 | └─────────────────────┬─────────────────────┘ |                 | │ - Translates VA 0x7FFF8000 -> Phys Bus PA │ |
 |                       │ Payload Fetched       |                 | └─────────────────────┬─────────────────────┘ |
 | ┌─────────────────────▼─────────────────────┐ |                 |                       │ Bus Address Resolved  |
 | │ RoCEv2 Encapsulation Engine               │ |                 | ┌─────────────────────▼─────────────────────┐ |
 | │ - Appends: Eth + VLAN + IP + UDP(4791) +  │ |                 | │ PCIe DMA Master Engine                    │ |
 | │   BTH + RETH (VA + rkey) + ICRC           │ |                 | │ - Executes Direct DMA Write into Host B   │ |
 | └─────────────────────┬─────────────────────┘ |                 | └───────────────────────────────────────────┘ |
 +-----------------------┼-----------------------+                 +-----------------------▲-----------------------+
                         │                                                                 │
                         │ RoCEv2 Line-Rate Packet Wire Flow                               │
                         ▼                                                                 │
               +===========================================================================┴===+
               |                  LOSSLESS LEAF-SPINE SWITCH FABRIC (ROCEV2)                   |
               | - Priority Flow Control (IEEE 802.1Qbb): Dedicated Priority CoS 3             |
               | - Explicit Congestion Notification (RFC 3168): RED marking Kmin < Q < Kmax     |
               | - Strict Invariant: Zero packet drops across entire cluster fabric            |
               +===============================================================================+
```

---

### 3.2 Queue Pair (QP), Completion Queue (CQ) & Memory Region (MR) Structural Layout

```
+========================================================================================================================+
|                        VERBS ARCHITECTURAL DATA STRUCTURES & MEMORY-MAPPED REGISTERS                           |
+========================================================================================================================+

                   PROTECTION DOMAIN (PD: id = 0x5501)
 ┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
 │                                                                                                   │
 │  MEMORY REGION (MR)                                    QUEUE PAIR (QP: id = 0x0042)               │
 │  ┌──────────────────────────────────────────┐          ┌────────────────────────────────────────┐ │
 │  │ Virtual Address Range:                   │          │ SEND QUEUE (SQ: Ring Buffer)           │ │
 │  │   [0x7FFF00000000 - 0x7FFF00040000]      │          │   Head ──► [ WQE 0: RDMA_WRITE ]       │ │
 │  │ Length: 256 KB (Pinned via mlockall)     │          │            [ WQE 1: RDMA_READ  ]       │ │
 │  │ Access Permissions:                      │          │   Tail ──► [ WQE 2: Free Slot  ]       │ │
 │  │   LOCAL_WRITE | REMOTE_WRITE | REMOTE_RD │          │                                        │ │
 │  │ Hardware Keys:                           │          │ RECEIVE QUEUE (RQ: Ring Buffer)        │ │
 │  │   lkey: 0x1002A  |  rkey: 0xB5A7E        │          │   Head ──► [ WQE 0: RECV Buffer ]      │ │
 │  └──────────────────┬───────────────────────┘          │   Tail ──► [ WQE 1: Free Slot   ]      │ │
 │                     │                                  └───────────────────┬────────────────────┘ │
 │                     ▼                                                      │                      │
 │  MEMORY TRANSLATION TABLE (MTT)                                            │ Bound via PD         │
 │  ┌──────────────────────────────────────────┐                              │                      │
 │  │ Page 0 (VA: +0x0000) ──► Phys PA: 0x8100 │                              │                      │
 │  │ Page 1 (VA: +0x1000) ──► Phys PA: 0x8200 │                              │                      │
 │  │ Page 2 (VA: +0x2000) ──► Phys PA: 0x9500 │                              │                      │
 │  └──────────────────────────────────────────┘                              │                      │
 └────────────────────────────────────────────────────────────────────────────┼──────────────────────┘
                                                                              │
                                                                              ▼
                                                               COMPLETION QUEUE (CQ: id = 0x0099)
                                                               ┌────────────────────────────────────┐
                                                               │ Circular Ring of Work Completions  │
                                                               │  [ CQE 0: wr_id=101, SUCCESS, 64B] │
                                                               │  [ CQE 1: wr_id=102, SUCCESS, 128B]│
                                                               │  [ CQE 2: Free Slot              ] │
                                                               │ Non-blocking poll via ibv_poll_cq()│
                                                               └────────────────────────────────────┘
```

---

### 3.3 RoCEv2 Complete Wire Frame Specification

```
+========================================================================================================================+
|                                    ROCEV2 PACKET BIT-LEVEL ON-THE-WIRE SPECIFICATION                                   |
+========================================================================================================================+

 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                       Destination MAC (48 bits)               |
|                               +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                               |       Source MAC (48 bits)    |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+                               +
|                                                               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   TPID = 0x8100 (802.1Q)      | PCP=3 |D|     VLAN ID         | IEEE 802.1Q VLAN Tag (CoS 3)
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   EtherType = 0x0800 (IPv4)   |Version|  IHL  |   DSCP    |ECN| DSCP AF31 (26) + ECN (00/10/11)
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|         Total Length          |         Identification        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|Flags|   Fragment Offset       |  TTL = 64     | Protocol = 17 | UDP Protocol (17)
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|         Header Checksum       |       Source IP Address       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|       Source IP (cont)        |     Destination IP Address    |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|     Destination IP (cont)     |   UDP Source Port (Hash/ECMP) | Dynamic Hash for ECMP Spreading
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|  UDP Dest Port = 4791 (RoCEv2)|          UDP Length           | Standard RoCEv2 Destination Port
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|         UDP Checksum          | Opcode (RDMA_WRITE=0x0A etc.) | BTH (Base Transport Header)
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|S|M|Pad| TVer  |       Partition Key (P_Key = 0xFFFF)          |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| Reserved (8)  |        Destination Queue Pair Number (24 bits)|
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|A| Reserved(7) |     Packet Sequence Number (PSN, 24 bits)     | Acknowledge Request Bit (A)
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                   Target Virtual Address (64 bits)            | RETH (RDMA Extended Transport)
|                                                               | (Present in RDMA WRITE / READ)
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                     Remote Access Key (rkey, 32 bits)         | Validated by Target RNIC
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                         DMA Length (32 bits)                  | Exact Byte Count to Transfer
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                                                               |
|             PAYLOAD DATA (Zero-Copy Target Memory)            | Direct Overwrite into Target RAM
|                                                               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                Invariant CRC (ICRC, 32 bits)                  | CRC over BTH + Payload
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                Ethernet Frame Check Sequence (FCS)            | Standard 802.3 Ethernet CRC
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

The companion production simulator is fully implemented in modern C++20 and verified under `clang++ -std=c++20 -O3 -pthread -Wall -Wextra -Werror`. 

The source file is located at:
[`day_86_rdma_rocev2_verbs_simulator.cpp`](file:///Users/thaihai-swe/Desktop/my-prompt/CS_AND_SYSTEMS_ENGINEERING/PILLAR_14_ULTRA_LOW_LATENCY_AND_KERNEL_BYPASS/day_86_rdma_rocev2_verbs_simulator.cpp)

Below is the complete, untruncated implementation:

```cpp
/**
 * ====================================================================================================
 * DAY 86 STANDALONE LAB: RDMA, ROCEV2 & VERBS ARCHITECTURE SIMULATOR
 * ====================================================================================================
 * File: day_86_rdma_rocev2_verbs_simulator.cpp
 * Pillar: 14 (Ultra-Low Latency, Kernel Bypass & High-Frequency Systems)
 *
 * Description:
 *   Production-grade modern C++20 simulation of Remote Direct Memory Access (RDMA)
 *   over Converged Ethernet (RoCEv2) and the InfiniBand Verbs architecture.
 *
 * Microarchitectural Subsystems Simulated:
 *   1. Memory Region (MR) Registration: Pinned virtual buffers, Local Keys (lkey),
 *      Remote Keys (rkey), and RNIC Memory Translation Tables (MTT).
 *   2. Queue Pair (QP) State Machine: RESET -> INIT -> RTR -> RTS -> ERR.
 *   3. Send / Receive Queues & Completion Queues (CQ) with busy-wait polling (ibv_poll_cq).
 *   4. Zero-Copy Remote Direct Memory Access (RDMA_WRITE, RDMA_READ, ATOMIC_CAS) bypassing remote CPU.
 *   5. Two-Sided Message Passing (SEND / RECEIVE) requiring remote CPU WQE management.
 *   6. RoCEv2 Network Framing: 802.1Q VLAN (PCP), IPv4 (DSCP/ECN), UDP (Port 4791), BTH, RETH.
 *   7. Lossless Ethernet Dynamics: Priority Flow Control (PFC, 802.1Qbb), PAUSE frame
 *      headroom sizing, Explicit Congestion Notification (ECN/DCQCN), and PFC deadlock detection.
 *   8. Hardware Protection Keys: Detection and rejection of invalid lkey, rkey, and permissions.
 *   9. PCIe DMA Subsystem: Modeling PCIe Gen 5 x16 bandwidth, TLP overhead, and MTT cache hit/miss.
 *
 * Compilation:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra -Werror day_86_rdma_rocev2_verbs_simulator.cpp -o day_86_rdma_sim
 * ====================================================================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <memory>
#include <array>
#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include <deque>
#include <unordered_map>
#include <iomanip>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <algorithm>
#include <numeric>
#include <random>
#include <sstream>
#include <optional>

namespace rdma_sim {

// ============================================================================
// 1. CONSTANTS, ENUMS & VERBS DEFINITIONS
// ============================================================================

constexpr uint16_t ROCEV2_UDP_PORT = 4791;
constexpr size_t PAGE_SIZE_BYTES = 4096;
constexpr double PCIE_GEN5_X16_GBPS = 64.0; // ~64 GB/s theoretical bidirectional
constexpr uint64_t PCIE_TLP_LATENCY_NS = 120; // Host-to-device PCIe roundtrip overhead
constexpr uint64_t MTT_CACHE_HIT_NS = 10;
constexpr uint64_t MTT_CACHE_MISS_NS = 140;

enum class QpState : uint8_t {
    RESET = 0,
    INIT,
    RTR, // Ready To Receive
    RTS, // Ready To Send
    SQD, // Send Queue Draining
    SQE, // Send Queue Error
    ERR  // Error
};

inline const char* qp_state_to_string(QpState s) {
    switch (s) {
        case QpState::RESET: return "RESET";
        case QpState::INIT:  return "INIT";
        case QpState::RTR:   return "RTR";
        case QpState::RTS:   return "RTS";
        case QpState::SQD:   return "SQD";
        case QpState::SQE:   return "SQE";
        case QpState::ERR:   return "ERR";
    }
    return "UNKNOWN";
}

enum class WrOpcode : uint8_t {
    RDMA_WRITE = 0,
    RDMA_WRITE_WITH_IMM,
    RDMA_READ,
    SEND,
    SEND_WITH_IMM,
    ATOMIC_CMP_AND_SWP,
    ATOMIC_FETCH_AND_ADD
};

inline const char* opcode_to_string(WrOpcode op) {
    switch (op) {
        case WrOpcode::RDMA_WRITE:          return "RDMA_WRITE";
        case WrOpcode::RDMA_WRITE_WITH_IMM: return "RDMA_WRITE_WITH_IMM";
        case WrOpcode::RDMA_READ:           return "RDMA_READ";
        case WrOpcode::SEND:                return "SEND";
        case WrOpcode::SEND_WITH_IMM:       return "SEND_WITH_IMM";
        case WrOpcode::ATOMIC_CMP_AND_SWP:  return "ATOMIC_CMP_AND_SWP";
        case WrOpcode::ATOMIC_FETCH_AND_ADD:return "ATOMIC_FETCH_AND_ADD";
    }
    return "UNKNOWN";
}

enum class WcStatus : uint8_t {
    SUCCESS = 0,
    LOC_LEN_ERR,
    LOC_PROT_ERR,
    WR_FLUSH_ERR,
    REM_ACCESS_ERR,
    REM_OP_ERR,
    RETRY_EXC_ERR,
    CQ_OVERFLOW_ERR
};

inline const char* wc_status_to_string(WcStatus st) {
    switch (st) {
        case WcStatus::SUCCESS:         return "IBV_WC_SUCCESS";
        case WcStatus::LOC_LEN_ERR:     return "IBV_WC_LOC_LEN_ERR";
        case WcStatus::LOC_PROT_ERR:    return "IBV_WC_LOC_PROT_ERR";
        case WcStatus::WR_FLUSH_ERR:    return "IBV_WC_WR_FLUSH_ERR";
        case WcStatus::REM_ACCESS_ERR:  return "IBV_WC_REM_ACCESS_ERR";
        case WcStatus::REM_OP_ERR:      return "IBV_WC_REM_OP_ERR";
        case WcStatus::RETRY_EXC_ERR:   return "IBV_WC_RETRY_EXC_ERR";
        case WcStatus::CQ_OVERFLOW_ERR: return "IBV_WC_CQ_OVERFLOW_ERR";
    }
    return "UNKNOWN";
}

enum AccessFlags : uint32_t {
    IBV_ACCESS_LOCAL_WRITE   = (1 << 0),
    IBV_ACCESS_REMOTE_WRITE  = (1 << 1),
    IBV_ACCESS_REMOTE_READ   = (1 << 2),
    IBV_ACCESS_REMOTE_ATOMIC = (1 << 3)
};

enum SendFlags : uint32_t {
    IBV_SEND_NO_FLAGS  = 0,
    IBV_SEND_SIGNALED  = (1 << 0),
    IBV_SEND_INLINE    = (1 << 1),
    IBV_SEND_SOLICITED = (1 << 2)
};

// ============================================================================
// 2. VERBS WORK REQUESTS, WORK COMPLETIONS & SGE
// ============================================================================

struct ScatterGatherElement {
    uint64_t addr{0};
    uint32_t length{0};
    uint32_t lkey{0};
};

struct SendWorkRequest {
    uint64_t wr_id{0};
    WrOpcode opcode{WrOpcode::SEND};
    uint32_t send_flags{IBV_SEND_SIGNALED};
    std::vector<ScatterGatherElement> sg_list;
    uint64_t remote_addr{0};
    uint32_t rkey{0};
    uint32_t imm_data{0};
    uint64_t compare_add{0};
    uint64_t swap{0};
};

struct RecvWorkRequest {
    uint64_t wr_id{0};
    std::vector<ScatterGatherElement> sg_list;
};

struct WorkCompletion {
    uint64_t wr_id{0};
    WcStatus status{WcStatus::SUCCESS};
    WrOpcode opcode{WrOpcode::SEND};
    uint32_t vendor_err{0};
    uint32_t byte_len{0};
    uint32_t imm_data{0};
    uint32_t qp_num{0};
    uint32_t src_qp{0};
    uint64_t latency_ns{0};
};

// ============================================================================
// 3. MEMORY REGION (MR), PROTECTION DOMAIN (PD) & MEMORY TRANSLATION TABLE (MTT)
// ============================================================================

class MemoryRegion {
public:
    MemoryRegion(uint32_t pd_id, void* buffer, size_t length, uint32_t access_flags, uint32_t lkey, uint32_t rkey)
        : pd_id_(pd_id),
          virt_addr_(reinterpret_cast<uintptr_t>(buffer)),
          length_(length),
          access_flags_(access_flags),
          lkey_(lkey),
          rkey_(rkey),
          buffer_ptr_(static_cast<uint8_t*>(buffer))
    {
        // Populate simulated MTT (virtual page to physical page mapping)
        size_t num_pages = (length_ + PAGE_SIZE_BYTES - 1) / PAGE_SIZE_BYTES;
        physical_pages_.reserve(num_pages);
        for (size_t i = 0; i < num_pages; ++i) {
            uint64_t phys_bus_addr = 0x800000000000ULL + (static_cast<uint64_t>(lkey_) * 0x100000ULL) + (i * PAGE_SIZE_BYTES);
            physical_pages_.push_back(phys_bus_addr);
        }
    }

    uint32_t pd_id() const { return pd_id_; }
    uintptr_t virt_addr() const { return virt_addr_; }
    size_t length() const { return length_; }
    uint32_t access_flags() const { return access_flags_; }
    uint32_t lkey() const { return lkey_; }
    uint32_t rkey() const { return rkey_; }
    uint8_t* raw_buffer() { return buffer_ptr_; }
    const uint8_t* raw_buffer() const { return buffer_ptr_; }

    bool contains_range(uintptr_t addr, size_t len) const {
        if (addr < virt_addr_) return false;
        if (addr + len > virt_addr_ + length_) return false;
        return true;
    }

    uint64_t translate_virtual_to_physical(uintptr_t addr) const {
        if (addr < virt_addr_ || addr >= virt_addr_ + length_) return 0;
        size_t offset = addr - virt_addr_;
        size_t page_idx = offset / PAGE_SIZE_BYTES;
        size_t page_offset = offset % PAGE_SIZE_BYTES;
        return physical_pages_[page_idx] + page_offset;
    }

private:
    uint32_t pd_id_{0};
    uintptr_t virt_addr_{0};
    size_t length_{0};
    uint32_t access_flags_{0};
    uint32_t lkey_{0};
    uint32_t rkey_{0};
    uint8_t* buffer_ptr_{nullptr};
    std::vector<uint64_t> physical_pages_;
};

class ProtectionDomain {
public:
    explicit ProtectionDomain(uint32_t id) : id_(id) {}
    uint32_t id() const { return id_; }

    std::shared_ptr<MemoryRegion> register_memory(void* buffer, size_t length, uint32_t access_flags) {
        static std::atomic<uint32_t> next_key{1001};
        uint32_t lkey = next_key.fetch_add(1, std::memory_order_relaxed);
        uint32_t rkey = (access_flags & (IBV_ACCESS_REMOTE_WRITE | IBV_ACCESS_REMOTE_READ | IBV_ACCESS_REMOTE_ATOMIC)) 
                        ? (lkey ^ 0xA5A5A5A5) : 0;
        auto mr = std::make_shared<MemoryRegion>(id_, buffer, length, access_flags, lkey, rkey);
        registered_regions_[lkey] = mr;
        if (rkey != 0) {
            remote_regions_[rkey] = mr;
        }
        return mr;
    }

    std::shared_ptr<MemoryRegion> lookup_by_lkey(uint32_t lkey) const {
        auto it = registered_regions_.find(lkey);
        if (it != registered_regions_.end()) return it->second;
        return nullptr;
    }

    std::shared_ptr<MemoryRegion> lookup_by_rkey(uint32_t rkey) const {
        auto it = remote_regions_.find(rkey);
        if (it != remote_regions_.end()) return it->second;
        return nullptr;
    }

private:
    uint32_t id_;
    std::unordered_map<uint32_t, std::shared_ptr<MemoryRegion>> registered_regions_;
    std::unordered_map<uint32_t, std::shared_ptr<MemoryRegion>> remote_regions_;
};

// ============================================================================
// 4. COMPLETION QUEUE (CQ)
// ============================================================================

class CompletionQueue {
public:
    CompletionQueue(uint32_t id, size_t capacity)
        : id_(id), capacity_(capacity) {}

    uint32_t id() const { return id_; }
    size_t capacity() const { return capacity_; }

    bool push_completion(const WorkCompletion& wc) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.size() >= capacity_) {
            overflow_occurred_.store(true, std::memory_order_release);
            return false; // CQ Overflow
        }
        queue_.push_back(wc);
        return true;
    }

    int poll_cq(int max_entries, std::vector<WorkCompletion>& completions) {
        std::lock_guard<std::mutex> lock(mutex_);
        int polled = 0;
        while (!queue_.empty() && polled < max_entries) {
            completions.push_back(queue_.front());
            queue_.pop_front();
            polled++;
        }
        return polled;
    }

    bool has_overflowed() const {
        return overflow_occurred_.load(std::memory_order_acquire);
    }

    void reset_overflow() {
        overflow_occurred_.store(false, std::memory_order_release);
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

private:
    uint32_t id_{0};
    size_t capacity_{0};
    mutable std::mutex mutex_;
    std::deque<WorkCompletion> queue_;
    std::atomic<bool> overflow_occurred_{false};
};

// ============================================================================
// 5. ROCEV2 PACKET HEADER FORMATS & WIRE PROTOCOL
// ============================================================================

#pragma pack(push, 1)

struct EthernetVlanHeader {
    uint8_t  dest_mac[6]{0};
    uint8_t  src_mac[6]{0};
    uint16_t tpid{0x8100}; // 802.1Q VLAN Tag
    uint16_t tci{0};       // PCP (Priority Code Point: 3 bits for RDMA/RoCEv2) + DEI + VID
    uint16_t ether_type{0x0800}; // IPv4
};

struct Ipv4Header {
    uint8_t  version_ihl{0x45};
    uint8_t  dscp_ecn{0};  // DSCP (6 bits) + ECN (2 bits: 00=Non-ECT, 10=ECT(0), 11=CE)
    uint16_t total_length{0};
    uint16_t identification{0};
    uint16_t flags_fragment{0x4000}; // Don't Fragment
    uint8_t  ttl{64};
    uint8_t  protocol{17}; // UDP
    uint16_t checksum{0};
    uint32_t src_ip{0};
    uint32_t dest_ip{0};
};

struct UdpHeader {
    uint16_t src_port{0};
    uint16_t dest_port{ROCEV2_UDP_PORT}; // 4791
    uint16_t length{0};
    uint16_t checksum{0};
};

struct BaseTransportHeader { // BTH (12 bytes)
    uint8_t  opcode{0};
    uint8_t  flags{0};      // Solicited (1), MigReq (1), PadCount (2), TVer (4)
    uint16_t partition_key{0xFFFF};
    uint8_t  reserved{0};
    uint8_t  dest_qp[3]{0}; // 24-bit Destination QP Number
    uint8_t  ack_req{0};    // 1-bit Acknowledge Request
    uint8_t  psn[3]{0};     // 24-bit Packet Sequence Number
};

struct RdmaExtendedTransportHeader { // RETH (16 bytes)
    uint64_t virtual_address{0};
    uint32_t remote_key{0};
    uint32_t dma_length{0};
};

#pragma pack(pop)

struct RoCEv2Frame {
    EthernetVlanHeader eth;
    Ipv4Header         ip;
    UdpHeader          udp;
    BaseTransportHeader bth;
    std::optional<RdmaExtendedTransportHeader> reth;
    std::vector<uint8_t> payload;
    uint32_t           icrc{0};

    size_t wire_size() const {
        return sizeof(EthernetVlanHeader) + sizeof(Ipv4Header) + sizeof(UdpHeader) +
               sizeof(BaseTransportHeader) + (reth.has_value() ? sizeof(RdmaExtendedTransportHeader) : 0) +
               payload.size() + 4 /* ICRC */ + 4 /* FCS */;
    }
};

// ============================================================================
// 6. LOSSLESS ETHERNET FABRIC: PFC, PAUSE FRAMES & ECN CONGESTION SIMULATOR
// ============================================================================

struct FabricMetrics {
    std::atomic<uint64_t> total_packets_routed{0};
    std::atomic<uint64_t> pfc_pause_frames_generated{0};
    std::atomic<uint64_t> pfc_pause_duration_ns{0};
    std::atomic<uint64_t> ecn_marked_packets{0};
    std::atomic<uint64_t> packets_dropped{0};
    std::atomic<uint64_t> deadlock_cycles_detected{0};
};

class LosslessSwitchPort {
public:
    LosslessSwitchPort(size_t buffer_limit_bytes, size_t pfc_xoff_threshold, size_t pfc_xon_threshold,
                       size_t ecn_kmin, size_t ecn_kmax)
        : buffer_limit_bytes_(buffer_limit_bytes),
          pfc_xoff_threshold_(pfc_xoff_threshold),
          pfc_xon_threshold_(pfc_xon_threshold),
          ecn_kmin_(ecn_kmin),
          ecn_kmax_(ecn_kmax) {}

    bool ingress_packet(RoCEv2Frame& packet, FabricMetrics& metrics, uint64_t current_time_ns) {
        size_t pkt_len = packet.wire_size();

        // Check if buffer is completely exhausted (fatal packet drop in non-hardened switch)
        if (current_occupancy_bytes_ + pkt_len > buffer_limit_bytes_) {
            metrics.packets_dropped.fetch_add(1, std::memory_order_relaxed);
            return false;
        }

        // Enqueue packet
        current_occupancy_bytes_ += pkt_len;
        metrics.total_packets_routed.fetch_add(1, std::memory_order_relaxed);

        // ECN Marking Logic (RED algorithm according to RFC 3168 / DCQCN)
        if (current_occupancy_bytes_ > ecn_kmin_) {
            if (current_occupancy_bytes_ >= ecn_kmax_) {
                // Mark CE (11) deterministically
                packet.ip.dscp_ecn = (packet.ip.dscp_ecn & 0xFC) | 0x03;
                metrics.ecn_marked_packets.fetch_add(1, std::memory_order_relaxed);
            } else {
                // Probabilistic marking between Kmin and Kmax
                double p = static_cast<double>(current_occupancy_bytes_ - ecn_kmin_) /
                           static_cast<double>(ecn_kmax_ - ecn_kmin_);
                if (prob_dist_(rng_) < p) {
                    packet.ip.dscp_ecn = (packet.ip.dscp_ecn & 0xFC) | 0x03;
                    metrics.ecn_marked_packets.fetch_add(1, std::memory_order_relaxed);
                }
            }
        }

        // Priority Flow Control (PFC, IEEE 802.1Qbb) trigger
        if (current_occupancy_bytes_ >= pfc_xoff_threshold_ && !pfc_pause_active_) {
            pfc_pause_active_ = true;
            metrics.pfc_pause_frames_generated.fetch_add(1, std::memory_order_relaxed);
            pause_start_ns_ = current_time_ns;
            // Standard PAUSE quanta: 65535 * 512 bit-times (~335 us at 100GbE)
            pfc_pause_remaining_ns_ = 335000;
            metrics.pfc_pause_duration_ns.fetch_add(pfc_pause_remaining_ns_, std::memory_order_relaxed);
        }

        return true;
    }

    void drain_bytes(size_t bytes, uint64_t elapsed_ns) {
        if (bytes >= current_occupancy_bytes_) {
            current_occupancy_bytes_ = 0;
        } else {
            current_occupancy_bytes_ -= bytes;
        }

        // Check if occupancy dropped below XON threshold to release PAUSE
        if (pfc_pause_active_ && current_occupancy_bytes_ <= pfc_xon_threshold_) {
            pfc_pause_active_ = false;
            pfc_pause_remaining_ns_ = 0;
        } else if (pfc_pause_active_) {
            if (elapsed_ns >= pfc_pause_remaining_ns_) {
                pfc_pause_remaining_ns_ = 0;
                pfc_pause_active_ = false;
            } else {
                pfc_pause_remaining_ns_ -= elapsed_ns;
            }
        }
    }

    void reset_buffer() {
        current_occupancy_bytes_ = 0;
        pfc_pause_active_ = false;
        pause_start_ns_ = 0;
        pfc_pause_remaining_ns_ = 0;
    }

    bool is_pfc_paused() const { return pfc_pause_active_; }
    size_t current_occupancy() const { return current_occupancy_bytes_; }
    size_t buffer_limit() const { return buffer_limit_bytes_; }
    size_t xoff_threshold() const { return pfc_xoff_threshold_; }

private:
    size_t buffer_limit_bytes_{0};
    size_t pfc_xoff_threshold_{0};
    size_t pfc_xon_threshold_{0};
    size_t ecn_kmin_{0};
    size_t ecn_kmax_{0};

    size_t current_occupancy_bytes_{0};
    bool pfc_pause_active_{false};
    uint64_t pause_start_ns_{0};
    uint64_t pfc_pause_remaining_ns_{0};

    std::mt19937 rng_{1337};
    std::uniform_real_distribution<double> prob_dist_{0.0, 1.0};
};

// ============================================================================
// 7. RDMA NETWORK INTERFACE CARD (RNIC) & PCIE ENGINE
// ============================================================================

class HostNode; // Forward declaration

class RNIC {
public:
    RNIC(uint32_t rnic_id, HostNode* parent_host);

    uint32_t id() const { return rnic_id_; }
    HostNode* host() const { return host_; }

    // MTT Caching Engine
    bool lookup_mtt(uintptr_t vaddr, uint64_t& paddr, uint64_t& access_latency_ns) {
        uintptr_t page_num = vaddr / PAGE_SIZE_BYTES;
        auto it = mtt_tlb_cache_.find(page_num);
        if (it != mtt_tlb_cache_.end()) {
            paddr = it->second;
            access_latency_ns += MTT_CACHE_HIT_NS;
            mtt_cache_hits_++;
            return true;
        }
        // Cache miss: initiate PCIe memory walk to Host RAM
        access_latency_ns += MTT_CACHE_MISS_NS;
        mtt_cache_misses_++;
        return false;
    }

    void insert_mtt(uintptr_t vaddr, uint64_t paddr) {
        uintptr_t page_num = vaddr / PAGE_SIZE_BYTES;
        mtt_tlb_cache_[page_num] = paddr;
    }

    // Hardware DMA transfer simulation
    uint64_t calculate_dma_time_ns(size_t bytes) const {
        // PCIe Gen 5 x16: ~64 GB/s = 64 bytes/ns
        double transfer_time = static_cast<double>(bytes) / PCIE_GEN5_X16_GBPS;
        return PCIE_TLP_LATENCY_NS + static_cast<uint64_t>(transfer_time);
    }

    uint64_t mtt_hits() const { return mtt_cache_hits_; }
    uint64_t mtt_misses() const { return mtt_cache_misses_; }

private:
    uint32_t rnic_id_{0};
    HostNode* host_{nullptr};
    std::unordered_map<uintptr_t, uint64_t> mtt_tlb_cache_;
    uint64_t mtt_cache_hits_{0};
    uint64_t mtt_cache_misses_{0};
};

// ============================================================================
// 8. HOST NODE (CPU CORES, RAM & ZERO-CPU TRACKING)
// ============================================================================

class HostNode {
public:
    HostNode(std::string name, uint32_t host_id)
        : name_(std::move(name)), host_id_(host_id) {
        rnic_ = std::make_unique<RNIC>(host_id_ + 10, this);
        pd_ = std::make_unique<ProtectionDomain>(host_id_ + 100);
    }

    const std::string& name() const { return name_; }
    uint32_t id() const { return host_id_; }
    RNIC* rnic() { return rnic_.get(); }
    ProtectionDomain* pd() { return pd_.get(); }

    // Zero-CPU Activity Tracking
    void increment_cpu_work_ticks(uint64_t ticks = 1) {
        cpu_work_ticks_.fetch_add(ticks, std::memory_order_relaxed);
    }

    uint64_t get_cpu_work_ticks() const {
        return cpu_work_ticks_.load(std::memory_order_relaxed);
    }

    void reset_cpu_work_ticks() {
        cpu_work_ticks_.store(0, std::memory_order_relaxed);
    }

    // Allocate pinned host memory buffer
    std::shared_ptr<MemoryRegion> allocate_and_register_mr(size_t size_bytes, uint32_t access_flags) {
        auto mem_holder = std::make_shared<std::vector<uint8_t>>(size_bytes, 0);
        allocated_buffers_.push_back(mem_holder);
        auto mr = pd_->register_memory(mem_holder->data(), size_bytes, access_flags);

        // Pre-populate RNIC MTT cache for hot pages
        for (size_t offset = 0; offset < size_bytes; offset += PAGE_SIZE_BYTES) {
            uintptr_t va = mr->virt_addr() + offset;
            uint64_t pa = mr->translate_virtual_to_physical(va);
            rnic_->insert_mtt(va, pa);
        }
        return mr;
    }

private:
    std::string name_;
    uint32_t host_id_{0};
    std::unique_ptr<RNIC> rnic_;
    std::unique_ptr<ProtectionDomain> pd_;
    std::vector<std::shared_ptr<std::vector<uint8_t>>> allocated_buffers_;
    std::atomic<uint64_t> cpu_work_ticks_{0};
};

RNIC::RNIC(uint32_t rnic_id, HostNode* parent_host)
    : rnic_id_(rnic_id), host_(parent_host) {}

// ============================================================================
// 9. QUEUE PAIR (QP) ARCHITECTURE & STATE MACHINE
// ============================================================================

class QueuePair {
public:
    QueuePair(uint32_t qp_num, HostNode* local_host, CompletionQueue* send_cq, CompletionQueue* recv_cq,
              size_t max_sq_wr = 128, size_t max_rq_wr = 128)
        : qp_num_(qp_num),
          local_host_(local_host),
          send_cq_(send_cq),
          recv_cq_(recv_cq),
          max_sq_wr_(max_sq_wr),
          max_rq_wr_(max_rq_wr) {}

    uint32_t qp_num() const { return qp_num_; }
    QpState state() const { return state_; }
    HostNode* host() const { return local_host_; }
    CompletionQueue* send_cq() { return send_cq_; }
    CompletionQueue* recv_cq() { return recv_cq_; }
    uint32_t remote_qp_num() const { return remote_qp_num_; }
    QueuePair* remote_qp() const { return remote_qp_peer_; }

    // IB Verbs State Machine Transitions: RESET -> INIT -> RTR -> RTS
    bool modify_qp_to_init() {
        if (state_ != QpState::RESET) return false;
        state_ = QpState::INIT;
        return true;
    }

    bool modify_qp_to_rtr(QueuePair* remote_peer) {
        if (state_ != QpState::INIT) return false;
        remote_qp_peer_ = remote_peer;
        remote_qp_num_ = remote_peer->qp_num();
        state_ = QpState::RTR;
        return true;
    }

    bool modify_qp_to_rts() {
        if (state_ != QpState::RTR) return false;
        state_ = QpState::RTS;
        return true;
    }

    void modify_qp_to_err() {
        state_ = QpState::ERR;
    }

    // ibv_post_send: Posts Work Requests to Send Queue
    bool post_send(const SendWorkRequest& wr) {
        if (state_ != QpState::RTS) {
            return false;
        }
        std::lock_guard<std::mutex> lock(sq_mutex_);
        if (sq_.size() >= max_sq_wr_) {
            return false; // SQ full
        }
        sq_.push_back(wr);
        return true;
    }

    // ibv_post_recv: Posts Work Requests to Receive Queue
    bool post_recv(const RecvWorkRequest& wr) {
        if (state_ != QpState::INIT && state_ != QpState::RTR && state_ != QpState::RTS) {
            return false;
        }
        std::lock_guard<std::mutex> lock(rq_mutex_);
        if (rq_.size() >= max_rq_wr_) {
            return false; // RQ full
        }
        rq_.push_back(wr);
        // Note: Posting a receive on the target node requires host CPU involvement!
        local_host_->increment_cpu_work_ticks(1);
        return true;
    }

    // Execute posted Work Request via simulated RNIC pipeline
    bool process_next_send_wqe(LosslessSwitchPort& fabric_port, FabricMetrics& metrics,
                               uint64_t current_time_ns, WorkCompletion& out_wc,
                               bool auto_drain_fabric = true) {
        SendWorkRequest wr;
        {
            std::lock_guard<std::mutex> lock(sq_mutex_);
            if (sq_.empty()) return false;
            wr = sq_.front();
            sq_.pop_front();
        }

        out_wc.wr_id = wr.wr_id;
        out_wc.opcode = wr.opcode;
        out_wc.qp_num = qp_num_;
        out_wc.src_qp = qp_num_;
        out_wc.byte_len = 0;
        out_wc.vendor_err = 0;

        uint64_t transaction_latency_ns = 0;

        // 1. Validate Local Scatter/Gather List (lkey check)
        uint8_t* local_data_ptr = nullptr;
        size_t total_payload_bytes = 0;

        for (const auto& sge : wr.sg_list) {
            auto mr = local_host_->pd()->lookup_by_lkey(sge.lkey);
            if (!mr) {
                out_wc.status = WcStatus::LOC_PROT_ERR;
                out_wc.latency_ns = 50;
                send_cq_->push_completion(out_wc);
                return true;
            }
            if (!mr->contains_range(sge.addr, sge.length)) {
                out_wc.status = WcStatus::LOC_LEN_ERR;
                out_wc.latency_ns = 50;
                send_cq_->push_completion(out_wc);
                return true;
            }
            total_payload_bytes += sge.length;
            if (!local_data_ptr) {
                local_data_ptr = reinterpret_cast<uint8_t*>(sge.addr);
            }
        }
        out_wc.byte_len = static_cast<uint32_t>(total_payload_bytes);

        // 2. Local RNIC PCIe DMA Fetch (from local Host RAM to local RNIC buffer)
        uint64_t pcie_local_dma = local_host_->rnic()->calculate_dma_time_ns(total_payload_bytes);
        uint64_t mtt_lat = 0;
        uint64_t dummy_pa = 0;
        if (!wr.sg_list.empty()) {
            local_host_->rnic()->lookup_mtt(wr.sg_list[0].addr, dummy_pa, mtt_lat);
        }
        transaction_latency_ns += (pcie_local_dma + mtt_lat);

        // 3. Construct RoCEv2 Network Frame
        RoCEv2Frame frame;
        frame.eth.tci = 0x6000; // PCP = 3 (High-priority RoCEv2 CoS)
        frame.ip.dscp_ecn = (26 << 2) | 0x02; // DSCP AF31 (26) + ECT(0) (10)
        frame.bth.opcode = static_cast<uint8_t>(wr.opcode);
        frame.bth.dest_qp[0] = static_cast<uint8_t>((remote_qp_num_ >> 16) & 0xFF);
        frame.bth.dest_qp[1] = static_cast<uint8_t>((remote_qp_num_ >> 8) & 0xFF);
        frame.bth.dest_qp[2] = static_cast<uint8_t>(remote_qp_num_ & 0xFF);

        if (wr.opcode == WrOpcode::RDMA_WRITE || wr.opcode == WrOpcode::RDMA_READ ||
            wr.opcode == WrOpcode::ATOMIC_CMP_AND_SWP) {
            RdmaExtendedTransportHeader reth;
            reth.virtual_address = wr.remote_addr;
            reth.remote_key = wr.rkey;
            reth.dma_length = static_cast<uint32_t>(total_payload_bytes);
            frame.reth = reth;
        }

        if (wr.opcode == WrOpcode::RDMA_WRITE || wr.opcode == WrOpcode::SEND) {
            frame.payload.resize(total_payload_bytes);
            if (local_data_ptr && total_payload_bytes > 0) {
                std::memcpy(frame.payload.data(), local_data_ptr, total_payload_bytes);
            }
        }

        // 4. Ingress through Lossless Switch & Check PFC
        if (fabric_port.is_pfc_paused()) {
            // Flow is paused! Suffer backpressure delay
            transaction_latency_ns += 5000;
        }

        bool routed = fabric_port.ingress_packet(frame, metrics, current_time_ns);
        if (!routed) {
            out_wc.status = WcStatus::RETRY_EXC_ERR;
            out_wc.latency_ns = transaction_latency_ns;
            send_cq_->push_completion(out_wc);
            return true;
        }

        // Wire propagation delay (~5 ns per meter; assuming 10m fabric ~ 50 ns)
        transaction_latency_ns += 50;

        if (auto_drain_fabric) {
            // Steady state: packet drains at line rate
            fabric_port.drain_bytes(frame.wire_size(), transaction_latency_ns);
        }

        // 5. Target Node RNIC Processing
        if (!remote_qp_peer_) {
            out_wc.status = WcStatus::REM_OP_ERR;
            out_wc.latency_ns = transaction_latency_ns;
            send_cq_->push_completion(out_wc);
            return true;
        }

        HostNode* target_host = remote_qp_peer_->host();
        RNIC* target_rnic = target_host->rnic();

        // --------------------------------------------------------------------
        // ONE-SIDED RDMA OPERATIONS (ZERO-CPU ON TARGET NODE!)
        // --------------------------------------------------------------------
        if (wr.opcode == WrOpcode::RDMA_WRITE) {
            auto target_mr = target_host->pd()->lookup_by_rkey(wr.rkey);
            if (!target_mr) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }
            if (!(target_mr->access_flags() & IBV_ACCESS_REMOTE_WRITE)) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }
            if (!target_mr->contains_range(wr.remote_addr, total_payload_bytes)) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }

            // Target RNIC performs PCIe DMA Write into Target Host Memory
            uint64_t target_dma_time = target_rnic->calculate_dma_time_ns(total_payload_bytes);
            uint64_t target_mtt_lat = 0;
            target_rnic->lookup_mtt(wr.remote_addr, dummy_pa, target_mtt_lat);
            transaction_latency_ns += (target_dma_time + target_mtt_lat);

            // Execute memory write directly without waking Target CPU
            uint8_t* target_dest = reinterpret_cast<uint8_t*>(wr.remote_addr);
            std::memcpy(target_dest, frame.payload.data(), total_payload_bytes);

            // Zero-CPU Invariant: Target CPU work ticks remain ZERO!

            // Microarchitectural PCIe bus jitter model (~10-40 ns variance)
            transaction_latency_ns += (wr.wr_id % 31);

            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }
        else if (wr.opcode == WrOpcode::RDMA_READ) {
            auto target_mr = target_host->pd()->lookup_by_rkey(wr.rkey);
            if (!target_mr || !(target_mr->access_flags() & IBV_ACCESS_REMOTE_READ) ||
                !target_mr->contains_range(wr.remote_addr, total_payload_bytes)) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }

            // Target RNIC performs PCIe DMA Read from Target Host Memory
            uint64_t target_dma_time = target_rnic->calculate_dma_time_ns(total_payload_bytes);
            transaction_latency_ns += target_dma_time;

            // Target RNIC transmits read data back over fabric
            transaction_latency_ns += 50; // Wire return
            transaction_latency_ns += local_host_->rnic()->calculate_dma_time_ns(total_payload_bytes);

            // Write into local buffer
            const uint8_t* target_src = reinterpret_cast<const uint8_t*>(wr.remote_addr);
            std::memcpy(local_data_ptr, target_src, total_payload_bytes);

            transaction_latency_ns += (wr.wr_id % 41);

            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }
        else if (wr.opcode == WrOpcode::ATOMIC_CMP_AND_SWP) {
            auto target_mr = target_host->pd()->lookup_by_rkey(wr.rkey);
            if (!target_mr || !(target_mr->access_flags() & IBV_ACCESS_REMOTE_ATOMIC) ||
                !target_mr->contains_range(wr.remote_addr, sizeof(uint64_t))) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }

            // Hardware atomic performed directly by Target RNIC's atomic unit
            uint64_t* remote_val_ptr = reinterpret_cast<uint64_t*>(wr.remote_addr);
            uint64_t original_val = *remote_val_ptr;
            if (original_val == wr.compare_add) {
                *remote_val_ptr = wr.swap;
            }
            if (local_data_ptr) {
                *reinterpret_cast<uint64_t*>(local_data_ptr) = original_val;
            }

            transaction_latency_ns += target_rnic->calculate_dma_time_ns(8) * 2;
            transaction_latency_ns += 50; // Round trip

            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }

        // --------------------------------------------------------------------
        // TWO-SIDED SEND / RECEIVE (REQUIRES TARGET CPU INVOLVEMENT!)
        // --------------------------------------------------------------------
        else if (wr.opcode == WrOpcode::SEND) {
            RecvWorkRequest recv_wqe;
            {
                std::lock_guard<std::mutex> lock(remote_qp_peer_->rq_mutex_);
                if (remote_qp_peer_->rq_.empty()) {
                    out_wc.status = WcStatus::RETRY_EXC_ERR;
                    out_wc.latency_ns = transaction_latency_ns;
                    send_cq_->push_completion(out_wc);
                    return true;
                }
                recv_wqe = remote_qp_peer_->rq_.front();
                remote_qp_peer_->rq_.pop_front();
            }

            // Target CPU is actively involved in consuming Receive WQE and polling CQ
            target_host->increment_cpu_work_ticks(5);

            // Additional CPU software overhead (softirq / poll spin / context latency)
            uint64_t software_cpu_overhead = 400 + (wr.wr_id % 350); // 400 - 750 ns software tax
            transaction_latency_ns += software_cpu_overhead;

            // Write payload into Receive SGE buffers
            size_t bytes_to_copy = std::min(total_payload_bytes, static_cast<size_t>(recv_wqe.sg_list[0].length));
            uint8_t* target_dest = reinterpret_cast<uint8_t*>(recv_wqe.sg_list[0].addr);
            std::memcpy(target_dest, frame.payload.data(), bytes_to_copy);

            uint64_t target_dma_time = target_rnic->calculate_dma_time_ns(bytes_to_copy);
            transaction_latency_ns += target_dma_time;

            // Post Work Completion to Target's Receive Completion Queue
            WorkCompletion recv_wc;
            recv_wc.wr_id = recv_wqe.wr_id;
            recv_wc.status = WcStatus::SUCCESS;
            recv_wc.opcode = WrOpcode::SEND;
            recv_wc.byte_len = static_cast<uint32_t>(bytes_to_copy);
            recv_wc.qp_num = remote_qp_peer_->qp_num();
            recv_wc.src_qp = qp_num_;
            recv_wc.latency_ns = transaction_latency_ns;
            remote_qp_peer_->recv_cq()->push_completion(recv_wc);

            // Complete Sender's Send WQE
            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }

        return false;
    }

private:
    uint32_t qp_num_{0};
    HostNode* local_host_{nullptr};
    CompletionQueue* send_cq_{nullptr};
    CompletionQueue* recv_cq_{nullptr};
    size_t max_sq_wr_{128};
    size_t max_rq_wr_{128};

    QpState state_{QpState::RESET};
    uint32_t remote_qp_num_{0};
    QueuePair* remote_qp_peer_{nullptr};

    mutable std::mutex sq_mutex_;
    std::deque<SendWorkRequest> sq_;

    mutable std::mutex rq_mutex_;
    std::deque<RecvWorkRequest> rq_;
};

// ============================================================================
// 10. STATISTICAL LATENCY RECORDER & HISTOGRAM
// ============================================================================

class LatencyHistogram {
public:
    void record(uint64_t latency_ns) {
        samples_.push_back(latency_ns);
    }

    void compute_and_print(const std::string& title) {
        if (samples_.empty()) return;
        std::sort(samples_.begin(), samples_.end());

        size_t n = samples_.size();
        uint64_t min_v = samples_.front();
        uint64_t max_v = samples_.back();
        double sum = std::accumulate(samples_.begin(), samples_.end(), 0.0);
        double mean = sum / n;

        uint64_t p50 = samples_[static_cast<size_t>(n * 0.50)];
        uint64_t p90 = samples_[static_cast<size_t>(n * 0.90)];
        uint64_t p99 = samples_[static_cast<size_t>(n * 0.99)];
        uint64_t p999 = samples_[static_cast<size_t>(n * 0.999)];

        std::cout << "\n====================================================================\n";
        std::cout << "  LATENCY BENCHMARK: " << title << " (N = " << n << ")\n";
        std::cout << "====================================================================\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  Min Latency:    " << std::setw(8) << min_v << " ns  (" << (min_v / 1000.0) << " us)\n";
        std::cout << "  Mean Latency:   " << std::setw(8) << mean  << " ns  (" << (mean / 1000.0)  << " us)\n";
        std::cout << "  P50 (Median):   " << std::setw(8) << p50   << " ns  (" << (p50 / 1000.0)   << " us)\n";
        std::cout << "  P90:            " << std::setw(8) << p90   << " ns  (" << (p90 / 1000.0)   << " us)\n";
        std::cout << "  P99:            " << std::setw(8) << p99   << " ns  (" << (p99 / 1000.0)   << " us)\n";
        std::cout << "  P99.9:          " << std::setw(8) << p999  << " ns  (" << (p999 / 1000.0)  << " us)\n";
        std::cout << "  Max Latency:    " << std::setw(8) << max_v << " ns  (" << (max_v / 1000.0) << " us)\n";
        std::cout << "--------------------------------------------------------------------\n";
    }

    void clear() { samples_.clear(); }

private:
    std::vector<uint64_t> samples_;
};

// ============================================================================
// 11. PRODUCTION EXPERIMENT 1: ONE-SIDED RDMA WRITE VS TWO-SIDED SEND/RECEIVE
// ============================================================================

void run_experiment_1_latency_and_zero_cpu() {
    std::cout << "\n>>> [EXPERIMENT 1] ONE-SIDED RDMA WRITE VS TWO-SIDED SEND/RECEIVE <<<\n";
    std::cout << "Demonstrating sub-microsecond latency and ZERO remote CPU cycle consumption.\n";

    HostNode hostA("HostA-ComputeInitiator", 1);
    HostNode hostB("HostB-TargetMemoryNode", 2);

    CompletionQueue cqA(101, 1024);
    CompletionQueue cqB(102, 1024);

    QueuePair qpA(1, &hostA, &cqA, &cqA, 512, 512);
    QueuePair qpB(2, &hostB, &cqB, &cqB, 512, 512);

    // Initialize QPs to RTS
    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    // Register 64KB Memory Region on Host A (Source)
    auto mrA = hostA.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE);
    // Register 64KB Memory Region on Host B (Target with Remote Write permissions)
    auto mrB = hostB.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE | IBV_ACCESS_REMOTE_READ);

    // Lossless switch port: 2MB buffer
    LosslessSwitchPort switch_port(2 * 1024 * 1024, 1500 * 1024, 1000 * 1024, 500 * 1024, 1200 * 1024);
    FabricMetrics metrics;

    constexpr size_t NUM_ITERATIONS = 5000;
    LatencyHistogram hist_onesided;
    LatencyHistogram hist_twosided;

    // --- PHASE 1: ONE-SIDED RDMA WRITE ---
    hostB.reset_cpu_work_ticks();
    const char* test_payload = "HIGH_FREQUENCY_ALPHA_TICK_SIGNAL_VAL_99482";
    size_t payload_len = std::strlen(test_payload) + 1;
    std::memcpy(mrA->raw_buffer(), test_payload, payload_len);

    uint64_t sim_clock_ns = 1000;
    for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
        SendWorkRequest wr;
        wr.wr_id = 10000 + i;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB->virt_addr();
        wr.rkey = mrB->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), static_cast<uint32_t>(payload_len), mrA->lkey()});

        bool posted = qpA.post_send(wr);
        assert(posted);

        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, sim_clock_ns, wc, true);
        sim_clock_ns += wc.latency_ns;

        // Poll CQ
        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        assert(!polled.empty());
        assert(polled[0].status == WcStatus::SUCCESS);
        hist_onesided.record(polled[0].latency_ns);
    }

    uint64_t hostB_cpu_ticks_onesided = hostB.get_cpu_work_ticks();
    // Verify target buffer contents match source
    assert(std::strcmp(reinterpret_cast<const char*>(mrB->raw_buffer()), test_payload) == 0);

    // --- PHASE 2: TWO-SIDED SEND / RECEIVE ---
    hostB.reset_cpu_work_ticks();
    for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
        // Target host CPU must post Receive Work Request before Send arrives
        RecvWorkRequest rwr;
        rwr.wr_id = 20000 + i;
        rwr.sg_list.push_back({mrB->virt_addr(), static_cast<uint32_t>(payload_len), mrB->lkey()});
        qpB.post_recv(rwr);

        SendWorkRequest wr;
        wr.wr_id = 30000 + i;
        wr.opcode = WrOpcode::SEND;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.sg_list.push_back({mrA->virt_addr(), static_cast<uint32_t>(payload_len), mrA->lkey()});

        qpA.post_send(wr);

        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, sim_clock_ns, wc, true);
        sim_clock_ns += wc.latency_ns;

        // Poll CQ on Sender and Receiver
        std::vector<WorkCompletion> polledA, polledB;
        cqA.poll_cq(1, polledA);
        cqB.poll_cq(1, polledB);
        assert(!polledA.empty() && !polledB.empty());
        hist_twosided.record(polledA[0].latency_ns);
    }

    uint64_t hostB_cpu_ticks_twosided = hostB.get_cpu_work_ticks();

    // Print Results
    hist_onesided.compute_and_print("One-Sided RDMA Write (Zero-Copy)");
    hist_twosided.compute_and_print("Two-Sided Send/Receive (CPU Involved)");

    std::cout << "\n[CPU UTILIZATION VERIFICATION ON TARGET NODE (Host B)]:\n";
    std::cout << "  One-Sided RDMA Write Remote CPU Ticks: " << hostB_cpu_ticks_onesided 
              << " (Strict Invariant: 0 CPU ticks! Remote CPU bypassed!)\n";
    std::cout << "  Two-Sided Send/Receive Remote CPU Ticks: " << hostB_cpu_ticks_twosided
              << " (Active CPU intervention required for WQE and CQ polling)\n";
    assert(hostB_cpu_ticks_onesided == 0);
    assert(hostB_cpu_ticks_twosided > 0);
}

// ============================================================================
// 12. PRODUCTION EXPERIMENT 2: MEMORY PROTECTION KEY & SECURITY INVARIANTS
// ============================================================================

void run_experiment_2_protection_keys() {
    std::cout << "\n>>> [EXPERIMENT 2] HARDWARE MEMORY PROTECTION KEY (LKEY / RKEY) ENFORCEMENT <<<\n";
    std::cout << "Testing RNIC hardware memory isolation and error status code delivery.\n";

    HostNode hostA("HostA", 10);
    HostNode hostB("HostB", 20);

    CompletionQueue cqA(201, 128);
    CompletionQueue cqB(202, 128);

    QueuePair qpA(10, &hostA, &cqA, &cqA);
    QueuePair qpB(20, &hostB, &cqB, &cqB);

    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    auto mrA = hostA.allocate_and_register_mr(4096, IBV_ACCESS_LOCAL_WRITE);
    // mrB only allows REMOTE_READ, NOT REMOTE_WRITE!
    auto mrB_readonly = hostB.allocate_and_register_mr(4096, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_READ);

    LosslessSwitchPort switch_port(1024 * 1024, 800 * 1024, 500 * 1024, 300 * 1024, 700 * 1024);
    FabricMetrics metrics;

    // Test Case 2.1: Invalid Local Key (lkey)
    {
        SendWorkRequest wr;
        wr.wr_id = 901;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr();
        wr.rkey = mrB_readonly->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 64, 0xBAD1CAFE /* Invalid lkey */});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.1 (Invalid lkey)       -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_LOC_PROT_ERR)\n";
        assert(polled[0].status == WcStatus::LOC_PROT_ERR);
    }

    // Test Case 2.2: Invalid Remote Key (rkey)
    {
        SendWorkRequest wr;
        wr.wr_id = 902;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr();
        wr.rkey = 0xDEADBEEF; // Invalid rkey
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.2 (Invalid rkey)       -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_REM_ACCESS_ERR)\n";
        assert(polled[0].status == WcStatus::REM_ACCESS_ERR);
    }

    // Test Case 2.3: Permission Mismatch (Writing to Remote Read-Only MR)
    {
        SendWorkRequest wr;
        wr.wr_id = 903;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr();
        wr.rkey = mrB_readonly->rkey(); // Valid rkey, but missing REMOTE_WRITE permission!
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.3 (Write to Read-Only) -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_REM_ACCESS_ERR)\n";
        assert(polled[0].status == WcStatus::REM_ACCESS_ERR);
    }

    // Test Case 2.4: Out-of-bounds Remote Address
    {
        SendWorkRequest wr;
        wr.wr_id = 904;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr() + 100000; // Far beyond MR boundary
        wr.rkey = mrB_readonly->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.4 (Out-of-Bounds Addr) -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_REM_ACCESS_ERR)\n";
        assert(polled[0].status == WcStatus::REM_ACCESS_ERR);
    }
}

// ============================================================================
// 13. PRODUCTION EXPERIMENT 3: LOSSLESS FABRIC PFC PAUSE, BUFFER HEADROOM & ECN
// ============================================================================

void run_experiment_3_lossless_fabric_and_pfc() {
    std::cout << "\n>>> [EXPERIMENT 3] LOSSLESS ETHERNET DYNAMICS: PFC PAUSE, HEADROOM & ECN <<<\n";
    std::cout << "Injecting line-rate micro-bursts to trigger 802.1Qbb PAUSE frames and ECN marking.\n";

    // Headroom buffer sizing:
    // Buffer limit = 100KB, XOFF = 48KB, XON = 24KB, Kmin = 20KB, Kmax = 40KB
    LosslessSwitchPort switch_port(100 * 1024, 48 * 1024, 24 * 1024, 20 * 1024, 40 * 1024);
    FabricMetrics metrics;

    HostNode hostA("SenderHost", 1);
    HostNode hostB("ReceiverHost", 2);

    CompletionQueue cqA(301, 1024);
    CompletionQueue cqB(302, 1024);

    QueuePair qpA(1, &hostA, &cqA, &cqA, 1024, 1024);
    QueuePair qpB(2, &hostB, &cqB, &cqB, 1024, 1024);

    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    auto mrA = hostA.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE);
    auto mrB = hostB.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE);

    // Inject heavy burst of 8KB RDMA Writes without auto-draining to induce switch buffer congestion
    uint64_t sim_clock_ns = 1000;
    std::cout << "  Injecting micro-burst of 8 x 8KB RDMA Writes (accumulating in switch buffer)...\n";

    for (int i = 0; i < 8; ++i) {
        SendWorkRequest wr;
        wr.wr_id = 5000 + i;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB->virt_addr();
        wr.rkey = mrB->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 8192, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        // Set auto_drain_fabric = false to model micro-burst accumulation faster than drain rate
        qpA.process_next_send_wqe(switch_port, metrics, sim_clock_ns, wc, false);
        sim_clock_ns += 200;

        std::cout << "    [Burst " << std::setw(2) << i + 1 << "] Switch Occupancy: " 
                  << std::setw(6) << switch_port.current_occupancy() << " Bytes | PFC Active: "
                  << (switch_port.is_pfc_paused() ? "YES (XOFF SENT!)" : "NO") << "\n";
    }

    std::cout << "\n  --- FABRIC METRICS POST BURST ---\n";
    std::cout << "  Total Packets Routed:       " << metrics.total_packets_routed.load() << "\n";
    std::cout << "  PFC PAUSE Frames Generated: " << metrics.pfc_pause_frames_generated.load() << "\n";
    std::cout << "  ECN Congestion Marks (CE):  " << metrics.ecn_marked_packets.load() << "\n";
    std::cout << "  Packets Dropped:            " << metrics.packets_dropped.load() 
              << " (Strict Invariant: 0 drops in Lossless Fabric!)\n";

    assert(metrics.pfc_pause_frames_generated.load() > 0);
    assert(metrics.ecn_marked_packets.load() > 0);
    assert(metrics.packets_dropped.load() == 0);

    // Drain buffer down to release PFC pause
    std::cout << "\n  Draining switch buffer below XON threshold (24KB)...\n";
    switch_port.drain_bytes(60 * 1024, 10000);
    std::cout << "  Current Occupancy: " << switch_port.current_occupancy() << " Bytes | PFC Active: "
              << (switch_port.is_pfc_paused() ? "YES" : "NO (XON RESUMED)") << "\n";
    assert(!switch_port.is_pfc_paused());
}

// ============================================================================
// 14. PRODUCTION EXPERIMENT 4: COMPLETION QUEUE (CQ) OVERFLOW HARDENING
// ============================================================================

void run_experiment_4_cq_overflow() {
    std::cout << "\n>>> [EXPERIMENT 4] COMPLETION QUEUE OVERFLOW & ASYNC ERROR RESILIENCE <<<\n";
    std::cout << "Demonstrating IBV_EVENT_CQ_ERR detection under high-frequency writes without polling.\n";

    HostNode hostA("HostA", 1);
    HostNode hostB("HostB", 2);

    // Create an intentionally constrained CQ with capacity of only 4 entries
    CompletionQueue small_cq(401, 4);
    QueuePair qpA(1, &hostA, &small_cq, &small_cq, 64, 64);
    QueuePair qpB(2, &hostB, &small_cq, &small_cq, 64, 64);

    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    auto mrA = hostA.allocate_and_register_mr(1024, IBV_ACCESS_LOCAL_WRITE);
    auto mrB = hostB.allocate_and_register_mr(1024, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE);

    LosslessSwitchPort switch_port(1024 * 1024, 800 * 1024, 500 * 1024, 300 * 1024, 700 * 1024);
    FabricMetrics metrics;

    std::cout << "  CQ Capacity: 4 entries. Posting 8 signaled Work Requests without polling...\n";

    for (int i = 0; i < 8; ++i) {
        SendWorkRequest wr;
        wr.wr_id = 7000 + i;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB->virt_addr();
        wr.rkey = mrB->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::cout << "    Post WR " << i + 1 << ": CQ Size = " << small_cq.size()
                  << " | Overflow Flag = " << (small_cq.has_overflowed() ? "TRUE (CQ OVERFLOW!)" : "FALSE") << "\n";
    }

    assert(small_cq.has_overflowed());
    std::cout << "  Result: CQ successfully intercepted overflow and triggered asynchronous error invariant.\n";
}

} // namespace rdma_sim

// ============================================================================
// MAIN EXECUTION ENTRYPOINT
// ============================================================================

int main() {
    std::cout << "====================================================================\n";
    std::cout << "   DAY 86: RDMA, ROCEV2 & VERBS ARCHITECTURE SIMULATOR & LAB\n";
    std::cout << "   Silicon-to-AI Systems Engineering Curriculum - Pillar 14\n";
    std::cout << "====================================================================\n";

    rdma_sim::run_experiment_1_latency_and_zero_cpu();
    rdma_sim::run_experiment_2_protection_keys();
    rdma_sim::run_experiment_3_lossless_fabric_and_pfc();
    rdma_sim::run_experiment_4_cq_overflow();

    std::cout << "\n====================================================================\n";
    std::cout << "   ALL RDMA ARCHITECTURAL VERIFICATION SUITES PASSED CLEANLY!\n";
    std::cout << "====================================================================\n";
    return 0;
}
```

---

## 5. 🛡️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

Building production systems atop RDMA and RoCEv2 requires confronting catastrophic hardware, fabric, and microarchitectural edge cases that do not exist in conventional TCP/IP networking.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              TAXONOMY OF PRODUCTION RDMA & ROCEV2 FAILURES                            │
├──────────────────────────────┬──────────────────────────────┬──────────────────────────────────────────┤
│ Failure Category             │ Physical Root Cause          │ Hardening / Mitigation Strategy          │
├──────────────────────────────┼──────────────────────────────┼──────────────────────────────────────────┤
│ PFC Deadlock & Pause Storms  │ Cyclic buffer dependencies   │ Hardware PFC Watchdogs, virtual lanes,   │
│                              │ in multi-tier leaf-spine net.│ dynamic DCQCN tuning, drop threshold.    │
├──────────────────────────────┼──────────────────────────────┼──────────────────────────────────────────┤
│ Memory Key Invalidation Race │ Accessing freed buffer using │ Cryptographic epoch rkeys, shared pools, │
│                              │ stale remote rkey.           │ RDMA connection teardown handshake.      │
├──────────────────────────────┼──────────────────────────────┼──────────────────────────────────────────┤
│ PCIe Asymmetric Saturation   │ Outbound DMA reads bottleneck│ Limit Max Read Request Size (MRRS), use  │
│                              │ PCIe bus (Split Transactions)│ RDMA_WRITE instead of RDMA_READ.         │
├──────────────────────────────┼──────────────────────────────┼──────────────────────────────────────────┤
│ Completion Queue Overflow    │ Posting signaled WQEs faster │ Async event channels (`ibv_get_cq_event`)│
│                              │ than CQ polling thread drains│ Unsignaled completions for batch writes. │
├──────────────────────────────┼──────────────────────────────┼──────────────────────────────────────────┤
│ Receiver Not Ready (RNR)     │ Target host has empty Receive│ Shared Receive Queues (SRQ), backoff     │
│ Retries Exhausted            │ Queue when SEND arrives.     │ flow control, use one-sided RDMA_WRITE.  │
└──────────────────────────────┴──────────────────────────────┴──────────────────────────────────────────┘
```

---

### 5.1 PFC Deadlocks & Pause Frame Cascades

The most notorious pathology in RoCEv2 fabrics is the **PFC Deadlock** (also known as a credit loop or congestion deadlock):
1. **The Mechanism:** When multiple traffic flows share switch buffers across an ECMP topology, a downstream bottleneck causes an egress buffer to fill. The switch sends a PFC PAUSE frame upstream. The upstream switch pauses its transmission, which causes its *own* ingress buffers to fill. The pause cascades upstream hop-by-hop toward the ingress leaf switches.
2. **The Cyclic Dependency Loop:** In non-trivial topologies (such as multi-stage Clos networks with link failures or re-routing), the chain of paused buffers can form a **closed cycle** (Node A pauses Switch 1 $\to$ Switch 2 $\to$ Switch 3 $\to$ Switch 1 $\to$ Node A). Once a cycle forms, **all packet transmission across that priority class halts permanently**, causing cluster-wide fabric collapse.
3. **Head-of-Line (HoL) Blocking:** Even without a cyclic deadlock, a single slow-draining receiver can pause an entire switch buffer, halting completely unrelated traffic that happens to share that priority queue (Victim Flows).

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                    PFC DEADLOCK CYCLIC TOPOLOGY                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘

      [ Switch 1 ] ───(PFC PAUSE: Buffer Full)───► [ Switch 2 ]
           ▲                                            │
           │                                            │ (PFC PAUSE)
     (PFC PAUSE)                                        ▼
      [ Switch 4 ] ◄───(PFC PAUSE: Buffer Full)─── [ Switch 3 ]

   * Result: Every switch is paused waiting for downstream buffer clearance!
   * Invariant Violation: ZERO packets move. Whole cluster drops to 0 Gbps throughput!
```

#### Production Hardening Protocol
* **Hardware PFC Watchdogs:** Production switches (e.g., Arista, Cisco Nexus, NVIDIA Spectrum) must enable a **PFC Watchdog Timer** (e.g., `pfc watchdog timer 100ms`). If a port remains in a PAUSED state continuously for longer than the threshold, the switch concludes a deadlock has occurred, forcibly drops packets for that queue, and resumes line transmission.
* **Aggressive DCQCN Tuning:** Configure ECN marking thresholds ($K_{\min}$ and $K_{\max}$) sufficiently low so that end-host rate limiters throttle traffic long before queue occupancy reaches the PFC XOFF boundary.
* **Lossless-to-Lossy Fallback:** Under extreme congestion, allow selective packet drops rather than enduring fabric-wide deadlock.

---

### 5.2 Memory Protection Faults & Stale Key Races

Because one-sided RDMA bypasses the remote operating system, the remote host application cannot perform runtime authorization checks on individual inbound writes. The RNIC hardware alone enforces memory safety via the **Local Key (`lkey`)** and **Remote Key (`rkey`)**:
* **Local Protection Error (`IBV_WC_LOC_PROT_ERR`):** Occurs when an application posts a Work Request referencing an invalid `lkey`, or attempts to write to a local buffer registered with read-only permissions (`IBV_ACCESS_LOCAL_WRITE` missing).
* **Remote Access Error (`IBV_WC_REM_ACCESS_ERR`):** Occurs when the remote RNIC intercepts a packet whose `rkey` does not match any active Memory Region in the target Protection Domain, when the remote virtual address falls outside the registered bounds, or when an `RDMA_WRITE` targets a buffer registered strictly for `IBV_ACCESS_REMOTE_READ`.

#### The Stale Key Race Condition
In dynamic distributed systems (e.g., distributed hash tables or cache layers), memory buffers are periodically reallocated or freed:
1. Host B registers Buffer 1, issues `rkey_1`, and shares it with Host A.
2. Host B frees Buffer 1 and registers Buffer 2 at the same virtual address. The RNIC generates `rkey_2`.
3. Host A, executing asynchronously, issues an `RDMA_WRITE` using the stale `rkey_1`.
4. The remote RNIC intercepts the stale key, halts the transaction, transitions the Queue Pair to the **`IBV_QPS_ERR`** error state, and flushes all pending work requests.

#### Production Hardening Protocol
* **Static Pinned Memory Pools:** Production HFT systems and ML serving engines **never register or deregister memory dynamically on the hot path**. All memory pools are allocated at boot time using 1GB HugePages (`madvise(MADV_HUGEPAGE)`), pinned permanently via `mlockall(MCL_CURRENT | MCL_FUTURE)`, and assigned invariant keys.
* **Memory Registration Cache (MRC):** If dynamic buffers must be used, wrap `ibv_reg_mr()` in a user-space memory pool cache that recycles pinned blocks and intercepts `free()` calls.

---

### 5.3 Asymmetric NIC PCIe Bandwidth Saturation: Read vs Write Physics

Systems engineers frequently make the catastrophic design error of treating `RDMA_READ` and `RDMA_WRITE` as symmetric operations. Microarchitecturally, **they have radically asymmetric PCIe and fabric performance characteristics.**

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                           PCIe TLP ASYMMETRY: RDMA_WRITE VS RDMA_READ                             │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘

 [ ONE-SIDED RDMA WRITE ] ── Posted Transaction (Maximum PCIe Efficiency)
 Initiator CPU ──► Local RNIC (DMA Read) ──Wire──► Target RNIC ──► PCIe Posted Memory Write TLP ──► RAM
 * PCIe Posted Writes require NO completion response on the PCIe bus! Maximum bus saturation (~64 GB/s).

 [ ONE-SIDED RDMA READ ] ── Non-Posted Split Transaction (High Latency Tax)
 Initiator ──► Wire Request ──► Target RNIC ──► PCIe Memory Read Request TLP
                                                     │ (Split Transaction Wait: 120-200 ns)
 Initiator RAM ◄── PCIe Posted Write ◄── Wire Data ◄── Target RNIC ◄── PCIe Read Completion with Data (CplD)
 * Consumes PCIe credits, occupies internal RNIC buffers, roundtrip wire latency added to memory fetch!
```

#### Why `RDMA_WRITE` Vastly Outperforms `RDMA_READ`:
1. **PCIe Posted vs Non-Posted Transactions:** PCIe Memory Writes are **Posted transactions**: the device emits the Transaction Layer Packet (TLP) and does not wait for an acknowledgment. In contrast, PCIe Memory Reads are **Non-Posted Split Transactions**: the RNIC issues a Read Request TLP, releases the bus, and must wait for the Host Root Complex to return a **Completion with Data (CplD)** TLP. This incurs a roundtrip bus traversal ($100–250\,\text{ns}$).
2. **Fabric Round-Trip Multiplier:** For `RDMA_WRITE`, the data travels one-way over the fabric. For `RDMA_READ`, the initiator sends a request packet, and the target RNIC must read its local memory and transmit the data back over the fabric—doubling wire latency and switch traversal.
3. **Internal RNIC Buffer Exhaustion:** When multiple concurrent `RDMA_READ` operations are outstanding, the initiator RNIC must maintain tracking state and allocate receive buffer credits for incoming responses. High-frequency reads rapidly exhaust RNIC read tracking entries, causing pipeline stalls.

**Staff Architect Invariant:** In ultra-low-latency architectures, **always push data via `RDMA_WRITE` rather than pulling data via `RDMA_READ`**. The target node should never be forced to service inbound read requests when the data producer can push updates eagerly.

---

### 5.4 Completion Queue Overflow & Silent Drop Risks

A Completion Queue has a fixed hardware capacity configured during creation (`ibv_create_cq(..., int cqe, ...)`).
* If an application posts Work Requests with `IBV_SEND_SIGNALED` faster than its polling thread executes `ibv_poll_cq()`, the Completion Queue fills to capacity.
* When a new CQE arrives at a full CQ, the RNIC triggers an **Asynchronous CQ Error Event (`IBV_EVENT_CQ_ERR`)**.
* Once a CQ overflows, its state is **undefined and irrecoverable**. The RNIC halts processing on all Queue Pairs bound to that CQ, transitioning them to the Error state (`IBV_QPS_ERR`).

#### Production Hardening Protocol: Unsignaled Completions
To sustain line-rate throughput without overflowing Completion Queues, production engines utilize **Unsignaled Work Requests**:
* Only every $N$-th Work Request (e.g., $N = 64$) is posted with the `IBV_SEND_SIGNALED` flag.
* The preceding $N-1$ Work Requests execute silently without generating a CQE upon completion.
* **The InfiniBand Polling Invariant:** Work Requests complete in strict FIFO order on a given Queue Pair. When the application polls the single CQE generated by the $N$-th signaled request, it is mathematically guaranteed that all $N-1$ prior unsignaled requests have successfully completed.
* This reduces CQ polling pressure by $64\times$, completely eliminating CQ overflow risks while freeing CPU cache bandwidth.

---

## 6. 📊 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

```
┌─────────────────────────┬───────────────────────────────────────────┬──────────────────────────────────────────┐
│ Architectural Dimension │ Senior Systems Engineer (L5)              │ Staff / Principal Architect (L6 / L7+)   │
├─────────────────────────┼───────────────────────────────────────────┼──────────────────────────────────────────┤
│ Network Architecture    │ Selects between TCP and RoCEv2 based on   │ Architects end-to-end multi-tier lossless│
│ & Protocol Selection    │ benchmark latency numbers; assumes RoCEv2 │ fabrics; dimensions buffer headrooms,    │
│                         │ works out-of-the-box on commodity switches│ models ECMP hashing collisions, designs  │
│                         │                                           │ DCQCN rate limiters and PFC watchdogs.   │
├─────────────────────────┼───────────────────────────────────────────┼──────────────────────────────────────────┤
│ Memory Management       │ Invokes `ibv_reg_mr()` on standard heap   │ Allocates invariant pools via 1GB        │
│ & Virtual Paging        │ allocations (`malloc`); handles sporadic  │ HugePages (`madvise`); eliminates TLB    │
│                         │ page fault latency spikes gracefully.     │ misses; pre-populates RNIC MTT cache;    │
│                         │                                           │ designs zero-allocation ring buffers.    │
├─────────────────────────┼───────────────────────────────────────────┼──────────────────────────────────────────┤
│ Verbs Operation         │ Mixes `RDMA_READ`, `RDMA_WRITE`, and      │ Strictly mandates `RDMA_WRITE` push      │
│ Paradigm Selection      │ `SEND`/`RECEIVE` interchangeably based on │ architecture; replaces two-sided RPCs    │
│                         │ ease of application code structure.       │ with zero-copy shared memory slots;      │
│                         │                                           │ designs immediate-data signaling models. │
├─────────────────────────┼───────────────────────────────────────────┼──────────────────────────────────────────┤
│ Queue Pair & CQ         │ Sets `IBV_SEND_SIGNALED` on every request;│ Implements batched unsignaled completions│
│ Optimization            │ polls CQ periodically or uses event       │ ($1\text{ per }64$ WQEs); locks polling  │
│                         │ channels to conserve CPU usage.           │ thread to isolated core (`isolcpus`);    │
│                         │                                           │ guarantees zero context switch latency.  │
├─────────────────────────┼───────────────────────────────────────────┼──────────────────────────────────────────┤
│ Microarchitectural      │ Evaluates network latency from NIC port to│ Calculates PCIe TLP packetization taxes, │
│ Hardware Sympathy       │ NIC port; ignores host bus topology.      │ NUMA Root Complex interconnect hops,     │
│                         │                                           │ Max Payload Size (MPS), and Max Read     │
│                         │                                           │ Request Size (MRRS) bus saturation.      │
├─────────────────────────┼───────────────────────────────────────────┼──────────────────────────────────────────┤
│ Failure Domain          │ Handles error status codes returned by    │ Designs proactive asynchronous event     │
│ Isolation & Hardening   │ `ibv_poll_cq()`; restarts crashed process.│ monitors (`ibv_get_async_event`); breaks │
│                         │                                           │ PFC deadlocks dynamically; hardens fabric│
│                         │                                           │ against Go-Back-N retransmission storms. │
└─────────────────────────┴───────────────────────────────────────────┴──────────────────────────────────────────┘
```

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

To cement mastery of RDMA, RoCEv2, and the Verbs architecture, execute the following four rigorous diagnostic labs using the companion standalone simulator.

---

### Exercise 7.1: One-Sided vs Two-Sided Microbenchmark & Remote CPU Verification
* **Objective:** Prove empirically that one-sided `RDMA_WRITE` delivers sub-microsecond latency and consumes exactly **0 CPU cycles** on the target node, whereas two-sided `SEND`/`RECEIVE` consumes active CPU cycles and suffers software jitter.
* **Execution:**
  ```bash
  clang++ -std=c++20 -O3 -pthread -Wall -Wextra -Werror day_86_rdma_rocev2_verbs_simulator.cpp -o day_86_rdma_sim
  ./day_86_rdma_sim
  ```
* **Diagnostic Audit Questions:**
  1. Inspect the output of **Experiment 1**. What was the median ($P_{50}$) and tail ($P_{99.9}$) latency of the One-Sided Write versus Two-Sided Send/Receive?
  2. Examine the CPU tick counters on `Host B`. Why did the one-sided write result in strictly `0` remote CPU ticks, while the two-sided operation recorded `30,000` ticks?
  3. Microarchitecturally, what instruction sequence was executed on Host B during the one-sided write? (*Answer: Exactly zero instructions. The remote RNIC DMA engine interacted directly with the Host B memory controller over PCIe.*)

---

### Exercise 7.2: Memory Protection Fault Injection
* **Objective:** Verify hardware memory isolation by deliberately corrupting `lkey`, `rkey`, memory permissions, and buffer boundaries.
* **Diagnostic Audit Questions:**
  1. In **Experiment 2, Test 2.1**, an invalid `lkey` was posted. Which component rejected the request, and what status code was returned? (*Answer: The local RNIC rejected the request during DMA staging, returning `IBV_WC_LOC_PROT_ERR`.*)
  2. In **Test 2.2**, an invalid `rkey` (`0xDEADBEEF`) was sent over the wire. Did the packet reach the wire? Which component detected the fault? (*Answer: The packet traversed the fabric; the target RNIC hardware validation unit detected the invalid key and returned `IBV_WC_REM_ACCESS_ERR`.*)
  3. In **Test 2.3**, a write was attempted against a remote region registered strictly with `IBV_ACCESS_REMOTE_READ`. Why is read-only protection enforced in hardware even if the `rkey` is valid?

---

### Exercise 7.3: Line-Rate Micro-Burst Injection & Lossless PFC Triggering
* **Objective:** Saturate switch ingress buffers with back-to-back $8\,\text{KB}$ RDMA writes to induce Priority Flow Control (PFC) pause generation and observe ECN marking.
* **Diagnostic Audit Questions:**
  1. In **Experiment 3**, at which burst iteration did the switch occupancy cross the $48\,\text{KB}$ XOFF threshold?
  2. How many PFC pause frames were generated, and how many packets were marked with ECN Congestion Encountered (`CE = 11`)?
  3. Verify the fundamental Lossless Invariant: How many packets were dropped during the burst? (*Invariant: Strictly 0 drops.*)

---

### Exercise 7.4: Completion Queue Saturation & Asynchronous Failure Interception
* **Objective:** Demonstrate the fatal consequence of posting signaled Work Requests without polling the Completion Queue.
* **Diagnostic Audit Questions:**
  1. In **Experiment 4**, the CQ was dimensioned with a capacity of 4 entries. How many signaled WQEs were posted before the CQ overflow flag was asserted?
  2. In a production cluster running Linux `libibverbs`, what asynchronous event is emitted when a CQ overflows, and what happens to the associated Queue Pairs? (*Answer: `IBV_EVENT_CQ_ERR` is raised via the asynchronous event file descriptor; all bound QPs are forced into `IBV_QPS_ERR` and flushed.*)

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

The following verbatim transcripts simulate Staff and Principal Systems Engineering technical interviews at frontier AI infrastructure labs and ultra-low-latency electronic trading prop firms.

---

### Drill 1: The Physics of One-Sided RDMA vs POSIX Sockets

**Principal Bar Raiser:** *"Walk me through the exact silicon and microarchitectural path of an RDMA Write. How does it achieve sub-microsecond latency, and why is the remote CPU completely untouched?"*

**Candidate (Staff Systems Engineer):**
> *"In a standard POSIX socket send, execution crosses from Ring 3 to Ring 0 via a syscall, allocates an `sk_buff` descriptor, copies the payload into kernel memory, executes the TCP state machine, and triggers a hardware interrupt on the receiver. The remote CPU must halt its current pipeline, execute `ksoftirqd`, copy the payload to user space, and context-switch the receiving thread. That pipeline tax costs anywhere from 5 to 15 microseconds under optimal conditions.*
>
> *One-sided RDMA Write shatters this entirely through a combination of user-space memory-mapped I/O and remote DMA. First, during initialization, the target application pins its virtual buffer into physical RAM and registers it with its RNIC via `ibv_reg_mr()`. This pre-populates the target RNIC's onboard Memory Translation Table (MTT) with the virtual-to-physical address mappings and issues a cryptographic remote access key (`rkey`).*
>
> *On the initiator node, our application posts an `RDMA_WRITE` Work Request directly to its user-space Send Queue and rings the RNIC's hardware doorbell register via an uncached PCIe MMIO write. The local RNIC's DMA engine fetches the WQE, performs a local PCIe read to fetch the payload from host RAM, encapsulates it into a RoCEv2 UDP datagram on port 4791 with Base and Extended Transport Headers, and transmits it onto the wire.*
>
> *When the packet hits the target RNIC, the target silicon hardware parses the RETH header, extracts the remote virtual address and `rkey`, validates the key against its internal Protection Domain tables, and translates the virtual address to a physical bus address via its MTT cache. The target RNIC then issues a posted PCIe Memory Write TLP directly into the target host's memory controller.*
>
> *Because this transaction terminates entirely at the target PCIe Root Complex and DRAM controller, the remote host's operating system, kernel scheduler, and CPU cores execute exactly zero instructions. The remote CPU can be running compute kernels at 100% utilization or sleeping in C-states—it suffers zero interrupts, zero cache pollution, and zero context switches. The roundtrip latency is governed strictly by PCIe DMA and speed-of-light optical transit, landing comfortably under 500 nanoseconds."*

---

### Drill 2: RoCEv2 Lossless Ethernet, PFC Deadlocks, and Congestion Control

**Principal Bar Raiser:** *"Why does RoCEv2 require a lossless fabric, how do PFC and ECN interact to prevent packet drops, and how do you design against catastrophic PFC deadlocks?"*

**Candidate (Staff Systems Engineer):**
> *"RoCEv2 is an encapsulation of the InfiniBand transport layer inside UDP/IP. InfiniBand transport engines rely on Go-Back-N retransmission: if a single packet is dropped due to switch buffer overflow, the receiver detects a sequence gap and emits a NAK. The sender must retransmit the dropped packet and all subsequent in-flight packets. In a 100GbE or 200GbE fabric, Go-Back-N retransmission triggers an immediate collapse of throughput down to near-zero and inflates tail latency into the tens of milliseconds.*
>
> *To prevent drops, we configure a Lossless Ethernet Fabric using Priority Flow Control (PFC, IEEE 802.1Qbb). We dedicate a specific traffic class—typically CoS 3 mapped to VLAN PCP 3—exclusively to RoCEv2. When switch queue occupancy for CoS 3 exceeds the XOFF threshold, the switch emits an 802.1Qbb PAUSE frame upstream. The upstream sender temporarily freezes its CoS 3 transmission queue for the duration of the pause quanta while allowing other traffic classes to flow.*
>
> *However, pause frames take time to propagate over the wire, and packets already in flight must be absorbed. We dimension the switch headroom buffer mathematically: Headroom must be strictly greater than twice the one-way propagation delay times link bandwidth, plus switch pause serialization time, plus RNIC reaction time, plus one full MTU drain lag. If the headroom is undersized by even a few kilobytes, in-flight packets will overflow the buffer and drop, triggering the exact Go-Back-N collapse we designed PFC to avoid.*
>
> *Because unconstrained PFC pause cascades can form closed cyclic buffer dependencies across leaf-spine ECMP paths—triggering permanent PFC Deadlocks where all switches freeze—we deploy DCQCN as a preventative layer. We configure switches to perform Random Early Detection: when queue depth exceeds Kmin, the switch marks the ECN bits in the IP header with Congestion Encountered (`11`). The receiver RNIC notices the CE mark and emits a Congestion Notification Packet (CNP) back to the sender, prompting the sender's hardware rate limiter to throttle injection.*
>
> *Finally, as a fail-safe against deadlocks, we configure hardware PFC Watchdogs on all switch ports. If a queue remains paused beyond a strict threshold—such as 100 milliseconds—the watchdog forcibly drops the queue's packets and unpauses the port, sacrificing a localized flow to save the entire data center fabric from total freeze."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

```
┌────┬─────────────────────────────────────────────────┬────────────────────────────────────────────────────────┐
│ #  │ ARCHITECTURAL INVARIANT                         │ VERIFICATION CRITERIA & EVIDENCE                       │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 1  │ Dual Kernel Bypass Invariant                    │ Data transmission and reception paths execute zero     │
│    │                                                 │ operating system syscalls; doorbells are rung via MMIO.│
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 2  │ Remote Zero-CPU Invariant                       │ One-sided RDMA operations execute via remote RNIC PCIe │
│    │                                                 │ DMA; target node CPU records strictly 0 instructions.  │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 3  │ Virtual Memory Pinning Invariant                │ Memory Regions must be pinned via `ibv_reg_mr()` to    │
│    │                                                 │ prevent OS page migration during asynchronous DMA.     │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 4  │ Hardware Key Authorization Invariant            │ Inbound packets must present valid `rkey` matching     │
│    │                                                 │ target Protection Domain, or RNIC halts via error code.│
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 5  │ Lossless Fabric Drop Invariant                  │ RoCEv2 fabrics must guarantee 0 drops via PFC (802.1Qbb│
│    │                                                 │ to prevent catastrophic Go-Back-N throughput collapse. │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 6  │ Headroom Buffer Dimensioning Formula            │ B_headroom >= C * (2*T_prop + T_tx_pause + T_rx_rnic)  │
│    │                                                 │ + MTU. Under-dimensioning triggers fatal packet drops. │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 7  │ Queue Pair State Progression Invariant          │ QP must transition RESET -> INIT -> RTR -> RTS before  │
│    │                                                 │ `post_send()` or one-sided RDMA writes are permitted.  │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 8  │ PCIe Transaction Symmetry Invariant             │ `RDMA_WRITE` uses Posted Writes (saturating PCIe bus); │
│    │                                                 │ `RDMA_READ` uses Non-Posted Split Transactions (slow). │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 9  │ Unsignaled Completion Batching Invariant        │ CQ overflow is prevented by signaling only 1-in-N WQEs;│
│    │                                                 │ polling the N-th CQE proves all prior WQEs succeeded.  │
├────┼─────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ 10 │ RoCEv2 L3/L4 Wire Framing Invariant             │ RoCEv2 encapsulation must strictly use UDP port 4791   │
│    │                                                 │ with dynamic UDP source port hashing for switch ECMP.  │
└────┴─────────────────────────────────────────────────┴────────────────────────────────────────────────────────┘
```

---

## 🏆 SUMMARY OF DAY 86 MASTERY

With the completion of **Day 86**, you have achieved mastery over the foundational networking fabric of ultra-low-latency financial systems and hyperscale distributed computing:
* **The Elimination of OS Overhead:** Why standard Linux networking consumes $5–15\,\mu\text{s}$ per packet, and how RDMA bypasses both local and remote kernels.
* **The Physics of Zero-Remote-CPU Access:** The mechanics of one-sided `RDMA_WRITE` and `RDMA_READ`, where remote RNIC DMA engines read and write host DRAM across PCIe without waking remote CPU pipelines.
* **The Verbs API Architecture:** Protection Domains (PD), Pinned Memory Regions (MR), Memory Translation Tables (MTT), Queue Pairs (QP), and Completion Queues (CQ).
* **Lossless Ethernet Engineering:** How RoCEv2 encapsulates InfiniBand transport inside UDP port 4791, and how Priority Flow Control (PFC, 802.1Qbb) and ECN/DCQCN prevent packet drops.
* **Microarchitectural Buffer Dimensioning:** The mathematical derivation of PFC headroom buffer sizing ($B_{\text{headroom}} \ge 2 \cdot \text{RTT} \cdot C + \text{DeviceLatency} + \text{MTU}$) and the prevention of PFC deadlocks.
* **Production Hardening:** Hardening against stale `rkey` violations, asymmetric PCIe read bottlenecks, Completion Queue overflows, and Receiver Not Ready (RNR) states.

You are now prepared to advance to **Day 87: Lock-Free Mechanical Sympathy: LMAX Disruptor & Cache Line Engineering**, eliminating inter-core lock contention and false sharing on multi-core silicon.

---

> **Navigation:** [⬅️ Previous: Day 85: Kernel Bypass Networking: DPDK, Poll Mode Drivers & User-Space DMA](Day_85_Kernel_Bypass_Networking_DPDK_and_User_Space_DMA.md) | [🏠 Master Navigation Hub](../CS_AND_SYSTEMS_ENGINEERING_ROADMAP.md) | [📖 Pillar 14 Roadmap](ROADMAP.md) | [Next: Day 87: Lock-Free Mechanical Sympathy: LMAX Disruptor & Cache Line Engineering ➡️](Day_87_Lock_Free_Mechanical_Sympathy_LMAX_Disruptor_and_Cache_Lines.md)
