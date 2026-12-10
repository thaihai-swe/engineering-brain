---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

# ☸️ DAY 67: KUBELET INTERNALS, PLEG RELIST DYNAMICS, CRI RUNTIMES & CGROUPS V2

> **Navigation:** [⬅️ Previous: Day 66: Kube-Scheduler Algorithms, Multidimensional Bin-Packing & Topology Affinity](day-066-kube-scheduler-algorithms-bin-packing-topology.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 11 Roadmap](cloud-native-kubernetes-roadmap.md) | [Next: Day 68: Cloud-Native Networking: CNI Plugins, eBPF Socket Redirection & IPVS ➡️](day-068-cloud-native-networking-cni-plugins-ebpf-and-ipvs.md)

---

```
========================================================================================================================
           DAY 67: KUBELET INTERNALS, PLEG RELIST DYNAMICS, CRI RUNTIMES & LINUX CGROUPS V2
========================================================================================================================

  [ KUBELET SYNCLOOP MULTIPLEXER ]    select(configCh, plegCh, syncCh, housekeepingCh, probeCh)
                                                            │
  [ PLEG RELIST ENGINE ]              Periodic CRI Container Polling ──► Differential State Machine
                                      (Started / Died / Removed) ──► Watchdog Timeout: NodeNotReady!
                                                            │
  [ CRI RUNTIME FABRIC ]              gRPC Boundary ──► containerd ──► containerd-shim-v2 ──► runc / crun
                                      Namespaces: PID • Mount • Net • IPC • UTS • User
                                                            │
  [ UNIFIED CGROUPS V2 TREE ]         /sys/fs/cgroup/kubepods.slice/kubepods-<qos>.slice/pod<UID>/<CID>
                                      • cpu.max: Quota / Period CFS Bandwidth Controller
                                      • memory.high: Reclaim Throttling vs memory.max: Hard OOM Kill
                                      • Pressure Stall Information (PSI): some / full stall telemetry
                                                            │
  [ LINUX OOM KILLER SCORING ]        oom_score = (memory_current / total_memory) * 1000 + oom_score_adj
                                      Guaranteed: -997 • Burstable: [2, 999] • BestEffort: 1000
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

In the distributed architecture of Kubernetes, the control plane components (`kube-apiserver`, `etcd`, `kube-scheduler`, and `kube-controller-manager`) formulate declarative intent and schedule workloads onto compute nodes. However, the physical realization of this desired state—the actual creation of processes, the isolation of kernel namespaces, the enforcement of CPU and memory boundaries, and the telemetry-driven self-healing of containers—rests entirely upon the shoulders of the **Kubelet**.

The Kubelet is the node agent that lives in the uncomfortable gap between distributed control systems and low-level Linux kernel primitives. A Principal Cloud-Native Systems Engineer must understand the mechanical reality beneath the container abstraction: how the Kubelet multiplexes events across concurrent asynchronous channels, how the **Pod Lifecycle Event Generator (PLEG)** samples and detects container state transitions, how the **Container Runtime Interface (CRI)** delegates execution across UNIX domain sockets to `containerd` and OCI runtimes, and how **Linux cgroups v2** governs hardware allocation at microsecond granularity.

---

### 1.1 The Anatomy of the Node Agent: Kubelet Control Flow

At its heart, the Kubelet is an event-driven reconciliation agent governed by an infinite synchronization loop: `syncLoop()`. Located in `pkg/kubelet/kubelet.go`, the Kubelet does not constantly execute heavyweight state evaluations on a single blocking thread. Instead, it multiplexes five distinct asynchronous input streams via Go channel semantics (`syncLoopIteration()`):

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                   KUBELET SYNCLOOP ARCHITECTURE                                   │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│  [Source A: PodConfig (configCh)] ───►  API Server Watch, Static Manifests, HTTP Endpoints       │
│                                                   │                                               │
│  [Source B: PLEG Events (plegCh)] ───►  ContainerStarted, ContainerDied, ContainerRemoved         │
│                                                   │                                               │
│  [Source C: Sync Ticker (syncCh)] ───►  Periodic Resync Tick (Default: 10s Frequency)             │
│                                                   │                                               │
│  [Source D: Housekeeping (hkCh) ] ───►  Garbage Collection, Ghost Pods, Dead Cgroup Pruning       │
│                                                   │                                               │
│  [Source E: Probe Results (liveness)]►  Liveness / Readiness / Startup Health Failures            │
│                                                   ▼                                               │
│                                       ┌───────────────────────┐                                   │
│                                       │  syncLoopIteration()  │                                   │
│                                       │ (Multiplexed Select)  │                                   │
│                                       └───────────┬───────────┘                                   │
│                                                   │                                               │
│                                                   ▼                                               │
│                                       ┌───────────────────────┐                                   │
│                                       │      podWorkers       │                                   │
│                                       │ (Per-Pod Goroutines)  │                                   │
│                                       └───────────┬───────────┘                                   │
│                                                   │                                               │
│                         ┌─────────────────────────┼─────────────────────────┐                     │
│                         ▼                         ▼                         ▼                     │
│                 ┌───────────────┐         ┌───────────────┐         ┌───────────────┐             │
│                 │  Worker Pod A │         │  Worker Pod B │         │  Worker Pod C │             │
│                 └───────────────┘         └───────────────┘         └───────────────┘             │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

1. **`configCh` (Pod Configuration Channel):** Receives mutations from three distinct configuration providers:
   - **API Server Watch:** Workloads bound to this node by `kube-scheduler`.
   - **Static Pod Manifests (`/etc/kubernetes/manifests`):** Critical control plane static pods (`etcd`, `kube-apiserver`, `kube-controller-manager`) managed directly by the local filesystem.
   - **HTTP Endpoint:** Legacy or custom cluster bootstrapping endpoints.
2. **`plegCh` (PLEG Event Channel):** Delivers differential container lifecycle events (`ContainerStarted`, `ContainerDied`, `ContainerRemoved`) emitted by the Pod Lifecycle Event Generator.
3. **`syncCh` (Periodic Sync Ticker):** Fires at a configurable interval (typically every 10 seconds) to force a full re-evaluation of all pods whose status may not have changed, ensuring eventual consistency in the presence of dropped events.
4. **`housekeepingCh` (Housekeeping Ticker):** Runs background maintenance routines, including container log rotation, dead container garbage collection, unused volume unmounting, and orphan cgroup slice removal.
5. **`probeManager.Updates()` (Probe Results Channel):** Ingests asynchronous health check transitions emitted by the `prober` subsystem. If a liveness probe fails consecutively past its `failureThreshold`, an event is piped to trigger container termination and restart.

#### The `podWorkers` Decoupling Pattern
If `syncLoopIteration()` executed the actual reconciliation logic—such as issuing blocking gRPC calls to pull container images or mount storage volumes—a single unresponsive disk I/O operation on Pod A would stall the entire event loop, freezing all other pods on the node.

To eliminate this Head-of-Line (HoL) blocking, Kubelet delegates reconciliation to **`podWorkers`**. The `podWorkers` subsystem maintains a table of per-pod worker routines (goroutines in Go, worker threads in C++). When `syncLoop` receives an event targeting Pod UID $X$, it enqueues the task into Pod $X$'s dedicated worker queue. The worker executes `syncPod()`, which calculates the delta between the desired `PodSpec` and the actual container state reported by CRI, executing container starts, stops, and volume attachments concurrently with other pods.

---

### 1.2 Pod Lifecycle Event Generator (PLEG) Dynamics

To understand why PLEG exists, one must understand how Kubernetes functioned prior to Kubernetes v1.2.

In early Kubernetes versions, every time a pod needed reconciliation, the Kubelet executed synchronous, blocking container inspect calls (`docker inspect`) across all containers in the pod. On a node running 100 pods with an average of 3 containers each, a single 10-second sync loop iteration triggered:
$$100 \times 3 = 300 \text{ synchronous RPCs every 10 seconds}$$
This created massive CPU spikes on the container runtime, saturated the UNIX domain socket backlog, and caused catastrophic serialization delays.

#### The PLEG Design
Introduced to solve this RPC storm, PLEG decouples container state detection from pod synchronization. PLEG operates as a background polling engine running at a default frequency of **1.0 second** (configurable via `--pleg-relist-period`):

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                     PLEG RELIST CYCLE ALGORITHM                                   │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│   1. WAKEUP (Ticker = 1000ms)                                                                     │
│      │                                                                                            │
│      ▼                                                                                            │
│   2. QUERY RUNTIME (Single Batch RPC)                                                             │
│      runtime.GetPods(true) ──► ListContainers() + ListPodSandbox() via CRI gRPC Socket           │
│      │                                                                                            │
│      ▼                                                                                            │
│   3. DIFFERENTIAL ANALYSIS                                                                        │
│      For each Pod UID:                                                                            │
│        Compare Runtime Container States with PLEG Old Cache (old_containers_cache)                │
│        • Was Absent / Waiting  ──► Now Running    ==► Emit ContainerStarted                       │
│        • Was Running           ──► Now Exited     ==► Emit ContainerDied                          │
│        • Was in Old Cache      ──► Absent in CRI  ==► Emit ContainerRemoved                       │
│      │                                                                                            │
│      ▼                                                                                            │
│   4. EVENT PIPELINE                                                                               │
│      Push differential PLEGEvent struct to plegCh (Buffered Channel)                              │
│      │                                                                                            │
│      ▼                                                                                            │
│   5. UPDATE CACHE & RECORD TIMESTAMP                                                              │
│      old_containers_cache = current_runtime_state                                                 │
│      last_relist_timestamp = time.Now()                                                           │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### The PLEG Relist Latency Cliff & `NodeNotReady`
While PLEG radically reduced container runtime polling overhead by batching state inspections, it introduced a single catastrophic point of failure: **the PLEG relist duration**.

PLEG includes a built-in health watchdog. If the time elapsed since the start of the previous relist exceeds the healthy threshold (default: **3 minutes**, defined by `pleg.generic.healthyThreshold`), PLEG marks itself as unhealthy:

$$\Delta T_{\text{relist}} > 3\text{m0s} \implies \text{PLEG is not healthy}$$

When `pleg.Healthy()` returns false, the Kubelet's `nodeStatusManager` immediately intervenes during its node heartbeat cycle (`syncNodeStatus()`):
1. The Kubelet marks the node condition **`NodeReady = False`** with Reason: `KubeletNotReady` and Message: `PLEG is not healthy`.
2. The Kubelet fails its local `/healthz` HTTP endpoint.
3. If the condition persists past the `node-monitor-grace-period` (default: 40 seconds) on the Kubernetes Controller Manager, the `node-lifecycle-controller` taints the node with `node.kubernetes.io/not-ready:NoExecute` and begins **evicting all running pods**, scheduling them onto other nodes.

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                  PLEG COLLAPSE CASCADE TIMELINE                                   │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│  T = 0s     Disk I/O stall causes containerd / runc to hang on cgroups or statfs in D-state.     │
│  T = 1s     PLEG invokes ListContainers() over unix:///run/containerd/containerd.sock.          │
│  T = 60s    containerd gRPC worker pool becomes saturated with hung inspect calls.               │
│  T = 180s   PLEG watchdog trips: "PLEG is not healthy: relist took longer than 3m0s".            │
│  T = 185s   NodeStatusManager updates API Server: NodeCondition Ready = False.                    │
│  T = 225s   Controller-Manager node-lifecycle grace period expires (40s).                        │
│  T = 230s   Pod eviction begins: Workloads forcefully evicted from a healthy kernel compute node! │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Evented PLEG (KEP-3386)
Recognizing that periodic polling remains fundamentally vulnerable to scale bottlenecks and runtime stalls, Kubernetes v1.25+ introduced **Evented PLEG** (KEP-3386). 
Instead of Kubelet polling CRI every 1000ms, the container runtime (`containerd` or `CRI-O`) leverages Linux kernel inotify and cgroups eBPF/netlink sockets to watch container state transitions, streaming events asynchronously to Kubelet over a bidirectional gRPC stream (`GetContainerEvents`). PLEG relists then fall back to a low-frequency safety net (e.g., every 5 minutes), virtually eliminating runtime polling overhead.

---

### 1.3 Container Runtime Interface (CRI) & OCI Execution Hierarchy

The Kubelet does not interact with the Linux kernel directly to create processes; it delegates container lifecycle management to an OCI-compliant container runtime via the **Container Runtime Interface (CRI)**.

CRI is defined as a pair of gRPC services exposed over a local UNIX domain socket (`/run/containerd/containerd.sock` or `/run/crio/crio.sock`):
1. **`RuntimeService`:** Manages the lifecycle of Pod Sandboxes, containers, execution (`exec`), and port forwarding.
2. **`ImageService`:** Pulls, unpacks, queries, and deletes OCI container images.

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 CRI OCI EXECUTION HIERARCHY                                       │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│      ┌─────────────────────────┐                                                                  │
│      │         KUBELET         │                                                                  │
│      └────────────┬────────────┘                                                                  │
│                   │ gRPC over UNIX Socket (/run/containerd/containerd.sock)                       │
│                   ▼                                                                               │
│      ┌─────────────────────────┐                                                                  │
│      │       containerd        │ (Host Daemon: Image Unpacking, Snapshotters, Metrics)            │
│      └────────────┬────────────┘                                                                  │
│                   │ fork / exec                                                                   │
│                   ▼                                                                               │
│      ┌─────────────────────────┐                                                                  │
│      │   containerd-shim-v2    │ (1 Process per Pod / Sandbox: Isolates containerd restarts)     │
│      └────────────┬────────────┘                                                                  │
│                   │ fork / exec & exit                                                            │
│                   ▼                                                                               │
│      ┌─────────────────────────┐                                                                  │
│      │       runc / crun       │ (OCI CLI Binary: Configures Namespaces & cgroups via clone())    │
│      └────────────┬────────────┘                                                                  │
│                   │ pivot_root() & execve()                                                       │
│                   ▼                                                                               │
│      ┌─────────────────────────┐                                                                  │
│      │   Container Workload    │ (PID 1 in Container PID Namespace)                              │
│      └─────────────────────────┘                                                                  │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Why Does `containerd-shim-v2` Exist?
A classic systems engineering question asks: *Why not have `containerd` manage the container process directly? Why introduce an intermediate shim process?*

The shim serves three mission-critical operational requirements:
1. **Daemon Restart Resilience:** If `containerd` crashes, panics, or undergoes an in-place software upgrade, the shim remains alive. Because the container process is a child of the shim (not `containerd`), the workload continues executing without packet drops or process termination. Once `containerd` restarts, it reconnects to the shim's UNIX domain control socket.
2. **File Descriptor & TTY Holding:** The shim holds open standard input, standard output, and standard error (`stdin`, `stdout`, `stderr`), as well as the master side of pseudo-terminals (PTY). If the daemon restarts, logs are not lost.
3. **Subreaper & Exit Status Preservation:** In Linux, when a child process terminates, it becomes a zombie until its parent calls `waitpid()`. If the container process dies while `containerd` is down, the shim catches the `SIGCHLD`, records the exit code (e.g., Exit Code 137), and reports it cleanly when Kubelet inquires via CRI.

#### The Pod Sandbox & The Pause Container
When Kubelet receives instructions to launch a Pod, it does not immediately create the user's application containers. It first calls `RunPodSandbox()`.
This launches a specialized, tiny container: the **Pause Container** (`registry.k8s.io/pause`). The pause container executes an ultra-minimal C program that does two things:
1. Calls `pause()` to enter an infinite uninterruptible sleep.
2. Acts as PID 1 to reap orphaned zombie processes that escape child namespaces.

More importantly, the pause container **creates and holds the Linux namespaces** that define the Pod execution boundary:
- **Network Namespace (`CLONE_NEWNET`):** Holds the pod's IP address, virtual ethernet interface (`veth`), routing table, and iptables/nftables chains. All application containers in the pod join this namespace via `setns()`, allowing them to communicate over `localhost`.
- **IPC Namespace (`CLONE_NEWIPC`):** Enables POSIX shared memory (`/dev/shm`) and System V IPC between containers in the same pod.
- **UTS Namespace (`CLONE_NEWUTS`):** Isolates the hostname.

---

### 1.4 Linux Kernel Isolation: Namespaces & Unified cgroups v2

The core virtualization of Linux is achieved not by hypervisors, but through two orthogonal kernel subsystems:
- **Namespaces:** Restrict **what a process can see** (PID, Mount, Network, IPC, UTS, User, Cgroup).
- **Control Groups (cgroups):** Restrict **how much hardware a process can consume** (CPU, Memory, I/O, PIDs, RDMA).

#### The Architectural Transition: cgroups v1 vs cgroups v2
For over a decade, Linux ran on **cgroups v1**. In cgroups v1, each controller (cpu, memory, blkio, pids) operated in its own independent, isolated directory hierarchy under `/sys/fs/cgroup`:
- `/sys/fs/cgroup/cpu,cpuacct/`
- `/sys/fs/cgroup/memory/`
- `/sys/fs/cgroup/blkio/`

This decentralized model caused severe architectural bugs in production:
1. **Broken Buffered I/O Attribution:** In cgroups v1, dirty page cache writebacks could not be attributed to the originating memory cgroup. Memory was tracked in `memory/`, while disk write throttling lived in `blkio/`. As a result, memory-intensive processes that generated heavy disk I/O evaded writeback throttling, crashing the host kernel.
2. **Multi-Hierarchy Inconsistencies:** A process could belong to Group A in the CPU hierarchy, but Group B in the Memory hierarchy. This rendered cross-resource scheduling algorithms mathematically impossible.
3. **Deadlocks in Controller Removal:** Tearing down empty cgroup directories frequently deadlocked due to internal reference counting loops across disjoint controller trees.

**cgroups v2** (unified hierarchy) resolved this by introducing a **single, unified directory tree** rooted at `/sys/fs/cgroup`:

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 UNIFIED CGROUPS V2 SLICE HIERARCHY                                │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│  /sys/fs/cgroup                                                                                   │
│  ├── cgroup.controllers (cpu memory io pids rdma)                                                 │
│  ├── cgroup.subtree_control (+cpu +memory +io +pids)                                              │
│  │                                                                                                │
│  └── kubepods.slice/                                                                              │
│      ├── cgroup.subtree_control (+cpu +memory)                                                    │
│      │                                                                                            │
│      ├── kubepods-burstable.slice/                                                                │
│      │   └── pod550e8400-e29b-41d4-a716-446655440000.slice/                                       │
│      │       ├── cgroup.subtree_control (+cpu +memory)                                            │
│      │       ├── cri-containerd-a1b2c3d4.scope/                                                   │
│      │       │   ├── cpu.max        (50000 100000  -> 0.5 CPU limit)                              │
│      │       │   ├── cpu.stat       (nr_periods, nr_throttled, throttled_usec)                    │
│      │       │   ├── memory.current (Current Resident Memory Bytes)                               │
│      │       │   ├── memory.high    (Soft Throttle Reclaim Threshold)                             │
│      │       │   ├── memory.max     (Hard Out-Of-Memory Boundary)                                 │
│      │       │   └── memory.pressure(PSI: some / full stall telemetry)                            │
│      │       │                                                                                    │
│      │       └── cri-containerd-e5f6g7h8.scope/ (Sidecar Container)                              │
│      │                                                                                            │
│      ├── kubepods-guaranteed.slice/                                                               │
│      │   └── pod6ba7b810-9dad-11d1-80b4-00c04fd430c8.slice/                                       │
│      │                                                                                            │
│      └── kubepods-besteffort.slice/                                                               │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Core Rules of cgroups v2:
- **No-Internal-Processes Rule:** A non-root cgroup can either distribute resources to child cgroups (via `cgroup.subtree_control`), or host leaf processes (`cgroup.procs`), **but never both**. This eliminates ambiguous parent-child resource competition.
- **Top-Down Delegation:** Controllers can only be enabled in child slices if they are explicitly enabled in the parent slice's `cgroup.subtree_control`.

---

### 1.5 Linux Kernel OOM Killer Scoring & QoS Alignment

When physical RAM is completely exhausted and page cache reclaim fails, the Linux kernel invokes the **Out-Of-Memory (OOM) Killer** (`mm/oom_kill.c`). The kernel iterates through all running processes on the system, assigns each process a `badness` score, and terminates (`SIGKILL`, Exit Code 137) the process with the highest score.

The kernel badness heuristic evaluates:
$$\text{badness} = \left( \frac{\text{resident\_memory}}{\text{total\_physical\_memory}} \times 1000 \right) + \text{oom\_score\_adj}$$

The Kubelet dynamically programs `/proc/$PID/oom_score_adj` (ranging from $-1000$ to $+1000$) to align kernel termination priorities with Kubernetes **Quality of Service (QoS)** classes:

```
┌─────────────────┬──────────────────────────────────┬──────────────────────────────────────────────┐
│ QoS CLASS       │ RESOURCE CRITERIA                │ KERNEL oom_score_adj VALUE                   │
├─────────────────┼──────────────────────────────────┼──────────────────────────────────────────────┤
│ 1. Guaranteed   │ Requests == Limits for CPU & Mem │ -997 (Immune to OOM; -1000 reserved for node)│
├─────────────────┼──────────────────────────────────┼──────────────────────────────────────────────┤
│ 2. Burstable    │ Requests < Limits OR Requests != │ Dynamic: 1000 - floor(1000 * Request / Node) │
│                 │ (Calculated proportionally)      │ Clamped strictly between [2, 999]            │
├─────────────────┼──────────────────────────────────┼──────────────────────────────────────────────┤
│ 3. BestEffort   │ Zero Requests, Zero Limits       │ 1000 (First candidate selected for SIGKILL)  │
└─────────────────┴──────────────────────────────────┴──────────────────────────────────────────────┘
```

By assigning BestEffort containers an `oom_score_adj` of $+1000$, the kernel guarantees that when memory pressure occurs, sacrificial batch jobs are terminated instantly before stateful, revenue-generating Guaranteed services are touched.

---

## 2. 🧮 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

To operate hyperscale clusters with determinism, systems architects must master the governing equations of node execution, from RPC serialization queues to CFS scheduling bandwidth and Pressure Stall Information.

---

### 2.1 PLEG Relist Latency Scaling & Bottleneck Derivation

The time required for PLEG to complete a single relist cycle, $T_{\text{relist}}$, is a function of node pod density $N_{\text{pods}}$, container density per pod $C_p$, gRPC round-trip network/socket overhead $t_{\text{RPC}}$, and the kernel inspection latency of individual container processes $t_{\text{inspect}}$:

$$T_{\text{relist}} = t_{\text{batch\_RPC}} + \sum_{p=1}^{N_{\text{pods}}} \sum_{c=1}^{C_p} t_{\text{inspect\_ctr}}(p, c)$$

In CRI runtimes where container status inspection is parallelized across an internal worker pool of bounded size $W$ (e.g., `containerd` worker pool concurrency $W = 16$):

$$T_{\text{relist}} = t_{\text{RPC}} + \left\lceil \frac{\sum_{p=1}^{N_{\text{pods}}} C_p}{W} \right\rceil \cdot \bar{t}_{\text{inspect}}$$

#### The D-State Latency Spike Cliff
Under normal operations, $\bar{t}_{\text{inspect}} \approx 0.5\text{ms}$. With $N_{\text{pods}} = 110$ and $C_p = 2$ (220 containers) and $W = 16$:
$$T_{\text{relist}} \approx 2\text{ms} + \left\lceil \frac{220}{16} \right\rceil \times 0.5\text{ms} = 2\text{ms} + (14 \times 0.5\text{ms}) = 9.0\text{ms}$$
This is well within the 1000ms relist period.

However, if a slow network filesystem (NFS/Ceph) or saturated storage device causes a container process or its cgroup hierarchy to enter **kernel Uninterruptible Sleep (`TASK_UNINTERRUPTIBLE` / D-state)** during an open or stat syscall:
$$t_{\text{inspect\_ctr}} \to t_{\text{I/O\_timeout}} \approx 30,000\text{ms} \quad (30\text{ seconds})$$
Because all $W = 16$ runtime worker threads quickly block on D-state locks, throughput drops to zero:
$$T_{\text{relist}} \gg 180,000\text{ms} \quad (3\text{ minutes})$$
This mathematically guarantees that the PLEG watchdog will trip, triggering an eviction storm.

---

### 2.2 Completely Fair Scheduler (CFS) Bandwidth Allocation & Throttling Physics

When a Kubernetes container specifies a CPU limit:
```yaml
resources:
  limits:
    cpu: "2.5"
```
The Kubelet translates this core value into Linux kernel CFS Bandwidth parameters in `/sys/fs/cgroup/.../cpu.max`:

$$\text{quota} = \lfloor \text{limit}_{\text{cores}} \times \text{period} \rfloor$$

The default CFS period ($\tau_{\text{period}}$) in Linux and Kubernetes is **$100,000 \mu\text{s}$ ($100\text{ms}$)**.
For $\text{limit} = 2.5\text{ cores}$:
$$\text{quota} = 2.5 \times 100,000\mu\text{s} = 250,000\mu\text{s}$$
The container is granted $250\text{ms}$ of aggregate CPU execution time across all physical cores per $100\text{ms}$ scheduling window.

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                               CFS PERIOD BANDWIDTH BURST TRAP                                     │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│  Quota = 100ms per 100ms period (1.0 Core). Workload: 10 concurrent threads.                      │
│                                                                                                   │
│  0ms                   10ms                                                           100ms       │
│  ├──────────────────────┼──────────────────────────────────────────────────────────────┤          │
│  │ 10 Threads execute   │ Quota completely exhausted! (10 threads * 10ms = 100ms quota)│          │
│  │ concurrently at 100% │ Kernel CFS Throttler puts all 10 threads to SLEEP!           │          │
│  │ compute speed        │ (Zero CPU usage for remaining 90ms of window!)               │          │
│  └──────────────────────┴──────────────────────────────────────────────────────────────┘          │
│  ▲                      ▲                                                              ▲          │
│  │                      │                                                              │          │
│  Period Begins          THROTTLED (Latency Spike!)                             Next Period Replenish
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### The Multi-Threaded Starvation Theorem
Let a service spawn $M$ worker threads (e.g., a Java JVM or Go HTTP server handling incoming web requests concurrently).
If $M > \text{limit}_{\text{cores}}$, all $M$ threads may execute simultaneously across distinct physical cores. The time $t_{\text{exhaust}}$ at which the container's entire window quota is completely consumed is:

$$t_{\text{exhaust}} = \frac{\text{quota}}{M} = \frac{\text{limit}_{\text{cores}} \times \tau_{\text{period}}}{M}$$

If $\text{limit}_{\text{cores}} = 1.0$, $\tau_{\text{period}} = 100\text{ms}$, and $M = 10$:
$$t_{\text{exhaust}} = \frac{100\text{ms}}{10} = 10\text{ms}$$
For the remaining $90\text{ms}$ of the period, the Linux kernel **freezes all threads in the cgroup**. 
The proportion of time the workload spends completely starved of CPU is:

$$\text{Starvation Percentage} = \left( 1 - \frac{\text{limit}_{\text{cores}}}{M} \right) \times 100\% = \left( 1 - \frac{1}{10} \right) \times 100\% = 90\%$$

This explains why multi-threaded microservices exhibit severe P99 latency spikes (jumping from 5ms to 95ms) even when historical average CPU utilization metrics report only **$20\%$ CPU usage**!

---

### 2.3 Memory cgroup v2 Paging & Reclaim Throttling Equations

In cgroups v2, memory management is governed by two key thresholds: `memory.high` and `memory.max`.

$$M_{\text{current}} = M_{\text{anon}} + M_{\text{file}} + M_{\text{shmem}} + M_{\text{kernel\_slab}}$$

1. **`memory.max` (Hard Boundary):**
   If $M_{\text{current}} + \Delta M > M_{\text{max}}$, the allocating thread triggers synchronous in-kernel direct reclaim. If the kernel cannot free enough file-backed page cache pages to bring memory below $M_{\text{max}}$, the **OOM Killer fires synchronously**, terminating the container.
2. **`memory.high` (Soft Throttle Threshold):**
   If $M_{\text{current}} > M_{\text{high}}$, the kernel does not kill the process. Instead, it imposes an asynchronous **synthetic allocation delay** on every page fault:

$$T_{\text{delay}} = \alpha \times \frac{M_{\text{current}} - M_{\text{high}}}{M_{\text{high}}} \times T_{\text{base\_penalty}}$$

This forces memory-allocating threads to sleep proportional to how far they exceed `memory.high`, giving background reclaim daemons (`kswapd`) time to write dirty file pages to disk without triggering a destructive OOM kill.

---

### 2.4 Pressure Stall Information (PSI) Mathematical Physics

Traditional load averages conflate CPU demand with disk wait and fail to quantify resource starvation. Linux Pressure Stall Information (PSI) resolves this by measuring exact lost execution wall-clock time across three resources: `cpu`, `memory`, and `io`.

PSI tracks two operational metrics over sliding windows $\Delta T \in \{10\text{s}, 60\text{s}, 300\text{s}\}$:
- **`some`:** At least one thread was stalled on resource acquisition while other threads made progress.
- **`full`:** **All non-idle threads** in the cgroup were simultaneously stalled. The cgroup made zero forward progress.

$$\text{Stall Ratio} = \frac{\sum_{i=1}^{\text{threads}} \int_{0}^{\Delta T} \mathbf{1}_{\{\text{state}(i, t) = \text{STALLED}\}} \, dt}{N_{\text{active\_threads}} \times \Delta T}$$

The kernel calculates the exponential moving average ($PSI_{\text{EMA}}$) across time window $\tau$:

$$PSI_{\text{EMA}}(t) = PSI_{\text{EMA}}(t - \Delta t) \cdot e^{-\frac{\Delta t}{\tau}} + \Delta \text{stall} \cdot \left( 1 - e^{-\frac{\Delta t}{\tau}} \right)$$

When `memory.pressure` reports `full avg10 > 25.0`, it indicates that all threads in the container spent $25\%$ of their wall-clock time completely frozen waiting for page reclaims or swap-ins, signaling imminent collapse.

---

## 3. 🗺️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

---

### Blueprint 1: Kubelet SyncLoop Channel Multiplexer Architecture

```
========================================================================================================================
                                KUBELET SYNCLOOP CHANNEL MULTIPLEXER TOPOLOGY
========================================================================================================================

  [ API Server Watch ]        [ Static Pods ]         [ PLEG Relist ]         [ Prober Engine ]     [ Housekeeping ]
  (configCh: ADD/UPD/DEL)    (/etc/kubernetes/..)    (plegCh: Started/Died)  (probeCh: Liveness)    (hkCh: Every 2s)
          │                          │                       │                       │                     │
          ▼                          ▼                       ▼                       ▼                     ▼
  ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │                                    KUBELET SYNCLOOP MULTIPLEXER (Go Select)                                 │
  │                                                                                                             │
  │  select {                                                                                                   │
  │    case u := <-configCh:       kl.handlePodUpdates(u)                                                       │
  │    case e := <-plegCh:         kl.handlePLEGEvents(e)                                                       │
  │    case <-syncCh:              kl.handleSyncTicker()                                                        │
  │    case p := <-probeCh:        kl.handleProbeResults(p)                                                     │
  │    case <-housekeepingCh:      kl.handleHousekeeping()                                                      │
  │  }                                                                                                          │
  └──────────────────────────────────────────────────────┬──────────────────────────────────────────────────────┘
                                                         │
                                                         ▼ Dispatch by Pod UID
  ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │                                           podWorkers ENGINE                                                 │
  │                                                                                                             │
  │   podWorkersMap: map[types.UID]chan UpdatePodOptions                                                        │
  │                                                                                                             │
  │         ┌──────────────────────────────┬──────────────────────────────┬──────────────────────────────┐      │
  │         │                              │                              │                              │      │
  │         ▼                              ▼                              ▼                              ▼      │
  │  ┌──────────────┐               ┌──────────────┐               ┌──────────────┐               ┌──────────┐  │
  │  │ Worker Pod 1 │               │ Worker Pod 2 │               │ Worker Pod 3 │               │ Worker N │  │
  │  │  (Goroutine) │               │  (Goroutine) │               │  (Goroutine) │               │(Goroutine│  │
  │  └──────┬───────┘               └──────┬───────┘               └──────┬───────┘               └────┬─────┘  │
  └─────────┼──────────────────────────────┼──────────────────────────────┼────────────────────────────┼────────┘
            │                              │                              │                            │
            ▼                              ▼                              ▼                            ▼
  ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │                                 CONTAINER RUNTIME INTERFACE (CRI CLIENT)                                    │
  │                                                                                                             │
  │  • RunPodSandbox()      • CreateContainer()      • StartContainer()     • StopContainer()                   │
  └──────────────────────────────────────────────────────┬──────────────────────────────────────────────────────┘
                                                         │ gRPC over UNIX Socket (/run/containerd/containerd.sock)
                                                         ▼
  ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │                                       CONTAINER RUNTIME (containerd)                                        │
  └─────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
========================================================================================================================
```

---

### Blueprint 2: PLEG Relist Cycle & Differential Event Emission Sequence

```
========================================================================================================================
                       PLEG RELIST CYCLE & DIFFERENTIAL EVENT EMISSION SEQUENCE
========================================================================================================================

  Kubelet SyncLoop              PLEG Watchdog                 PLEG Engine                     CRI (containerd)
         │                           │                             │                                 │
         │                           │                   [Ticker Fires (1000ms)]                     │
         │                           │                             │                                 │
         │                           │                             │─── ListContainers() ───────────►│
         │                           │                             │    (gRPC RuntimeService)        │
         │                           │                             │                                 │
         │                           │                             │◄── ContainerStatus[] ───────────│
         │                           │                             │    [cid1: Running, cid2: Exit]  │
         │                           │                             │                                 │
         │                           │                             ├─── Relist Differential Diff ────┤
         │                           │                             │    Old Cache: cid1 Waiting      │
         │                           │                             │    New State: cid1 Running      │
         │                           │                             │    ==> Event: ContainerStarted  │
         │                           │                             │                                 │
         │                           │                             │    Old Cache: cid2 Running      │
         │                           │                             │    New State: cid2 Terminated   │
         │                           │                             │    ==> Event: ContainerDied     │
         │                           │                             │                                 │
         │◄── PLEGEvent (Started) ───┼─────────────────────────────┤                                 │
         │◄── PLEGEvent (Died) ──────┼─────────────────────────────┤                                 │
         │                           │                             │                                 │
         │                           │                             ├─── Commit New State to Cache ───┤
         │                           │                             │    last_relist_timestamp = Now  │
         │                           │                             │                                 │
         │                   [Watchdog Check]                      │                                 │
         │                   Now - last_relist                     │                                 │
         │                   is < 3m0s?                            │                                 │
         │                   ──► HEALTHY                           │                                 │
         │                           │                             │                                 │
========================================================================================================================
```

---

### Blueprint 3: CRI / containerd / runc Process Hierarchy & Unified cgroups v2 Slice Tree

```
========================================================================================================================
                     CRI RUNTIME PROCESS HIERARCHY & UNIFIED CGROUPS V2 SLICE TREE
========================================================================================================================

  HOST OS PROCESS TREE (systemd PID 1)
  │
  ├── containerd (PID 842)
  │   │
  │   ├── containerd-shim-v2 (PID 1420, Sandbox: pod-alpha)
  │   │   ├── pause (PID 1435)  ──► [CLONE_NEWNET, CLONE_NEWIPC, CLONE_NEWUTS]
  │   │   ├── web   (PID 1502)  ──► joins netns/ipcns from pause; unique [CLONE_NEWPID, CLONE_NEWNS]
  │   │   └── proxy (PID 1540)  ──► joins netns/ipcns from pause; unique [CLONE_NEWPID, CLONE_NEWNS]
  │   │
  │   └── containerd-shim-v2 (PID 1601, Sandbox: pod-beta)
  │       └── ...
  │
  ▼
  LINUX UNIFIED CGROUPS V2 HIERARCHY (/sys/fs/cgroup)
  │
  └── kubepods.slice/
      │
      ├── kubepods-guaranteed.slice/
      │   └── pod550e8400-e29b-41d4-a716-446655440000.slice/
      │       │
      │       ├── cri-containerd-pause.scope/ (PID 1435)
      │       │   ├── cpu.max    = "max 100000"
      │       │   └── memory.max = "33554432"  (32 MiB)
      │       │
      │       ├── cri-containerd-web.scope/   (PID 1502)
      │       │   ├── cpu.max        = "200000 100000" (2.0 Cores)
      │       │   ├── cpu.stat       = nr_periods 451, nr_throttled 0
      │       │   ├── memory.current = 421855232 (402 MiB)
      │       │   ├── memory.high    = 456130560 (435 MiB -> Reclaim Throttle)
      │       │   ├── memory.max     = 536870912 (512 MiB -> Hard OOM Kill)
      │       │   ├── memory.pressure= some avg10=0.00, full avg10=0.00
      │       │   └── /proc/1502/oom_score_adj = -997 (Guaranteed QoS)
      │       │
      │       └── cri-containerd-proxy.scope/ (PID 1540)
      │
      ├── kubepods-burstable.slice/
      │   └── /proc/.../oom_score_adj = [2, 999] (Dynamic calculation)
      │
      └── kubepods-besteffort.slice/
          └── /proc/.../oom_score_adj = 1000 (First to be OOM Killed)
========================================================================================================================
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

Below is the complete, self-contained, publication-grade implementation modeling the Kubelet node agent, PLEG relist mechanics, CRI gRPC client, unified cgroups v2 CFS bandwidth throttling, and Linux OOM killer scoring.

This code is written to `/Users/thaihai-swe/Desktop/my-prompt/CS_AND_SYSTEMS_ENGINEERING/PILLAR_11_CLOUD_NATIVE_KUBERNETES_AND_ORCHESTRATION/day_67_kubelet_pleg_container_runtime.cpp` and compiles cleanly under `clang++ -std=c++20 -O3 -pthread -Wall -Wextra`.

```cpp
// =====================================================================================================================
// DAY 67 COMPANION LAB: KUBELET INTERNALS, PLEG RELIST DYNAMICS, CRI & CGROUPS V2
// Modern C++20 Standalone Production-Grade Simulation Engine
//
// Key Subsystems Modeled:
//   1. Kubelet SyncLoop channel multiplexer (podConfig, plegCh, syncCh, housekeepingCh, probeCh)
//   2. Pod Lifecycle Event Generator (PLEG) relist loop, differential event detector, and watchdog
//   3. Mock CRI gRPC RuntimeService with configurable latency, D-state hang injection, and pod sandbox
//   4. Linux cgroups v2 subsystem: unified hierarchy, CFS bandwidth controller, memory.high/max, PSI
//   5. Kernel OOM Killer scorer (oom_score_adj calculation for Guaranteed, Burstable, BestEffort)
//
// Compile: clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_67_kubelet_pleg_container_runtime.cpp -o day_67_kubelet
// Run:     ./day_67_kubelet
// =====================================================================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <unordered_map>
#include <queue>
#include <memory>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <variant>
#include <optional>
#include <functional>
#include <algorithm>
#include <sstream>
#include <cassert>
#include <cmath>

namespace kubelet_sim {

using namespace std::chrono_literals;

// ---------------------------------------------------------------------------------------------------------------------
// 1. DOMAIN MODELS & ENUMERATIONS
// ---------------------------------------------------------------------------------------------------------------------

enum class QoSClass {
    Guaranteed,
    Burstable,
    BestEffort
};

inline std::string qosToString(QoSClass qos) {
    switch (qos) {
        case QoSClass::Guaranteed: return "Guaranteed";
        case QoSClass::Burstable:  return "Burstable";
        case QoSClass::BestEffort: return "BestEffort";
    }
    return "Unknown";
}

enum class ContainerState {
    Waiting,
    Running,
    Terminated,
    Unknown
};

inline std::string containerStateToString(ContainerState s) {
    switch (s) {
        case ContainerState::Waiting:    return "WAITING";
        case ContainerState::Running:    return "RUNNING";
        case ContainerState::Terminated: return "TERMINATED";
        case ContainerState::Unknown:    return "UNKNOWN";
    }
    return "UNKNOWN";
}

enum class PLEGEventType {
    ContainerStarted,
    ContainerDied,
    ContainerRemoved
};

inline std::string plegEventTypeToString(PLEGEventType t) {
    switch (t) {
        case PLEGEventType::ContainerStarted: return "ContainerStarted";
        case PLEGEventType::ContainerDied:    return "ContainerDied";
        case PLEGEventType::ContainerRemoved: return "ContainerRemoved";
    }
    return "Unknown";
}

struct PLEGEvent {
    std::string pod_id;
    std::string container_id;
    PLEGEventType event_type;
    std::chrono::system_clock::time_point timestamp;

    std::string toString() const {
        std::ostringstream oss;
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(timestamp.time_since_epoch()).count();
        oss << "[PLEG " << plegEventTypeToString(event_type) 
            << " | Pod: " << pod_id << " | Ctr: " << container_id << " | t=" << (ms % 100000) << "ms]";
        return oss.str();
    }
};

struct ContainerSpec {
    std::string name;
    std::string image;
    double cpu_limit_cores{0.0};       // 0.0 means uncapped
    double cpu_request_cores{0.0};
    uint64_t memory_limit_bytes{0};    // 0 means uncapped
    uint64_t memory_request_bytes{0};
};

struct PodSpec {
    std::string uid;
    std::string name;
    std::string namespace_name;
    QoSClass qos_class{QoSClass::BestEffort};
    std::vector<ContainerSpec> containers;

    static QoSClass computeQoS(const std::vector<ContainerSpec>& ctrs) {
        bool all_have_limits = true;
        bool all_limits_equal_requests = true;
        bool any_requests_or_limits = false;

        for (const auto& c : ctrs) {
            bool has_cpu_limit = (c.cpu_limit_cores > 0.0);
            bool has_mem_limit = (c.memory_limit_bytes > 0);
            bool has_cpu_req   = (c.cpu_request_cores > 0.0);
            bool has_mem_req   = (c.memory_request_bytes > 0);

            if (has_cpu_limit || has_mem_limit || has_cpu_req || has_mem_req) {
                any_requests_or_limits = true;
            }

            if (!has_cpu_limit || !has_mem_limit) {
                all_have_limits = false;
            }

            // In K8s, if limit is set without request, request defaults to limit
            double effective_cpu_req = has_cpu_req ? c.cpu_request_cores : c.cpu_limit_cores;
            uint64_t effective_mem_req = has_mem_req ? c.memory_request_bytes : c.memory_limit_bytes;

            if (std::abs(c.cpu_limit_cores - effective_cpu_req) > 1e-6) {
                all_limits_equal_requests = false;
            }
            if (c.memory_limit_bytes != effective_mem_req) {
                all_limits_equal_requests = false;
            }
        }

        if (!any_requests_or_limits) {
            return QoSClass::BestEffort;
        }
        if (all_have_limits && all_limits_equal_requests) {
            return QoSClass::Guaranteed;
        }
        return QoSClass::Burstable;
    }
};

struct ContainerRuntimeStatus {
    std::string id;
    std::string name;
    std::string pod_id;
    ContainerState state{ContainerState::Waiting};
    int exit_code{0};
    std::string exit_reason;
    std::chrono::steady_clock::time_point started_at;
    std::chrono::steady_clock::time_point finished_at;
};

// ---------------------------------------------------------------------------------------------------------------------
// 2. CGROUPS V2 SUBSYSTEM & CFS BANDWIDTH CONTROLLER SIMULATION
// ---------------------------------------------------------------------------------------------------------------------

struct PressureStallInfo {
    double some_pct{0.0};  // percentage of window where at least one thread stalled
    double full_pct{0.0};  // percentage of window where ALL threads stalled
    uint64_t total_stall_us{0};
};

struct CgroupV2Stats {
    uint64_t cpu_usage_us{0};
    uint64_t nr_periods{0};
    uint64_t nr_throttled{0};
    uint64_t throttled_time_us{0};

    uint64_t memory_current_bytes{0};
    uint64_t memory_anon_bytes{0};
    uint64_t memory_file_bytes{0};
    uint64_t memory_high_breaches{0};
    uint64_t oom_kill_events{0};

    PressureStallInfo cpu_psi;
    PressureStallInfo mem_psi;
    PressureStallInfo io_psi;
};

class CgroupV2Slice {
private:
    std::string cgroup_path_;
    int64_t cpu_quota_us_{-1};     // -1 corresponds to "max" in cgroups v2 cpu.max
    uint64_t cpu_period_us_{100000}; // Default 100ms CFS period
    uint64_t memory_high_{0};      // 0 means no throttle threshold
    uint64_t memory_max_{0};       // 0 means no hard limit
    int32_t oom_score_adj_{0};     // [-1000, 1000]

    mutable std::mutex mutex_;
    CgroupV2Stats stats_;

public:
    CgroupV2Slice(std::string path, double cpu_limit_cores, uint64_t period_us, 
                  uint64_t mem_high, uint64_t mem_max, int32_t oom_adj)
        : cgroup_path_(std::move(path)),
          cpu_period_us_(period_us),
          memory_high_(mem_high),
          memory_max_(mem_max),
          oom_score_adj_(oom_adj) 
    {
        if (cpu_limit_cores > 0.0) {
            cpu_quota_us_ = static_cast<int64_t>(std::floor(cpu_limit_cores * static_cast<double>(cpu_period_us_)));
        } else {
            cpu_quota_us_ = -1; // "max"
        }
    }

    std::string path() const { return cgroup_path_; }
    int32_t oomScoreAdj() const { return oom_score_adj_; }
    uint64_t memoryMax() const { return memory_max_; }
    uint64_t memoryHigh() const { return memory_high_; }

    // Simulates process thread CPU burst execution within a CFS period
    bool executeBurst(uint64_t thread_count, uint64_t thread_compute_us, uint64_t& throttled_duration_us) {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.nr_periods++;
        uint64_t aggregate_work_us = thread_count * thread_compute_us;

        if (cpu_quota_us_ < 0) {
            // Uncapped CPU (quota = max)
            stats_.cpu_usage_us += aggregate_work_us;
            throttled_duration_us = 0;
            return true;
        }

        uint64_t allowed_this_slice = static_cast<uint64_t>(cpu_quota_us_);
        if (aggregate_work_us <= allowed_this_slice) {
            stats_.cpu_usage_us += aggregate_work_us;
            throttled_duration_us = 0;
            return true;
        }

        // CFS Throttling triggered!
        stats_.cpu_usage_us += allowed_this_slice;
        uint64_t excess_work_us = aggregate_work_us - allowed_this_slice;
        stats_.nr_throttled++;
        stats_.throttled_time_us += excess_work_us;
        throttled_duration_us = excess_work_us;

        // Approximate PSI some/full stall
        stats_.cpu_psi.some_pct = std::min(100.0, (static_cast<double>(excess_work_us) / static_cast<double>(cpu_period_us_)) * 100.0);
        stats_.cpu_psi.total_stall_us += excess_work_us;
        if (thread_count > 1 && excess_work_us > allowed_this_slice) {
            stats_.cpu_psi.full_pct = std::min(100.0, stats_.cpu_psi.some_pct * 0.7);
        }

        return false; // throttled
    }

    // Allocate memory; returns false if memory.max breached (OOM Condition)
    enum class MemoryAllocResult {
        SuccessNormal,
        HighThrottled,
        MaxOOMKill
    };

    MemoryAllocResult allocateMemory(uint64_t anon_bytes, uint64_t file_bytes, uint64_t& reclaim_delay_us) {
        std::lock_guard<std::mutex> lock(mutex_);
        reclaim_delay_us = 0;
        uint64_t requested_total = stats_.memory_current_bytes + anon_bytes + file_bytes;

        // Check memory.max hard limit
        if (memory_max_ > 0 && requested_total > memory_max_) {
            stats_.oom_kill_events++;
            stats_.mem_psi.full_pct = 100.0;
            return MemoryAllocResult::MaxOOMKill;
        }

        stats_.memory_anon_bytes += anon_bytes;
        stats_.memory_file_bytes += file_bytes;
        stats_.memory_current_bytes = stats_.memory_anon_bytes + stats_.memory_file_bytes;

        // Check memory.high reclaim throttling threshold
        if (memory_high_ > 0 && stats_.memory_current_bytes > memory_high_) {
            stats_.memory_high_breaches++;
            // Calculate proportional delay penalty: synthetic kernel direct reclaim delay
            uint64_t excess = stats_.memory_current_bytes - memory_high_;
            double ratio = static_cast<double>(excess) / static_cast<double>(memory_high_);
            reclaim_delay_us = static_cast<uint64_t>(ratio * 10000.0); // up to 10ms delay
            stats_.mem_psi.some_pct = std::min(100.0, ratio * 80.0);
            stats_.mem_psi.total_stall_us += reclaim_delay_us;
            return MemoryAllocResult::HighThrottled;
        }

        return MemoryAllocResult::SuccessNormal;
    }

    CgroupV2Stats getStats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return stats_;
    }

    void resetMemory() {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.memory_current_bytes = 0;
        stats_.memory_anon_bytes = 0;
        stats_.memory_file_bytes = 0;
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 3. OOM KILLER SCORING ENGINE
// ---------------------------------------------------------------------------------------------------------------------

class LinuxOOMScorer {
public:
    static int32_t computeOOMScoreAdj(QoSClass qos, uint64_t mem_request_bytes, uint64_t node_allocatable_bytes) {
        if (qos == QoSClass::Guaranteed) {
            // Guaranteed pods are protected against OOM (-997; -1000 is reserved for kubelet & init)
            return -997;
        }
        if (qos == QoSClass::BestEffort) {
            // BestEffort containers are the prime victims of OOM
            return 1000;
        }
        // Burstable: formula: 1000 - (1000 * request / nodeAllocatable)
        // Constrained between 2 and 999.
        if (node_allocatable_bytes == 0) return 999;
        double ratio = static_cast<double>(mem_request_bytes) / static_cast<double>(node_allocatable_bytes);
        int64_t score = 1000 - static_cast<int64_t>(std::floor(1000.0 * ratio));
        if (score > 999) score = 999;
        if (score < 2) score = 2;
        return static_cast<int32_t>(score);
    }

    // Evaluates badness score for a container:
    // badness = (memory_current / total_memory) * 1000 + oom_score_adj
    static int64_t computeBadness(uint64_t memory_current_bytes, uint64_t total_memory_bytes, int32_t oom_score_adj) {
        if (oom_score_adj == -1000) {
            return -1; // Unkillable
        }
        if (total_memory_bytes == 0) return 0;
        double usage_points = (static_cast<double>(memory_current_bytes) / static_cast<double>(total_memory_bytes)) * 1000.0;
        int64_t badness = static_cast<int64_t>(usage_points) + oom_score_adj;
        return std::max<int64_t>(0, badness);
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 4. MOCK CONTAINER RUNTIME INTERFACE (CRI) gRPC ENGINE
// ---------------------------------------------------------------------------------------------------------------------

class MockRuntimeService {
public:
    struct PodSandbox {
        std::string id;
        std::string name;
        std::string namespace_name;
        std::string netns_path;
        bool ready{true};
    };

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, PodSandbox> sandboxes_;
    std::unordered_map<std::string, ContainerRuntimeStatus> containers_;
    std::unordered_map<std::string, std::shared_ptr<CgroupV2Slice>> cgroups_;

    // Latency and fault injection dials
    std::atomic<uint64_t> rpc_delay_ms_{0};
    std::atomic<bool> inject_d_state_hang_{false};
    mutable std::atomic<uint64_t> rpc_call_counter_{0};

public:
    MockRuntimeService() = default;

    void setRpcDelay(uint64_t ms) { rpc_delay_ms_.store(ms); }
    void setDStateHang(bool hang) { inject_d_state_hang_.store(hang); }
    uint64_t getRpcCount() const { return rpc_call_counter_.load(); }

    void simulateRpcOverhead() const {
        rpc_call_counter_++;
        if (inject_d_state_hang_.load()) {
            // Emulate an uninterruptible sleep (D-state) during a disk I/O stall
            std::this_thread::sleep_for(3000ms);
        } else if (rpc_delay_ms_.load() > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(rpc_delay_ms_.load()));
        }
    }

    std::string runPodSandbox(const std::string& name, const std::string& ns) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        std::string sandbox_id = "sbx-" + name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 100000);
        PodSandbox sbx{sandbox_id, name, ns, "/var/run/netns/" + sandbox_id, true};
        sandboxes_[sandbox_id] = sbx;
        return sandbox_id;
    }

    void stopPodSandbox(const std::string& sandbox_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = sandboxes_.find(sandbox_id);
        if (it != sandboxes_.end()) {
            it->second.ready = false;
        }
    }

    void removePodSandbox(const std::string& sandbox_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        sandboxes_.erase(sandbox_id);
    }

    std::string createContainer(const std::string& pod_id, const ContainerSpec& spec, 
                                std::shared_ptr<CgroupV2Slice> cgroup) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        std::string ctr_id = "ctr-" + spec.name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 100000);
        ContainerRuntimeStatus status;
        status.id = ctr_id;
        status.name = spec.name;
        status.pod_id = pod_id;
        status.state = ContainerState::Waiting;
        status.exit_code = 0;

        containers_[ctr_id] = status;
        cgroups_[ctr_id] = cgroup;
        return ctr_id;
    }

    bool startContainer(const std::string& ctr_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = containers_.find(ctr_id);
        if (it == containers_.end()) return false;
        it->second.state = ContainerState::Running;
        it->second.started_at = std::chrono::steady_clock::now();
        return true;
    }

    bool stopContainer(const std::string& ctr_id, int exit_code, const std::string& reason) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = containers_.find(ctr_id);
        if (it == containers_.end()) return false;
        it->second.state = ContainerState::Terminated;
        it->second.exit_code = exit_code;
        it->second.exit_reason = reason;
        it->second.finished_at = std::chrono::steady_clock::now();
        return true;
    }

    bool removeContainer(const std::string& ctr_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        cgroups_.erase(ctr_id);
        return containers_.erase(ctr_id) > 0;
    }

    std::vector<ContainerRuntimeStatus> listContainers() const {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<ContainerRuntimeStatus> list;
        list.reserve(containers_.size());
        for (const auto& [_, status] : containers_) {
            list.push_back(status);
        }
        return list;
    }

    std::optional<ContainerRuntimeStatus> containerStatus(const std::string& ctr_id) const {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = containers_.find(ctr_id);
        if (it != containers_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    std::shared_ptr<CgroupV2Slice> getCgroup(const std::string& ctr_id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cgroups_.find(ctr_id);
        if (it != cgroups_.end()) return it->second;
        return nullptr;
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 5. THREAD-SAFE CONCURRENT CHANNEL & MULTIPLEXER
// ---------------------------------------------------------------------------------------------------------------------

template <typename T>
class Channel {
private:
    std::queue<T> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    bool closed_{false};

public:
    void send(T value) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_) return;
            queue_.push(std::move(value));
        }
        cv_.notify_one();
    }

    bool receive(T& out_value, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!cv_.wait_for(lock, timeout, [this]() { return !queue_.empty() || closed_; })) {
            return false; // Timed out
        }
        if (queue_.empty()) return false;
        out_value = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    bool tryReceive(T& out_value) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) return false;
        out_value = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        cv_.notify_all();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 6. POD LIFECYCLE EVENT GENERATOR (PLEG) ENGINE
// ---------------------------------------------------------------------------------------------------------------------

class PodLifecycleEventGenerator {
public:
    using EventChannel = Channel<PLEGEvent>;

    struct Config {
        std::chrono::milliseconds relist_period{100ms}; // Normally 1000ms in production kubelet
        std::chrono::milliseconds healthy_threshold{1500ms}; // Normally 3 minutes in production
    };

private:
    Config config_;
    std::shared_ptr<MockRuntimeService> runtime_;
    std::shared_ptr<EventChannel> event_channel_;

    std::atomic<bool> running_{false};
    std::thread relist_thread_;

    // Internal cache of previous container states: map<pod_id, map<ctr_id, ContainerState>>
    std::unordered_map<std::string, std::unordered_map<std::string, ContainerState>> old_containers_cache_;
    std::mutex cache_mutex_;

    // PLEG Health Monitoring
    std::atomic<int64_t> last_relist_timestamp_ms_{0};
    std::atomic<uint64_t> relist_count_{0};
    std::atomic<uint64_t> max_relist_duration_ms_{0};
    std::atomic<bool> is_healthy_{true};

public:
    PodLifecycleEventGenerator(Config cfg, std::shared_ptr<MockRuntimeService> runtime, 
                               std::shared_ptr<EventChannel> ev_ch)
        : config_(cfg), runtime_(runtime), event_channel_(ev_ch) {}

    ~PodLifecycleEventGenerator() {
        stop();
    }

    void start() {
        if (running_.exchange(true)) return;
        auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        last_relist_timestamp_ms_.store(now_ms);

        relist_thread_ = std::thread([this]() {
            while (running_.load()) {
                auto start_time = std::chrono::steady_clock::now();
                relist();
                auto end_time = std::chrono::steady_clock::now();

                auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
                if (static_cast<uint64_t>(duration_ms) > max_relist_duration_ms_.load()) {
                    max_relist_duration_ms_.store(duration_ms);
                }

                auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time.time_since_epoch()).count();
                last_relist_timestamp_ms_.store(now_ms);
                relist_count_++;

                // Health check validation
                if (duration_ms > config_.healthy_threshold.count()) {
                    is_healthy_.store(false);
                } else {
                    is_healthy_.store(true);
                }

                std::this_thread::sleep_for(config_.relist_period);
            }
        });
    }

    void stop() {
        if (!running_.exchange(false)) return;
        if (relist_thread_.joinable()) {
            relist_thread_.join();
        }
    }

    // Core PLEG Relist Algorithm:
    // 1. Inquire container runtime for all containers across all pods.
    // 2. Partition containers by pod UID.
    // 3. Compute delta between current runtime state and old_containers_cache.
    // 4. Emit differential events: ContainerStarted, ContainerDied, ContainerRemoved.
    // 5. Commit new state to old_containers_cache.
    void relist() {
        std::vector<ContainerRuntimeStatus> runtime_containers = runtime_->listContainers();

        // Group current containers by pod
        std::unordered_map<std::string, std::unordered_map<std::string, ContainerState>> current_state;
        for (const auto& c : runtime_containers) {
            current_state[c.pod_id][c.id] = c.state;
        }

        std::lock_guard<std::mutex> lock(cache_mutex_);
        auto now_sys = std::chrono::system_clock::now();

        // Detect started & died containers
        for (const auto& [pod_id, ctr_map] : current_state) {
            auto old_it = old_containers_cache_.find(pod_id);
            if (old_it == old_containers_cache_.end()) {
                // Completely new pod or newly seen containers
                for (const auto& [ctr_id, state] : ctr_map) {
                    if (state == ContainerState::Running) {
                        event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerStarted, now_sys});
                    } else if (state == ContainerState::Terminated) {
                        event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerDied, now_sys});
                    }
                }
            } else {
                // Existing pod: examine container diffs
                const auto& old_ctr_map = old_it->second;
                for (const auto& [ctr_id, new_state] : ctr_map) {
                    auto old_ctr_it = old_ctr_map.find(ctr_id);
                    if (old_ctr_it == old_ctr_map.end()) {
                        // New container in existing pod
                        if (new_state == ContainerState::Running) {
                            event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerStarted, now_sys});
                        } else if (new_state == ContainerState::Terminated) {
                            event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerDied, now_sys});
                        }
                    } else {
                        ContainerState old_state = old_ctr_it->second;
                        if (old_state != new_state) {
                            if (new_state == ContainerState::Running) {
                                event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerStarted, now_sys});
                            } else if (new_state == ContainerState::Terminated) {
                                event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerDied, now_sys});
                            }
                        }
                    }
                }
            }
        }

        // Detect removed containers (present in old cache, absent from current)
        for (const auto& [pod_id, old_ctr_map] : old_containers_cache_) {
            auto curr_pod_it = current_state.find(pod_id);
            for (const auto& [old_ctr_id, _] : old_ctr_map) {
                if (curr_pod_it == current_state.end() || curr_pod_it->second.find(old_ctr_id) == curr_pod_it->second.end()) {
                    event_channel_->send(PLEGEvent{pod_id, old_ctr_id, PLEGEventType::ContainerRemoved, now_sys});
                }
            }
        }

        // Update internal cache
        old_containers_cache_ = std::move(current_state);
    }

    bool checkHealth(std::string& out_reason) const {
        auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        int64_t elapsed_since_last_relist = now_ms - last_relist_timestamp_ms_.load();

        if (elapsed_since_last_relist > config_.healthy_threshold.count() || !is_healthy_.load()) {
            std::ostringstream oss;
            oss << "PLEG is not healthy: relist took longer than threshold (" 
                << elapsed_since_last_relist << "ms > " << config_.healthy_threshold.count() << "ms)";
            out_reason = oss.str();
            return false;
        }
        out_reason = "PLEG is healthy";
        return true;
    }

    uint64_t getRelistCount() const { return relist_count_.load(); }
    uint64_t getMaxRelistDurationMs() const { return max_relist_duration_ms_.load(); }
};

// ---------------------------------------------------------------------------------------------------------------------
// 7. KUBELET SYNCLOOP & POD WORKERS MULTIPLEXER
// ---------------------------------------------------------------------------------------------------------------------

enum class PodUpdateType {
    Add,
    Update,
    Delete
};

struct PodUpdateMsg {
    PodUpdateType type;
    PodSpec spec;
};

struct ProbeResultMsg {
    std::string pod_id;
    std::string container_name;
    bool is_ready;
    bool is_alive;
};

class KubeletSyncLoop {
public:
    using PodConfigChan   = Channel<PodUpdateMsg>;
    using PLEGChan         = Channel<PLEGEvent>;
    using ProbeChan        = Channel<ProbeResultMsg>;

private:
    std::shared_ptr<MockRuntimeService> runtime_;
    std::shared_ptr<PodLifecycleEventGenerator> pleg_;

    // Multiplexed Ingress Channels
    std::shared_ptr<PodConfigChan> pod_config_ch_;
    std::shared_ptr<PLEGChan>      pleg_ch_;
    std::shared_ptr<ProbeChan>     probe_ch_;

    std::atomic<bool> running_{false};
    std::thread sync_loop_thread_;
    std::thread sync_ticker_thread_;
    std::thread housekeeping_ticker_thread_;
    std::thread node_status_thread_;

    // Ticker channels modeled internally
    Channel<bool> sync_ticker_ch_;
    Channel<bool> housekeeping_ticker_ch_;

    // Node state and pod inventory
    mutable std::mutex state_mutex_;
    std::unordered_map<std::string, PodSpec> pods_;
    std::unordered_map<std::string, std::string> pod_sandboxes_;
    std::unordered_map<std::string, std::vector<std::string>> pod_containers_;
    std::atomic<bool> node_ready_{true};

    // Metrics
    std::atomic<uint64_t> sync_loop_iterations_{0};
    std::atomic<uint64_t> pod_worker_dispatches_{0};
    std::atomic<uint64_t> housekeeping_runs_{0};

    const uint64_t node_allocatable_memory_bytes_{16ULL * 1024ULL * 1024ULL * 1024ULL}; // 16 GiB

public:
    KubeletSyncLoop(std::shared_ptr<MockRuntimeService> runtime,
                    std::shared_ptr<PodLifecycleEventGenerator> pleg,
                    std::shared_ptr<PodConfigChan> config_ch,
                    std::shared_ptr<PLEGChan> pleg_ch,
                    std::shared_ptr<ProbeChan> probe_ch)
        : runtime_(runtime), pleg_(pleg),
          pod_config_ch_(config_ch), pleg_ch_(pleg_ch), probe_ch_(probe_ch) {}

    ~KubeletSyncLoop() {
        stop();
    }

    void start() {
        if (running_.exchange(true)) return;

        // Sync Ticker Thread (fires periodic full sync signal every 200ms)
        sync_ticker_thread_ = std::thread([this]() {
            while (running_.load()) {
                std::this_thread::sleep_for(200ms);
                sync_ticker_ch_.send(true);
            }
        });

        // Housekeeping Ticker Thread (fires cleanup tick every 500ms)
        housekeeping_ticker_thread_ = std::thread([this]() {
            while (running_.load()) {
                std::this_thread::sleep_for(500ms);
                housekeeping_ticker_ch_.send(true);
            }
        });

        // Dedicated Node Status Manager Thread (decoupled from syncLoop gRPC calls)
        node_status_thread_ = std::thread([this]() {
            while (running_.load()) {
                std::this_thread::sleep_for(40ms);
                std::string reason;
                if (!pleg_->checkHealth(reason)) {
                    if (node_ready_.exchange(false)) {
                        std::cerr << ">>> [KUBELET ALERT] " << reason << " -> Transitioning Node to NotReady!\n";
                    }
                } else {
                    if (!node_ready_.exchange(true)) {
                        std::cout << ">>> [KUBELET RECOVERY] PLEG recovered -> Transitioning Node to Ready.\n";
                    }
                }
            }
        });

        // Main syncLoop Multiplexing Thread
        sync_loop_thread_ = std::thread([this]() {
            runSyncLoop();
        });
    }

    void stop() {
        if (!running_.exchange(false)) return;
        sync_ticker_ch_.close();
        housekeeping_ticker_ch_.close();

        if (sync_ticker_thread_.joinable()) sync_ticker_thread_.join();
        if (housekeeping_ticker_thread_.joinable()) housekeeping_ticker_thread_.join();
        if (node_status_thread_.joinable()) node_status_thread_.join();
        if (sync_loop_thread_.joinable()) sync_loop_thread_.join();
    }

    // Multiplexer implementing the Go-style select loop
    void runSyncLoop() {
        while (running_.load()) {
            sync_loop_iterations_++;

            // Multiplex channels in order of priority or non-blocking polling
            bool handled_work = false;

            // Channel A: Pod Config Updates (API Server mutations)
            PodUpdateMsg cfg_msg;
            if (pod_config_ch_->tryReceive(cfg_msg)) {
                handlePodUpdate(cfg_msg);
                handled_work = true;
            }

            // Channel B: PLEG Differential Events
            PLEGEvent pleg_msg;
            if (pleg_ch_->tryReceive(pleg_msg)) {
                handlePLEGEvent(pleg_msg);
                handled_work = true;
            }

            // Channel C: Periodic Sync Ticker
            bool sync_tick;
            if (sync_ticker_ch_->tryReceive(sync_tick)) {
                handleSyncTicker();
                handled_work = true;
            }

            // Channel D: Probe Results
            ProbeResultMsg probe_msg;
            if (probe_ch_->tryReceive(probe_msg)) {
                handleProbeResult(probe_msg);
                handled_work = true;
            }

            // Channel E: Housekeeping Ticker
            bool hk_tick;
            if (housekeeping_ticker_ch_->tryReceive(hk_tick)) {
                handleHousekeeping();
                handled_work = true;
            }

            // Prevent busy spinning when all channels are empty
            if (!handled_work) {
                std::this_thread::sleep_for(10ms);
            }
        }
    }

private:
    void handlePodUpdate(const PodUpdateMsg& msg) {
        pod_worker_dispatches_++;
        std::lock_guard<std::mutex> lock(state_mutex_);

        switch (msg.type) {
            case PodUpdateType::Add:
            case PodUpdateType::Update: {
                pods_[msg.spec.uid] = msg.spec;
                syncPodWorker(msg.spec);
                break;
            }
            case PodUpdateType::Delete: {
                killPodWorker(msg.spec.uid);
                pods_.erase(msg.spec.uid);
                break;
            }
        }
    }

    void handlePLEGEvent(const PLEGEvent& ev) {
        pod_worker_dispatches_++;
        std::lock_guard<std::mutex> lock(state_mutex_);
        auto it = pods_.find(ev.pod_id);
        if (it != pods_.end()) {
            // Re-sync pod to reconcile state after container death or start
            syncPodWorker(it->second);
        }
    }

    void handleSyncTicker() {
        std::lock_guard<std::mutex> lock(state_mutex_);
        for (const auto& [_, spec] : pods_) {
            syncPodWorker(spec);
        }
    }

    void handleProbeResult(const ProbeResultMsg& res) {
        std::lock_guard<std::mutex> lock(state_mutex_);
        if (!res.is_alive) {
            std::cout << "[SyncLoop] Liveness probe failed for pod " << res.pod_id 
                      << " container " << res.container_name << " -> Restarting container!\n";
            // Restart container logic
        }
    }

    void handleHousekeeping() {
        housekeeping_runs_++;
        // Prune dangling shims or unreferenced cgroups
    }

    // The pod worker synchronization routine: translates desired PodSpec into CRI invocations
    void syncPodWorker(const PodSpec& spec) {
        // Step 1: Ensure Pod Sandbox exists
        auto sbx_it = pod_sandboxes_.find(spec.uid);
        if (sbx_it == pod_sandboxes_.end()) {
            std::string sbx_id = runtime_->runPodSandbox(spec.name, spec.namespace_name);
            pod_sandboxes_[spec.uid] = sbx_id;
        }

        // Step 2: Compute oom_score_adj based on QoS
        uint64_t total_mem_req = 0;
        for (const auto& c : spec.containers) {
            total_mem_req += c.memory_request_bytes;
        }
        int32_t oom_adj = LinuxOOMScorer::computeOOMScoreAdj(spec.qos_class, total_mem_req, node_allocatable_memory_bytes_);

        // Step 3: Reconcile Containers
        auto& active_ctrs = pod_containers_[spec.uid];
        for (const auto& ctr_spec : spec.containers) {
            // Check if container already exists
            bool found = false;
            for (const auto& cid : active_ctrs) {
                auto st = runtime_->containerStatus(cid);
                if (st && st->name == ctr_spec.name && st->state == ContainerState::Running) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                // Configure cgroups v2 slice
                std::string cgroup_slice = "/sys/fs/cgroup/kubepods.slice/kubepods-" + 
                                           qosToString(spec.qos_class) + ".slice/pod" + spec.uid + "/" + ctr_spec.name;
                
                uint64_t mem_high = (ctr_spec.memory_limit_bytes > 0) ? static_cast<uint64_t>(ctr_spec.memory_limit_bytes * 0.85) : 0;
                auto cgroup = std::make_shared<CgroupV2Slice>(
                    cgroup_slice, ctr_spec.cpu_limit_cores, 100000, mem_high, ctr_spec.memory_limit_bytes, oom_adj);

                std::string cid = runtime_->createContainer(spec.uid, ctr_spec, cgroup);
                runtime_->startContainer(cid);
                active_ctrs.push_back(cid);
            }
        }
    }

    void killPodWorker(const std::string& pod_uid) {
        auto ctr_it = pod_containers_.find(pod_uid);
        if (ctr_it != pod_containers_.end()) {
            for (const auto& cid : ctr_it->second) {
                runtime_->stopContainer(cid, 0, "PodDeleted");
                runtime_->removeContainer(cid);
            }
            pod_containers_.erase(ctr_it);
        }

        auto sbx_it = pod_sandboxes_.find(pod_uid);
        if (sbx_it != pod_sandboxes_.end()) {
            runtime_->stopPodSandbox(sbx_it->second);
            runtime_->removePodSandbox(sbx_it->second);
            pod_sandboxes_.erase(sbx_it);
        }
    }

public:
    bool isNodeReady() const { return node_ready_.load(); }
    uint64_t getSyncLoopIterations() const { return sync_loop_iterations_.load(); }
    uint64_t getPodWorkerDispatches() const { return pod_worker_dispatches_.load(); }
};

} // namespace kubelet_sim

// =====================================================================================================================
// 8. VERIFICATION HARNESS & HANDS-ON CRUCIBLE SCENARIOS
// =====================================================================================================================

using namespace kubelet_sim;

void printBanner(const std::string& title) {
    std::cout << "\n====================================================================================================\n"
              << " " << title << "\n"
              << "====================================================================================================\n";
}

int main() {
    printBanner("KUBELET INTERNALS, PLEG DYNAMICS & CGROUPS V2 LAB INITIALIZATION");

    auto runtime = std::make_shared<MockRuntimeService>();
    auto pleg_ch = std::make_shared<Channel<PLEGEvent>>();
    auto pod_config_ch = std::make_shared<Channel<PodUpdateMsg>>();
    auto probe_ch = std::make_shared<Channel<ProbeResultMsg>>();

    PodLifecycleEventGenerator::Config pleg_cfg;
    pleg_cfg.relist_period = 50ms;
    pleg_cfg.healthy_threshold = 400ms;

    auto pleg = std::make_shared<PodLifecycleEventGenerator>(pleg_cfg, runtime, pleg_ch);
    auto sync_loop = std::make_shared<KubeletSyncLoop>(runtime, pleg, pod_config_ch, pleg_ch, probe_ch);

    pleg->start();
    sync_loop->start();

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 1: POD ADMISSION & PLEG DIFFERENTIAL EVENT GENERATION
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 1: POD ADMISSION & PLEG DIFFERENTIAL EVENT EMISSION");

    PodSpec pod1;
    pod1.uid = "pod-alpha-001";
    pod1.name = "payment-gateway";
    pod1.namespace_name = "prod";
    pod1.containers = {
        {"web", "registry.internal/payment:v2", 1.0, 1.0, 512ULL * 1024ULL * 1024ULL, 512ULL * 1024ULL * 1024ULL},
        {"sidecar-proxy", "registry.internal/envoy:v1.28", 0.5, 0.5, 256ULL * 1024ULL * 1024ULL, 256ULL * 1024ULL * 1024ULL}
    };
    pod1.qos_class = PodSpec::computeQoS(pod1.containers);

    std::cout << "[Admission] Submitting Pod: " << pod1.name << " (UID: " << pod1.uid 
              << ") | QoS: " << qosToString(pod1.qos_class) << "\n";
    pod_config_ch->send(PodUpdateMsg{PodUpdateType::Add, pod1});

    // Allow sync loop and PLEG to process
    std::this_thread::sleep_for(150ms);

    auto containers = runtime->listContainers();
    std::cout << "[Runtime Verification] Total Active Containers in CRI: " << containers.size() << "\n";
    for (const auto& c : containers) {
        std::cout << "  -> Container ID: " << c.id << " | Name: " << std::setw(15) << std::left << c.name 
                  << " | State: " << containerStateToString(c.state) << "\n";
    }
    assert(containers.size() == 2);
    assert(sync_loop->isNodeReady() == true);
    std::cout << "[PASS] Scenario 1 completed: Pod admitted, containers scheduled, PLEG relisted differential states.\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 2: CFS BANDWIDTH CONTROLLER QUOTA THROTTLING & PSI CALCULATION
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 2: CGROUPS V2 CFS BANDWIDTH QUOTA THROTTLING SIMULATION");

    std::string web_cid;
    for (const auto& c : containers) {
        if (c.name == "web") {
            web_cid = c.id;
            break;
        }
    }
    assert(!web_cid.empty());
    auto web_cgroup = runtime->getCgroup(web_cid);
    assert(web_cgroup != nullptr);

    std::cout << "[CFS Config] Slice: " << web_cgroup->path() << "\n"
              << "  -> Allocated: 1.0 Core (Quota: 100,000 us per 100,000 us CFS period)\n";

    // Test A: Normal burst within quota (4 threads running 20ms each = 80ms total <= 100ms quota)
    uint64_t throttled_us = 0;
    bool allowed = web_cgroup->executeBurst(4, 20000, throttled_us);
    std::cout << "[Workload A] 4 threads x 20ms = 80ms compute. Throttled: " 
              << (allowed ? "NO" : "YES") << " (Throttled Time: " << throttled_us << "us)\n";
    assert(allowed == true);

    // Test B: Spiky burst exceeding quota (8 threads running 25ms each = 200ms total > 100ms quota)
    allowed = web_cgroup->executeBurst(8, 25000, throttled_us);
    std::cout << "[Workload B] 8 threads x 25ms = 200ms compute. Throttled: " 
              << (allowed ? "NO" : "YES") << " (Throttled Time: " << throttled_us << "us)\n";
    assert(allowed == false);
    assert(throttled_us == 100000);

    auto stats = web_cgroup->getStats();
    std::cout << "[CFS Stats] Periods: " << stats.nr_periods << " | Throttled Periods: " << stats.nr_throttled 
              << " | Total Throttled Time: " << stats.throttled_time_us << "us\n"
              << "  -> CPU PSI Some Pressure: " << std::fixed << std::setprecision(1) << stats.cpu_psi.some_pct << "%\n";
    assert(stats.nr_throttled > 0);
    std::cout << "[PASS] Scenario 2 completed: Verified CFS multi-thread saturation and cgroups v2 throttling detection.\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 3: CGROUPS V2 MEMORY.HIGH RECLAIM & MEMORY.MAX OOM KILL
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 3: MEMORY.HIGH THROTTLE & MEMORY.MAX KERNEL OOM KILLER");

    uint64_t mem_limit = web_cgroup->memoryMax();
    uint64_t mem_high  = web_cgroup->memoryHigh();
    std::cout << "[Memory Bounds] memory.high: " << (mem_high / (1024 * 1024)) << " MiB | memory.max: " 
              << (mem_limit / (1024 * 1024)) << " MiB\n";

    // Step A: Normal memory allocation (300 MiB <= 435 MiB high)
    uint64_t delay_us = 0;
    auto res = web_cgroup->allocateMemory(300ULL * 1024ULL * 1024ULL, 0, delay_us);
    std::cout << "[Alloc A] 300 MiB -> Result: Normal (Reclaim delay: " << delay_us << "us)\n";
    assert(res == CgroupV2Slice::MemoryAllocResult::SuccessNormal);

    // Step B: Breaching memory.high threshold (additional 150 MiB -> 450 MiB > 435 MiB high)
    res = web_cgroup->allocateMemory(150ULL * 1024ULL * 1024ULL, 0, delay_us);
    std::cout << "[Alloc B] +150 MiB (Total: 450 MiB) -> Result: High Throttled! (Reclaim delay: " 
              << delay_us << "us)\n";
    assert(res == CgroupV2Slice::MemoryAllocResult::HighThrottled);
    assert(delay_us > 0);

    // Step C: Breaching memory.max hard limit (additional 100 MiB -> 550 MiB > 512 MiB max)
    res = web_cgroup->allocateMemory(100ULL * 1024ULL * 1024ULL, 0, delay_us);
    std::cout << "[Alloc C] +100 MiB (Total: 550 MiB) -> Result: MEMORY.MAX EXCEEDED! Triggering OOM Killer!\n";
    assert(res == CgroupV2Slice::MemoryAllocResult::MaxOOMKill);

    // Simulate OOM Killer invocation on the container
    int32_t oom_adj = web_cgroup->oomScoreAdj();
    int64_t badness = LinuxOOMScorer::computeBadness(550ULL * 1024ULL * 1024ULL, 16ULL * 1024ULL * 1024ULL * 1024ULL, oom_adj);
    std::cout << "[Kernel OOM Engine] Terminating PID with oom_score_adj=" << oom_adj 
              << " | Badness Score: " << badness << "\n";
    runtime->stopContainer(web_cid, 137, "OOMKilled");

    std::this_thread::sleep_for(150ms);
    auto dead_status = runtime->containerStatus(web_cid);
    assert(dead_status.has_value());
    assert(dead_status->state == ContainerState::Terminated);
    assert(dead_status->exit_code == 137);
    std::cout << "[PASS] Scenario 3 completed: Verified memory.high synthetic reclaim latency and OOM termination (Exit 137).\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 4: PLEG UNHEALTHY NODE FLAPPING UNDER RUNTIME D-STATE HANG
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 4: PLEG UNHEALTHY WATCHDOG TIMEOUT & NODE FLAPPING");

    std::cout << "[Chaos Injection] Simulating kernel D-state disk stall on CRI runtime socket (3000ms delay)...\n";
    runtime->setDStateHang(true);

    // Wait for PLEG relist thread to experience the hang and exceed its 400ms healthy threshold
    std::this_thread::sleep_for(600ms);

    std::string pleg_health_reason;
    bool pleg_healthy = pleg->checkHealth(pleg_health_reason);
    std::cout << "[PLEG Health Status] Healthy: " << (pleg_healthy ? "YES" : "NO") 
              << " | Diagnostics: " << pleg_health_reason << "\n";
    assert(!pleg_healthy);

    // The Kubelet syncLoop detects PLEG unhealthiness and flips NodeReady to false
    bool node_ready = sync_loop->isNodeReady();
    std::cout << "[Node Status Verification] NodeReady Condition: " << (node_ready ? "True" : "False") << "\n";
    assert(node_ready == false);

    std::cout << "[Chaos Recovery] Clearing CRI D-state hang and restoring normal runtime latency...\n";
    runtime->setDStateHang(false);
    std::this_thread::sleep_for(3000ms); // wait for in-flight D-state sleep to unwind and next clean relist

    pleg_healthy = pleg->checkHealth(pleg_health_reason);
    std::cout << "[Post-Recovery] PLEG Healthy: " << (pleg_healthy ? "YES" : "NO") 
              << " | NodeReady: " << (sync_loop->isNodeReady() ? "True" : "False") << "\n";
    assert(pleg_healthy == true);
    assert(sync_loop->isNodeReady() == true);
    std::cout << "[PASS] Scenario 4 completed: Verified PLEG watchdog trip on slow runtime and node condition flip.\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 5: MULTI-CHANNEL SYNCLOOP MULTIPLEXING CONCURRENCY STRESS
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 5: CONCURRENT SYNCLOOP CHANNEL MULTIPLEXING STRESS TEST");

    std::cout << "[Stress Test] Firing concurrent pod updates, probe signals, and deletions...\n";
    std::vector<std::thread> stress_threads;

    for (int i = 0; i < 5; ++i) {
        stress_threads.emplace_back([i, pod_config_ch, probe_ch]() {
            PodSpec sp;
            sp.uid = "pod-stress-" + std::to_string(i);
            sp.name = "worker-" + std::to_string(i);
            sp.namespace_name = "load-test";
            sp.containers = {{"worker", "busybox:latest", 0.2, 0.2, 64ULL * 1024ULL * 1024ULL, 64ULL * 1024ULL * 1024ULL}};
            sp.qos_class = QoSClass::Guaranteed;

            pod_config_ch->send(PodUpdateMsg{PodUpdateType::Add, sp});
            std::this_thread::sleep_for(10ms);
            probe_ch->send(ProbeResultMsg{sp.uid, "worker", true, true});
            std::this_thread::sleep_for(20ms);
            pod_config_ch->send(PodUpdateMsg{PodUpdateType::Delete, sp});
        });
    }

    for (auto& th : stress_threads) {
        th.join();
    }

    std::this_thread::sleep_for(200ms);

    std::cout << "\n[Telemetry Summary]\n"
              << "  -> SyncLoop Iterations Executed: " << sync_loop->getSyncLoopIterations() << "\n"
              << "  -> Pod Worker Dispatches:       " << sync_loop->getPodWorkerDispatches() << "\n"
              << "  -> PLEG Relists Completed:       " << pleg->getRelistCount() << "\n"
              << "  -> Max PLEG Relist Duration:     " << pleg->getMaxRelistDurationMs() << " ms\n"
              << "  -> Total CRI gRPC Calls:         " << runtime->getRpcCount() << "\n";

    sync_loop->stop();
    pleg->stop();

    printBanner("ALL 5 KUBELET / PLEG / CGROUPS V2 LAB SCENARIOS PASSED WITH ZERO FAULTS");
    return 0;
}
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

Production Kubernetes clusters at hyperscale routinely experience obscure node failures. Below are the five most critical failure modes encountered in production, along with kernel and architectural remediations.

---

### 5.1 PLEG Relist Timeout Under Kernel D-State Disk I/O Hangs

#### The Failure Mechanism
During `relist()`, the container runtime inspects every container by reading `/sys/fs/cgroup/...` metrics, opening `/var/log/pods/...` symlinks, or querying overlayfs mount points. If the underlying disk hardware stalls or a remote network filesystem (NFS, AWS EBS, Ceph RBD) hangs, the inspecting thread issues a kernel VFS syscall (`stat`, `open`, `read`) and enters **Uninterruptible Sleep (`TASK_UNINTERRUPTIBLE` / D-state)**.
Because D-state threads cannot be interrupted even by `SIGKILL`, the runtime's gRPC worker pool becomes saturated. Subsequent PLEG calls queue indefinitely behind the blocked threads. Once the 3-minute threshold is breached, PLEG transitions the node to `NotReady`, causing cluster-wide pod eviction storms.

#### Diagnostic Signature
```bash
# 1. Inspect Kubelet logs for PLEG unhealthiness
journalctl -u kubelet -e | grep -i "pleg is not healthy"
# Output: KubeletNotReady: PLEG is not healthy: pleg was last seen active 3m12s ago; threshold is 3m0s

# 2. Check for processes in D-state (Uninterruptible Sleep)
ps -eo state,pid,user,cmd | grep "^D"
# Output: D 14322 root runc --root /run/containerd/runc/k8s.io state ctr-1234

# 3. Inspect kernel stack trace of the stuck process
cat /proc/14322/stack
# Output:
# [<0>] call_rwsem_down_read_failed+0x14/0x30
# [<0>] sync_inodes_sb+0x8a/0x110
# [<0>] iterate_supers+0x7b/0xd0
# [<0>] ksys_sync+0x52/0xb0
```

#### Production Hardening & Mitigation
1. **Never mount network filesystems into container log directories or runtime root (`/var/lib/containerd`).** Use high-IOPS local NVMe scratch disks.
2. **Enable Evented PLEG (Kubernetes v1.25+):** Configure feature gate `EventedPLEG=true` to replace polling with CRI streaming gRPC notifications.
3. **Configure Kubelet Eviction Grace Periods:** Increase `node-monitor-grace-period` in `kube-controller-manager` from 40s to 120s in multi-cloud or bursty environments to prevent premature pod evictions during brief disk hiccups.

---

### 5.2 The CFS Quota Multi-Threaded Throttling Trap

#### The Failure Mechanism
A Java Spring Boot service or Go web server is allocated `resources.limits.cpu: "1.0"` (1 core). The runtime starts a Netty or Go runtime thread pool sized to match the physical host core count (e.g., 64 host cores).
When a burst of 16 HTTP requests arrives, 16 threads wake up simultaneously across 16 CPU cores. Within **$6.25\text{ms}$**, the threads consume:
$$16 \text{ threads} \times 6.25\text{ms} = 100\text{ms aggregate quota}$$
For the remaining **$93.75\text{ms}$** of the $100\text{ms}$ CFS window, the Linux kernel CFS throttler puts all 16 threads to sleep! Incoming network packets buffer, client timeouts trip, and P99 latency jumps by $100\text{ms}$, while Prometheus graphs show only **$15\%$ average CPU utilization**.

#### Diagnostic Signature
```bash
# Check cgroups v2 CFS throttling metrics for the container
cat /sys/fs/cgroup/kubepods.slice/kubepods-burstable.slice/pod<UID>/<CTR>/cpu.stat
# Output:
# usage_usec 45129381
# user_usec 31200412
# system_usec 13928969
# nr_periods 12400
# nr_throttled 6820      <--- 55% of all periods experienced throttling!
# throttled_usec 492019482
```

#### Production Hardening & Mitigation
1. **Align Thread Pools with Allocations, Not Host Cores:** Set JVM flags `-XX:ActiveProcessorCount=1` or Go runtime `GOMAXPROCS=1` (or use the Uber `automaxprocs` library).
2. **Tune CFS Period (`cpu.cfs_period_us`):** Reduce the period window from $100\text{ms}$ to $10\text{ms}$ (`period: 10000`, `quota: 10000` for 1 core). Throttling pauses are shortened from $90\text{ms}$ down to $9\text{ms}$, smoothing latency.
3. **Eliminate CPU Limits for Latency-Sensitive Workloads:** Set only `requests.cpu` and omit `limits.cpu`. This relies on CFS `cpu.weight` fair sharing, preventing artificial throttling while protecting against noisy neighbors.

---

### 5.3 `memory.high` Reclaim Storms Freezing Pod Network Sockets

#### The Failure Mechanism
In cgroups v2, when a container's memory usage crosses `memory.high`, the kernel subjects allocating processes to direct page reclaim delays. If the container generates high TCP throughput, the Linux kernel allocates memory for socket buffers (`sk_buff`, TCP receive/transmit queues).
When `memory.high` is breached, the kernel slows down TCP network packet processing inside the pod's network namespace to reclaim clean page cache. This delay causes the TCP receive buffer to fill up, dropping incoming packets, stalling TCP ACKs, and inducing massive TCP window reductions and connection timeouts.

#### Diagnostic Signature
```bash
# 1. Read cgroup v2 memory events
cat /sys/fs/cgroup/kubepods.slice/.../memory.events
# Output:
# low 0
# high 148209     <--- High threshold breached thousands of times!
# max 0
# oom 0
# oom_kill 0

# 2. Check Memory Pressure Stall Information (PSI)
cat /sys/fs/cgroup/kubepods.slice/.../memory.pressure
# Output:
# some avg10=42.15 avg60=28.10 avg300=12.04 total=192847120
# full avg10=18.40 avg60=11.20 avg300=4.10  total=89201412
```

#### Production Hardening & Mitigation
- Set `memory.high` headroom: In production environments leveraging cgroups v2 memory throttling, configure `memory.high` at **$80\text{–}85\%$** of `memory.max`, providing sufficient headroom for burst socket buffer allocations before reclaim delays choke network throughput.

---

### 5.4 Linux OOM Killer Mis-targeting Critical Daemons

#### The Failure Mechanism
If an unconstrained BestEffort pod or memory-leaking system daemon consumes all available host physical RAM, the Linux kernel invokes the OOM killer.
If the Kubelet was started without properly configuring `--kube-reserved` and `--system-reserved`, host-level system daemons (`sshd`, `systemd-journald`, or `containerd`) may run with an `oom_score_adj` of $0$.
If a Burstable application container with a huge memory request (e.g. 32 GiB requested on a 64 GiB node) has an `oom_score_adj` of:
$$\text{oom\_score\_adj} = 1000 - \left( 1000 \times \frac{32}{64} \right) = 500$$
The kernel badness calculation for `containerd` (running at score 0 with high resident memory due to image cache) may exceed the score of the Burstable container, leading to **the termination of `containerd` or `kubelet` itself**!

#### Diagnostic Signature
```bash
# Check dmesg for kernel OOM kill events
dmesg -T | grep -i "invoked oom-killer"
# Output:
# [Tue Nov 07 14:22:10 2026] node-worker-1 invoked oom-killer: gfp_mask=0x1100cca(GFP_HIGHUSER_MOVABLE), order=0, oom_score_adj=0
# [Tue Nov 07 14:22:10 2026] Out of memory: Killed process 842 (containerd) total-vm:2819400kB, anon-rss:941200kB, file-rss:1200kB
```

#### Production Hardening & Mitigation
1. **Explicitly Protect Node Infrastructure:** Ensure Kubelet configures:
   - `--kube-reserved=cpu=1000m,memory=2Gi`
   - `--system-reserved=cpu=500m,memory=1Gi`
   - `--oom-score-adj=-999` (for Kubelet itself).
2. **Always Define Resource Requests:** Never deploy production pods without memory requests. Unset requests default to BestEffort, placing them directly in the crosshairs of the OOM killer.

---

### 5.5 Zombie `containerd-shim-v2` Process Leaks

#### The Failure Mechanism
When a pod is deleted, Kubelet instructs containerd to stop and remove containers and delete the pod sandbox.
If an application container forks background subprocesses and the container's PID 1 process exits before its children without reaping them, the orphaned subprocesses are reparented.
In standard pods where **PID namespace sharing (`shareProcessNamespace: false`)** is default, the pause container acts as PID 1 and reaps orphans. However, if the pod specification enables host PID (`hostPID: true`) or custom init containers exit abruptly, orphaned processes reparent to `systemd` (PID 1 on host). The `containerd-shim-v2` process hangs waiting for file descriptors to close, leaking memory and exhausting the host's PID limit (`/proc/sys/kernel/pid_max`).

#### Diagnostic Signature
```bash
# Count active containerd-shim processes vs active pods
ps -ef | grep containerd-shim-v2 | wc -l
# Output: 245
crictl pods -q | wc -l
# Output: 80   <--- 165 dangling zombie shims!
```

#### Production Hardening & Mitigation
1. **Enable Strict PID Cgroup Limits:** Configure `--pod-max-pids` in Kubelet (e.g., 4096) to prevent container fork bombs from exhausting kernel task structures.
2. **Periodic Housekeeping Pruning:** Rely on Kubelet's housekeeping loop to query CRI for dangling sandboxes and issue `runc delete -f` cleanups.

---

## 6. 📊 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

```
┌─────────────────────────────────┬──────────────────────────────────────────────┬──────────────────────────────────────────────┐
│ ENGINEERING DIMENSION           │ SENIOR SYSTEMS ENGINEER (L5)                 │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+) │
├─────────────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 1. Kubelet SyncLoop &           │ • Understands the purpose of syncLoop and    │ • Deconstructs syncLoopIteration channel     │
│    Concurrency Architecture     │   how pod updates trigger container actions. │   multiplexing; diagnoses head-of-line       │
│                                 │ • Checks Kubelet logs when pods get stuck    │   blocking in podWorkers; tunes worker       │
│                                 │   in ContainerCreating or Terminating.       │   queues and client-go rate-limiters.        │
├─────────────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 2. PLEG & Node Lifecycle        │ • Recognizes "PLEG is not healthy" and       │ • Formalizes PLEG relist latency scaling:    │
│    Dynamics                     │   restarts Kubelet or reboots the node.      │   $T_{relist} = N_{pods}(t_{RPC} + \sum t);$ │
│                                 │ • Monitors NodeReady condition flaps.        │   implements Evented PLEG (KEP-3386); avoids │
│                                 │                                              │   cascading eviction storms under D-state.   │
├─────────────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 3. CRI Runtime & OCI            │ • Understands containerd vs runc hierarchy.  │ • Debugs gRPC socket leaks, shim deadlocks,  │
│    Execution Hierarchy          │ • Inspects containers via `crictl ps` and    │   and overlayfs refcount locks; audits       │
│                                 │   `crictl logs`.                             │   pause container namespace pinning and      │
│                                 │                                              │   subreaper zombie process inheritance.      │
├─────────────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 4. Linux Kernel Subsystems &    │ • Sets CPU/memory limits in YAML.            │ • Architectures unified cgroups v2 slices    │
│    cgroups v2                   │ • Checks `cpu.stat` throttled time.          │   (`kubepods.slice`); formulates CFS quota   │
│                                 │ • Understands basic OOM kill exit code 137.  │   multi-thread burst equations; tunes PSI    │
│                                 │                                              │   (`memory.high` vs `memory.max`) alarms.    │
├─────────────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 5. Failure Mitigation &         │ • Resolves OOM kills by increasing memory    │ • Calibrates node reservation formulas       │
│    Capacity Engineering         │   limits; tunes pod replica counts.          │   (`kube-reserved`, `system-reserved`);      │
│                                 │ • Configures node autoscaling thresholds.    │   programs `oom_score_adj` topologies to     │
│                                 │                                              │   guarantee zero-eviction host survivability.│
└─────────────────────────────────┴──────────────────────────────────────────────┴──────────────────────────────────────────────┘
```

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

Mastery requires active operational diagnosis. Execute these three deep-dive diagnostic exercises on a Linux node (bare-metal, VM, or local `kind` cluster running cgroups v2).

---

### Crucible Lab 1: Reproducing PLEG Unhealthy Node Flapping via Chaos gRPC Latency

#### Objective
Simulate CRI runtime socket delays, observe Kubelet PLEG relist timeouts, and trace the resulting `NodeNotReady` condition transition.

#### Step-by-Step Procedure
1. Create a local Kubernetes cluster using `kind` with cgroups v2:
   ```bash
   kind create cluster --name pleg-crucible --image kindest/node:v1.28.0
   ```
2. Inject artificial latency into the `containerd` UNIX domain socket using `socat` or an ebpf/iptables network delay script. Alternatively, deploy a workload that forces heavy kernel D-state disk activity:
   ```bash
   docker exec -it pleg-crucible-control-plane bash
   # Freeze containerd processes briefly to trip PLEG
   kill -STOP $(pidof containerd)
   ```
3. Watch the Kubelet logs in a separate shell:
   ```bash
   journalctl -u kubelet -f | grep -i pleg
   ```
   *Expected Output:*
   ```
   E1107 14:45:10.192841 1204 generic.go:215] PLEG is not healthy: pleg was last seen active 3m2s ago; threshold is 3m0s
   ```
4. Query node status from the host:
   ```bash
   kubectl get nodes -w
   ```
   *Observation:* Observe the node transition from `Ready` to `NotReady` with reason `KubeletNotReady`.
5. Restore containerd execution:
   ```bash
   kill -CONT $(pidof containerd)
   ```
   *Observation:* Witness PLEG relist recovery and node transition back to `Ready`.

---

### Crucible Lab 2: Tuning CFS Period (`cpu.cfs_period_us`) to Eliminate Synthetic Throttling

#### Objective
Demonstrate multi-threaded CPU quota starvation, measure P99 latency degradation, and eliminate throttling by tuning the CFS period without increasing allocated CPU cores.

#### Step-by-Step Procedure
1. Deploy a multi-threaded CPU benchmark container with a 1.0 CPU limit:
   ```yaml
   apiVersion: v1
   kind: Pod
   metadata:
     name: cfs-throttle-demo
   spec:
     containers:
     - name: benchmark
       image: alpine:latest
       command: ["sh", "-c", "apk add --no-cache stress-ng && stress-ng --cpu 8 --timeout 60s"]
       resources:
         limits:
           cpu: "1000m"
         requests:
           cpu: "1000m"
   ```
2. Apply the pod and locate its cgroup v2 slice:
   ```bash
   kubectl apply -f cfs-demo.yaml
   POD_UID=$(kubectl get pod cfs-throttle-demo -o jsonpath='{.metadata.uid}')
   CGROUP_PATH=$(find /sys/fs/cgroup/kubepods.slice -name "*${POD_UID}*")
   ```
3. Inspect CPU throttling counters:
   ```bash
   watch -n 1 cat ${CGROUP_PATH}/*/cpu.stat
   ```
   *Observation:* Notice `nr_throttled` escalating rapidly, showing that over $70\%$ of periods are throttled!
4. Tune `cpu.cfs_period_us` via Kubelet configuration or cgroups directly:
   ```bash
   # In cgroups v2, read current cpu.max
   cat ${CGROUP_PATH}/*/cpu.max
   # Output: 100000 100000 (100ms quota, 100ms period)

   # Reduce period to 10ms (quota = 10,000, period = 10,000)
   echo "10000 10000" > ${CGROUP_PATH}/*/cpu.max
   ```
5. Observe the throttling behavior: The aggregate allocated core capacity remains strictly 1.0 Core, but thread pauses are reduced by $10\times$, eliminating latency spikes.

---

### Crucible Lab 3: Deep-Diving `/sys/fs/cgroup` v2 Hierarchy and Reading PSI Metrics

#### Objective
Navigate the unified cgroups v2 hierarchy of an active container, inspect memory thresholds, and track real-time Pressure Stall Information.

#### Step-by-Step Procedure
1. Launch an interactive debug container:
   ```bash
   kubectl run psi-lab --image=ubuntu:22.04 --requests='memory=256Mi' --limits='memory=512Mi' -- sleep 3600
   ```
2. Find the container's PID on the worker node:
   ```bash
   CTR_ID=$(crictl ps --name psi-lab -q)
   PID=$(crictl inspect $CTR_ID | jq .info.pid)
   echo "Container PID: $PID"
   ```
3. Inspect the process's cgroup mount:
   ```bash
   cat /proc/$PID/cgroup
   # Output in cgroups v2:
   # 0::/kubepods.slice/kubepods-burstable.slice/pod<UID>/<CTR_ID>
   ```
4. Navigate to the cgroup directory and inspect memory bounds:
   ```bash
   CDIR="/sys/fs/cgroup/$(cat /proc/$PID/cgroup | cut -d: -f3)"
   cd $CDIR
   echo "Current Memory: $(cat memory.current) bytes"
   echo "Hard Limit:     $(cat memory.max) bytes"
   echo "High Threshold: $(cat memory.high)"
   ```
5. Read live Pressure Stall Information:
   ```bash
   cat memory.pressure
   cat cpu.pressure
   cat io.pressure
   ```
   *Verification:* Ensure the output conforms to the standardized PSI format:
   ```
   some avg10=0.00 avg60=0.00 avg300=0.00 total=0
   full avg10=0.00 avg60=0.00 avg300=0.00 total=0
   ```

---

## 8. 🎭 SPOKEN INTERVIEW SCRIPT DRILLS

During Staff and Principal System Design and Architecture interviews at top infrastructure companies (Google, Meta, AWS, ByteDance), candidates must defend systems choices aloud with extreme precision. Rehearse these verbatim dialogue scripts.

---

### Drill 1: Defending PLEG Periodic Relist Design vs Asynchronous Push Notifications

**Interviewer (Principal Bar Raiser):**  
*"In Kubernetes, the Kubelet uses PLEG to poll the container runtime every single second via `relist()`. Polling is generally considered an anti-pattern in distributed systems. Why didn't the Kubernetes architects design Kubelet to rely entirely on asynchronous push notifications or streaming events from the container runtime?"*

**Candidate (Distinguished Systems Architect):**  
*"That is a fundamental question that goes to the heart of distributed state reconciliation. There are three key architectural reasons why PLEG was originally designed around periodic relisting rather than pure push notifications:*

*1. **Event Loss and Missed State Transitions:** In Linux container runtimes, asynchronous event streams (such as docker events or inotify hooks) can drop messages under heavy load if kernel buffers or socket queues overrun. If an exit event is dropped in an event-driven system, the Kubelet’s internal cache remains permanently convinced that the container is running. A periodic relist acts as a ground-truth level-triggered synchronizer, ensuring eventual consistency regardless of lost signals.*

*2. **Runtime Restart Reconciliation:** When `containerd` or the Docker daemon crashes or is upgraded in place, any in-flight event stream is severed. Upon reconnecting, the Kubelet must reconstruct the entire node inventory from scratch. PLEG’s `relist()` loop naturally handles this by querying runtime state and diffing it against its existing cache without requiring bespoke replay buffers.*

*3. **Throttling Event Storms:** In hyperscale environments, a node experiencing an OOM cascade or crash-loop storm can emit thousands of container exit and restart events per second. An asynchronous push notification model would flood the Kubelet's main event queue, starving API server heartbeats. PLEG effectively acts as a natural rate-limiter, coalescing state changes into a discrete, bounded batch evaluated once per second.*

*That being said, PLEG polling introduces severe scaling bottlenecks at high pod densities—specifically when runtime inspect calls block on kernel D-state I/O, tripping the 3-minute PLEG watchdog and marking the node `NotReady`.*

*To solve this without sacrificing reliability, Kubernetes v1.25+ introduced **Evented PLEG (KEP-3386)**. It employs a **hybrid push-pull architecture**: containerd streams container lifecycle events to Kubelet via a long-lived gRPC stream for instantaneous sub-millisecond updates, while PLEG's active polling frequency is dialed back from 1 second to a conservative safety-net fallback of 5 minutes. This eliminates 95% of runtime polling overhead while preserving level-triggered self-healing."*

---

### Drill 2: cgroups v1 vs cgroups v2 Deep-Dive & Buffered I/O Writeback Attribution

**Interviewer (Linux Kernel Systems Architect):**  
*"Why is the industry aggressively deprecating cgroups v1 in favor of cgroups v2? Specifically, what was broken in cgroups v1 regarding dirty page cache and memory writeback attribution, and how does the unified hierarchy fix it?"*

**Candidate (Distinguished Systems Architect):**  
*"The fundamental architectural flaw of cgroups v1 was its **fragmented, multi-hierarchy topology**. Every resource controller—CPU, memory, blkio, pids—existed in its own independent directory tree under `/sys/fs/cgroup`. A process belonged to orthogonal nodes in each tree.*

*This design broke down catastrophically in Linux memory writeback:*

*In Linux, when an application writes to a file, the data is not immediately flushed to disk. It is written to the **page cache** in RAM as 'dirty memory' and subsequently flushed to block storage by kernel background flusher threads (`wb_workfn`).*

*In cgroups v1:*
- *Memory allocation was tracked by the **`memory`** controller.*
- *Disk I/O throttling and bandwidth caps were enforced by the **`blkio`** controller.*
- *Crucially, the dirty pages in the page cache were **not tagged with blkio cgroup ownership**. When the kernel background thread flushed these dirty pages to disk, the I/O was attributed to root, completely bypassing the container's `blkio` limits!*
- *Even worse, if the kernel attempted to throttle buffered writes, it had no mechanism to charge the resulting disk I/O back to the originating memory cgroup, leading to priority inversion where slow batch workloads starved latency-critical databases of disk bandwidth.*

*cgroups v2 solves this completely by enforcing a **single, unified hierarchy**:*
*1. A container process resides in a single unified cgroup slice (e.g. `kubepods-burstable.slice/...`).*
*2. The `memory` and `io` controllers share the exact same cgroup data structure (`struct cgroup_subsys_state`).*
*3. When an application writes dirty page cache pages, the pages are explicitly tagged with the cgroup's unified identity.*
*4. When the kernel flushes dirty pages, the I/O is charged directly to the container's `io.max` and `io.weight` limits.*
*5. Furthermore, cgroups v2 introduces **Pressure Stall Information (PSI)** and soft reclaim throttling via **`memory.high`**, which injects proportional allocation delays rather than abruptly invoking the OOM killer.*

*This eliminates cross-controller deadlocks, guarantees deterministic buffered I/O attribution, and provides true multi-resource isolation."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

To verify complete mastery of Day 67, cross-examine your operational comprehension against this 10-point systems audit checklist.

```
┌─────┬─────────────────────────────────────────────────────────────┬──────────────────────────────────────────────────────────────┐
│ #   │ ARCHITECTURAL INVARIANT                                     │ PRODUCTION VERIFICATION CRITERIA                             │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 1   │ Kubelet SyncLoop Non-Blocking Multiplexing                  │ • Verify `syncLoopIteration()` never executes synchronous    │
│     │                                                             │   CRI calls; work is delegated to `podWorkers` goroutines.   │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 2   │ PLEG Differential Event Emission                            │ • Confirm PLEG diffs `current_state` against `old_cache` to  │
│     │                                                             │   generate Started, Died, Removed events without duplicates. │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 3   │ PLEG Watchdog NodeNotReady Trigger                          │ • Verify that relist elapsed time > 3m0s flips NodeCondition │
│     │                                                             │   `Ready=False` with Reason `KubeletNotReady`.               │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 4   │ CRI gRPC Boundary & Shim Isolation                          │ • Understand why `containerd-shim-v2` survives daemon crashes│
│     │                                                             │   and preserves container exit codes (SIGCHLD handling).     │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 5   │ Pod Sandbox & Namespace Pinning                             │ • Confirm that the Pause container anchors Net, IPC, and UTS  │
│     │                                                             │   namespaces, enabling multi-container localhost networking. │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 6   │ Unified cgroups v2 Hierarchy Tree                           │ • Verify single `/sys/fs/cgroup` hierarchy with no-internal- │
│     │                                                             │   processes rule enforced via `cgroup.subtree_control`.      │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 7   │ CFS Bandwidth Quota Physics                                 │ • Derive $\text{quota} = \lfloor \text{limit} \cdot \tau     │
│     │                                                             │   \rfloor$; explain multi-threaded burst starvation trap.    │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 8   │ cgroups v2 memory.high vs memory.max                        │ • Distinguish proportional reclaim delay (`memory.high`)     │
│     │                                                             │   from synchronous direct reclaim OOM kill (`memory.max`).   │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 9   │ Pressure Stall Information (PSI)                            │ • Formulate `some` vs `full` stall definitions and explain   │
│     │                                                             │   how PSI measures wasted wall-clock thread wait cycles.     │
├─────┼─────────────────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┤
│ 10  │ Linux OOM Killer Scoring Alignment                          │ • Confirm Guaranteed (-997), BestEffort (1000), and          │
│     │                                                             │   Burstable dynamic formula $[2, 999]$ based on request/node.│
└─────┴─────────────────────────────────────────────────────────────┴──────────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Day 66: Kube-Scheduler Algorithms, Multidimensional Bin-Packing & Topology Affinity](day-066-kube-scheduler-algorithms-bin-packing-topology.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 11 Roadmap](cloud-native-kubernetes-roadmap.md) | [Next: Day 68: Cloud-Native Networking: CNI Plugins, eBPF Socket Redirection & IPVS ➡️](day-068-cloud-native-networking-cni-plugins-ebpf-and-ipvs.md)
