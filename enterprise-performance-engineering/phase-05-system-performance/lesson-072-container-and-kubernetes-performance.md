# **Lesson 72 — Container & Kubernetes Performance**

Phase 05 — Application & System Performance Engineering

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

## **1. Container and Kubernetes performance fundamentals**

### **1.1 From application execution to infrastructure execution**

In Lesson 71, we studied API gateways, HTTP connection management, microservices, dependency fan-out, resilience and distributed request performance.

We now investigate the infrastructure responsible for executing those applications.

A well-optimized ASP.NET Core application can still experience severe performance degradation because of CPU throttling, memory limits, container networking, inappropriate Kubernetes resource requests, storage contention or delayed autoscaling.

The central engineering principle of this lesson is that **resource isolation, resource allocation and actual resource consumption are different concepts.**

### **1.2 Physical machines, virtual machines and containers**

| Dimension            | Physical machine    | Virtual machine                | Container                  |
| -------------------- | ------------------- | ------------------------------ | -------------------------- |
| Kernel               | Dedicated OS kernel | Guest OS kernel                | Shared host kernel         |
| Isolation            | Physical            | Hypervisor                     | Kernel mechanisms          |
| Startup              | OS boot             | Guest boot                     | Process startup            |
| CPU management       | OS scheduler        | Hypervisor and guest scheduler | Host scheduler and cgroups |
| Memory management    | Physical memory     | Virtualized guest memory       | Host memory and cgroups    |
| Deployment density   | Generally lower     | Moderate                       | Often higher               |
| Performance overhead | Baseline            | Virtualization-dependent       | Configuration-dependent    |

Containers are not miniature virtual machines. A Linux container is fundamentally a collection of processes executing under configured isolation and resource-control mechanisms.

### **1.3 Container performance boundaries**

| Boundary              | Mechanism         | Performance implications         |
| --------------------- | ----------------- | -------------------------------- |
| Process visibility    | PID namespace     | Process discovery and monitoring |
| Network visibility    | Network namespace | Virtual interfaces and routing   |
| Filesystem visibility | Mount namespace   | Mounts and layered storage       |
| Identity              | User namespace    | UID/GID mapping                  |
| CPU allocation        | CPU cgroup        | Weight, quota and throttling     |
| Memory allocation     | Memory cgroup     | Reclaim, limits and OOM          |
| Storage allocation    | I/O cgroup        | Bandwidth and IOPS control       |
| System calls          | seccomp           | Security policy enforcement      |

Namespaces primarily control visibility and isolation. Cgroups primarily provide resource accounting and control.

### **1.4 Container runtime architecture**

The Open Container Initiative defines specifications for container images, runtime configuration and distribution.

A low-level runtime such as `runc` creates the configured execution environment and starts the application process. It does not need to continuously intercept every application system call.

### **1.5 Container startup lifecycle**

Container startup latency is therefore not simply process startup latency.

It can include scheduling, image retrieval, decompression, filesystem preparation, runtime initialization, application warm-up and readiness verification.

## **2. Mathematical foundations of container performance**

### **2.1 CPU units and millicores**

Kubernetes expresses CPU resources in cores or millicores.

\\[ 1\ CPU=1000m \\]

| Kubernetes CPU quantity | Equivalent CPU capacity |
| ----------------------- | ----------------------- |
| `100m`                  | 0.1 CPU                 |
| `250m`                  | 0.25 CPU                |
| `500m`                  | 0.5 CPU                 |
| `1000m`                 | 1 CPU                   |
| `2000m`                 | 2 CPUs                  |
| `4000m`                 | 4 CPUs                  |

One CPU generally represents one logical CPU execution unit, not necessarily one dedicated physical core.

### **2.2 CPU quota mathematics**

Linux cgroups v2 exposes CPU bandwidth configuration through `cpu.max`.

```plaintext
50000 100000
```

The first value is the quota in microseconds. The second is the period in microseconds.

\\[ CPU\_{capacity}=\frac{Quota}{Period} \\]

For this configuration:

\\[ \frac{50000}{100000}=0.5 \\]

The cgroup receives approximately half a CPU's execution bandwidth over the configured periods.

**Illustrative CPU quota: 500m**

Idealized continuously runnable single-thread workload. Actual scheduling, bandwidth slices and hierarchical limits affect the execution pattern.

With four runnable threads, a 50 ms aggregate CPU quota could theoretically be consumed in approximately 12.5 ms of wall-clock time.

The remaining portion of the period may then involve throttling.

This explains why multithreaded applications can experience bursty execution under restrictive CPU limits.

### **2.3 CPU throughput capacity**

If a payment request requires an average of 2 ms of CPU time:

\\[ D\_{CPU}=0.002\ CPU\ seconds/request \\]

For a container with two CPUs:

\\[ X\_{max}=\frac{2}{0.002}=1000\ requests/s \\]

At a target utilization of 70%:

\\[ X\_{target}=\frac{2(0.7)}{0.002}=700/s \\]

This model excludes database waits, networking, locking and other resource constraints.

### **2.4 CPU throttling measurements**

From `cpu.stat`:

```plaintext
usage_usec
user_usec
system_usec
nr_periods
nr_throttled
throttled_usec
```

Useful interval calculations include:

\\[ CPU\_{used}= \frac{\Delta usage\\\_usec}{10^6} \\]

\\[ AverageCores= \frac{CPU\_{used}}{\Delta wall} \\]

\\[ ThrottledPeriodRatio= \frac{\Delta nr\\\_throttled} {\Delta nr\\\_periods} \\]

The throttled-period ratio is not the percentage of CPU capacity lost.

Likewise, accumulated throttled time must not automatically be interpreted as an individual request's waiting time.

### **2.5 Memory units**

| Quantity | Bytes         |
| -------- | ------------- |
| 1 MB     | 1,000,000     |
| 1 MiB    | 1,048,576     |
| 1 GB     | 1,000,000,000 |
| 1 GiB    | 1,073,741,824 |

Kubernetes memory configuration should distinguish decimal and binary quantities.

```yaml
resources:
  requests:
    memory: 512Mi
  limits:
    memory: 1Gi
```

### **2.6 Container memory budget**

A simplified application memory model is:

\\[ M\_{total}= M\_{managed}+M\_{native}+M\_{stacks} +M\_{buffers}+M\_{cache}+M\_{other} \\]

For an illustrative 1 GiB ASP.NET Core container:

# **1,024 MiB**

Illustrative memory budget

Managed heap

**512 MiB**

Native runtime

**128 MiB**

Thread stacks

**64 MiB**

Buffers and cache

**128 MiB**

Remaining headroom

**192 MiB**

A managed heap limit is not a complete process memory limit.

A process can exceed its container memory budget even when its managed heap remains below the configured GC threshold.

### **2.7 Kubernetes node capacity**

Suppose a node contains:

- 16 logical CPUs.
- 64 GiB memory.
- 2 CPUs and 8 GiB reserved for system services.

The simplified allocatable capacity becomes 14 CPUs and 56 GiB.

Each payment pod requests 750m CPU and 2 GiB memory.

\\[ N\_{CPU}=\left\lfloor\frac{14}{0.75}\right\rfloor=18 \\]

\\[ N\_{memory}=\left\lfloor\frac{56}{2}\right\rfloor=28 \\]

\\[ N\_{pods}=\min(18,28)=18 \\]

CPU is the modeled placement constraint.

Actual scheduling also considers pod overhead, DaemonSets, topology, affinities, maximum pod count, extended resources and storage constraints.

### **2.8 Interactive node capacity model**

Node CPU capacity

**16 CPUs**

Node memory

**64 GiB**

Pod CPU request

**750m**

Pod memory request

**2048 MiB**

Modeled pod capacity

# **18**

Limiting resource

# **CPU**

CPU request utilizationMemory request utilizationAssumes fixed system reservations of 2 CPUs and 8 GiB, identical pods and no additional scheduling constraints.

### **2.9 Scaling efficiency**

For \\(N\\) replicas:

\\[ Efficiency(N)=\frac{X(N)}{N X(1)} \\]

Suppose one payment pod handles 500 requests/s and eight pods handle 3,000 requests/s.

\\[ Efficiency(8)=\frac{3000}{8(500)}=75\\% \\]

The missing scaling efficiency may arise from shared databases, network bottlenecks, cache contention, synchronization or load imbalance.

### **2.10 Autoscaling delay and backlog**

If arrivals exceed service capacity:

\\[ \frac{dQ}{dt}=\lambda-\mu \\]

Suppose incoming traffic increases to 3,000 operations/s while current capacity remains 2,000 operations/s for 60 seconds.

\\[ Q=(3000-2000)60=60000 \\]

If scaling subsequently raises capacity to 4,000 operations/s:

\\[ T\_{recovery}=\frac{60000}{4000-3000}=60s \\]

020K40K60K80K0s15s30s45s60s75s90s105s120s

This assumes a durable queue, no dropped work and constant service capacity within each interval.

Autoscaling is not an immediate substitute for overload protection.

## **3. Linux container architecture and isolation internals**

### **3.1 Linux namespaces**

| Namespace | Isolated resource                   |
| --------- | ----------------------------------- |
| PID       | Process identifiers                 |
| NET       | Network devices, routes and sockets |
| MNT       | Filesystem mount points             |
| UTS       | Hostname and domain name            |
| IPC       | Interprocess communication          |
| USER      | User and group identity mappings    |
| CGROUP    | Visible cgroup hierarchy            |
| TIME      | Selected clock offsets              |

Inspect namespace membership:

```bash
ls -l /proc/self/ns

readlink /proc/self/ns/pid
readlink /proc/self/ns/net
readlink /proc/self/ns/mnt
```

A namespace identifier establishes membership in a namespace. It does not independently prove that a process runs inside Docker or Kubernetes.

### **3.2 PID namespaces**

A process can have different PID representations at different levels of a PID namespace hierarchy.

PID 1 has special responsibilities concerning signal handling and orphaned child processes.

Container entrypoints should correctly forward termination signals and reap child processes where necessary.

### **3.3 Mount namespaces and container filesystems**

A mount namespace provides an independent view of filesystem mounts.

Container runtimes use this mechanism to expose a root filesystem and configured volumes without exposing the entire host filesystem.

### **3.4 OCI image layers and OverlayFS**

OverlayFS combines lower read-only layers with a writable upper layer.

When a file from a lower layer is modified, copy-up may be required. This can introduce additional I/O and metadata overhead.

Database files and other write-intensive persistent workloads generally deserve a dedicated storage design rather than relying on the container writable layer.

### **3.5 Image startup optimization**

| Technique              | Benefit                                   | Trade-off                   |
| ---------------------- | ----------------------------------------- | --------------------------- |
| Multi-stage builds     | Smaller final image                       | Additional build stages     |
| Shared base layers     | Improved cache reuse                      | Common dependency lifecycle |
| Minimal runtime images | Lower transfer size                       | Fewer diagnostic utilities  |
| Pre-pulled images      | Reduced startup delay                     | Node storage consumption    |
| ReadyToRun compilation | Potentially faster managed startup        | Larger image and code size  |
| Native AOT             | Potential startup and memory improvements | Compatibility constraints   |

Image size, startup time and steady-state performance should be measured separately.

### **3.6 Container security and performance**

Linux capabilities divide privileged operations into narrower permissions.

Seccomp restricts permitted system calls.

User namespaces can map a privileged-looking identity inside a container to an unprivileged identity outside it.

These mechanisms should not be disabled merely to pursue an unmeasured performance improvement.

## **4. Linux cgroups, CPU, memory and I/O internals**

### **4.1 Cgroups v1 versus v2**

| Feature                     | Cgroups v1                               | Cgroups v2                     |
| --------------------------- | ---------------------------------------- | ------------------------------ |
| Hierarchy                   | Multiple controller hierarchies possible | Unified hierarchy              |
| CPU quota                   | `cpu.cfs_quota_us`                       | `cpu.max`                      |
| CPU proportional allocation | `cpu.shares`                             | `cpu.weight`                   |
| Memory usage                | `memory.usage_in_bytes`                  | `memory.current`               |
| Memory hard limit           | `memory.limit_in_bytes`                  | `memory.max`                   |
| Memory pressure threshold   | Different mechanisms                     | `memory.high`                  |
| Memory events               | Controller-specific                      | `memory.events`                |
| I/O accounting              | `blkio.*`                                | `io.stat`                      |
| Pressure accounting         | Environment-dependent                    | Per-cgroup PSI where supported |

The new BankPerf laboratory detects and reads cgroups v2. It does not implement a complete cgroups v1 adapter.

### **4.2 Cgroup hierarchy**

A child cgroup cannot escape applicable ancestor resource constraints.

Reading only a leaf cgroup's `cpu.max` or `memory.max` may therefore be insufficient to establish its effective capacity.

### **4.3 CPU weight versus quota**

`cpu.weight` controls proportional CPU distribution among competing cgroups.

`cpu.max` controls CPU bandwidth.

Suppose two sibling cgroups have weights 100 and 300 and both continuously demand CPU.

Under simplified contention:

\\[ Share_A=\frac{100}{400}=25\\% \\]

\\[ Share_B=\frac{300}{400}=75\\% \\]

If one cgroup becomes idle, the other may use otherwise available CPU, subject to its quota and applicable ancestor constraints.

Weight is not a hard maximum.

### **4.4 CPU affinity and cpuset**

CPU affinity restricts where a process or thread can execute.

The cpuset controller restricts eligible CPUs and memory nodes.

```bash
cat /sys/fs/cgroup/cpuset.cpus.effective

grep Cpus_allowed_list /proc/self/status
```

CPU affinity and CPU bandwidth are independent.

A process may be eligible to execute on eight logical CPUs while receiving only two CPUs of aggregate bandwidth.

### **4.5 NUMA considerations**

Non-uniform memory access means memory access cost depends partly on CPU and memory placement.

Kubernetes CPU Manager and Topology Manager policies can help align suitable workloads with CPU, device and NUMA topology.

Exclusive CPU assignment requires appropriate node configuration and eligible workloads; ordinary CPU requests do not automatically provide exclusive cores.

### **4.6 Memory controller files**

| File              | Purpose                           |
| ----------------- | --------------------------------- |
| `memory.current`  | Current cgroup memory accounting  |
| `memory.max`      | Hard memory limit                 |
| `memory.high`     | Reclaim and throttling threshold  |
| `memory.low`      | Best-effort memory protection     |
| `memory.min`      | Stronger memory protection        |
| `memory.stat`     | Memory accounting categories      |
| `memory.events`   | Pressure and OOM-related counters |
| `memory.swap.max` | Swap usage limit                  |
| `memory.pressure` | Memory stall information          |

### **4.7 Memory pressure progression**

Crossing `memory.high` can cause reclaim pressure and allocation delays.

Reaching `memory.max` can trigger reclaim and, when memory cannot be recovered sufficiently, cgroup OOM handling.

An OOM kill is not necessarily accompanied by an application-level exception or graceful shutdown.

### **4.8 RSS versus cgroup memory**

| Metric             | Boundary                                            |
| ------------------ | --------------------------------------------------- |
| Process RSS        | Resident pages mapped by a process                  |
| PSS                | Proportionally attributed shared resident pages     |
| Managed heap       | Runtime-managed objects and heap structures         |
| Cgroup memory      | Charged memory across the cgroup                    |
| Page cache         | Cached filesystem pages                             |
| Working-set metric | Tool-specific approximation of actively used memory |

These measurements are not interchangeable.

For example, a cgroup can contain multiple processes, filesystem cache and kernel memory charges that are not represented by one application's RSS.

### **4.9 Pressure Stall Information**

Linux PSI exposes CPU, memory and I/O pressure.

```plaintext
some avg10=0.20 avg60=0.10 avg300=0.05 total=123456
full avg10=0.00 avg60=0.00 avg300=0.00 total=1234
```

The `some` metric describes periods in which at least some tasks are stalled on the relevant resource.

The `full` metric, where meaningful, describes periods in which all non-idle tasks in the measured scope are simultaneously stalled.

`total` is accumulated stall time in microseconds.

\\[ PressureFraction= \frac{\Delta total}{10^6\Delta wall} \\]

PSI is useful because high resource utilization alone does not establish that workloads are suffering resource-induced stalls.

### **4.10 I/O controller**

Representative `io.stat` format:

```plaintext
8:0 rbytes=1048576 wbytes=2097152 rios=256 wios=512
```

This exposes per-device accounting.

The `io.max` controller can configure limits for read/write bandwidth and IOPS.

Filesystem caching, writeback, storage virtualization and underlying device sharing complicate the relationship between application writes and physical I/O.

A successful `write()` call is not equivalent to durable storage completion.

## **5. Kubernetes architecture and scheduling internals**

### **5.1 Kubernetes control plane and worker nodes**

| Component          | Responsibility               | Performance implications                      |
| ------------------ | ---------------------------- | --------------------------------------------- |
| API server         | Kubernetes API operations    | Request latency and control-plane saturation  |
| etcd               | Persistent cluster state     | Storage latency and consensus                 |
| Scheduler          | Pod placement                | Scheduling latency and resource fragmentation |
| Controller manager | Desired-state reconciliation | Deployment and recovery delays                |
| Kubelet            | Node-local pod lifecycle     | Startup, probes and eviction                  |
| Container runtime  | Container execution          | Image retrieval and process startup           |
| CNI                | Pod networking               | Packet processing and connectivity            |
| CSI                | Storage integration          | Volume provisioning and storage performance   |

The control plane is generally not involved in processing every application request. However, control-plane degradation can affect deployment, scaling, recovery and configuration changes.

### **5.2 Kubernetes object relationships**

A Deployment manages application rollout and replica configuration.

A ReplicaSet maintains the desired number of pods.

A Service provides a stable network abstraction over eligible endpoints.

An EndpointSlice represents endpoint information used by networking components.

### **5.3 Resource requests versus resource limits**

```yaml
resources:
  requests:
    cpu: 500m
    memory: 512Mi
  limits:
    cpu: "2"
    memory: 1Gi
```

| Resource | Request                                         | Limit                       |
| -------- | ----------------------------------------------- | --------------------------- |
| CPU      | Scheduling demand and relative allocation       | CPU bandwidth ceiling       |
| Memory   | Scheduling demand and resource-management input | Memory consumption boundary |

A CPU request is not necessarily a dedicated CPU reservation.

A memory request is not necessarily physically preallocated memory.

The scheduler primarily uses resource requests for placement decisions, rather than current observed resource consumption.

### **5.4 Overcommitment**

Consider a node with four allocatable CPUs and four pods:

| Pod   | CPU request | CPU limit |
| ----- | ----------- | --------- |
| A     | 500m        | 2         |
| B     | 500m        | 2         |
| C     | 500m        | 2         |
| D     | 500m        | 2         |
| Total | 2 CPUs      | 8 CPUs    |

All four pods may fit according to their requests.

However, their combined maximum configured CPU demand exceeds the node's capacity.

When all four become busy, they compete for the available CPU.

This is CPU overcommitment.

Memory overcommitment is generally more dangerous because memory cannot always be reclaimed or time-shared as readily as CPU.

### **5.5 Kubernetes QoS classes**

| QoS class  | General configuration                                                                 |
| ---------- | ------------------------------------------------------------------------------------- |
| Guaranteed | Required CPU and memory requests equal their corresponding limits for every container |
| Burstable  | Some CPU or memory resources configured, without meeting Guaranteed requirements      |
| BestEffort | No CPU or memory requests or limits                                                   |

QoS influences resource management and eviction behavior.

Eviction decisions also consider factors such as pod priority, resource consumption relative to requests and the specific pressure condition.

Guaranteed does not mean that a pod can never be evicted or terminated.

### **5.6 Scheduler execution pipeline**

The Kubernetes Scheduling Framework supports extension points throughout scheduling and binding.

Representative scheduling considerations include:

| Constraint             | Purpose                                             |
| ---------------------- | --------------------------------------------------- |
| Node resources         | CPU, memory and other resource availability         |
| Node affinity          | Required or preferred node properties               |
| Pod affinity           | Placement near related workloads                    |
| Pod anti-affinity      | Separation of workloads                             |
| Taints and tolerations | Restrict eligible workloads                         |
| Topology spread        | Distribute workloads across failure domains         |
| Volume binding         | Storage placement constraints                       |
| Priority               | Relative importance                                 |
| Preemption             | Potentially make room for higher-priority workloads |

### **5.7 Bin packing and resource fragmentation**

Consider two nodes with available resources:

**Node A**

Available CPU

1500m

Available memory

1024 MiB

**Node B**

Available CPU

500m

Available memory

4096 MiB

**Pending payment pod:** 1000m CPU and 2048 MiB memory.

Neither node can accommodate the pod.

Aggregate free capacity is sufficient, but the resources are fragmented across nodes.

This is a multidimensional placement problem.

A cluster can report substantial aggregate free resources while individual pods remain unschedulable.

### **5.8 Scheduling strategies**

| Strategy            | Objective                    | Trade-off                        |
| ------------------- | ---------------------------- | -------------------------------- |
| First fit           | Select first feasible node   | Simple but order-sensitive       |
| Best fit            | Minimize remaining capacity  | Can increase contention          |
| Most allocated      | Improve packing density      | Reduced local headroom           |
| Least allocated     | Spread resource demand       | Lower packing efficiency         |
| Balanced allocation | Balance CPU and memory usage | More complex scoring             |
| Topology spread     | Improve resilience           | Additional placement constraints |

The actual Kubernetes scheduler is not a simple first-fit implementation.

BankPerf implements first-fit scheduling only as an educational resource-capacity model.

### **5.9 Eviction and preemption**

These mechanisms are distinct.

**Preemption** may remove lower-priority workloads to make room for a higher-priority pending pod.

**Node-pressure eviction** responds to resource pressure such as insufficient memory, disk space or available process identifiers.

**OOM killing** occurs at the kernel memory-management boundary.

A pod disappearing from a node does not by itself identify which mechanism caused its termination.

### **5.10 CPU Manager and Topology Manager**

For latency-sensitive workloads, Kubernetes can support more controlled CPU and NUMA placement through node-level policies.

Potential use cases include:

- High-throughput networking.
- Low-latency financial processing.
- CPU-intensive risk calculations.
- Database workloads sensitive to NUMA locality.

These policies require compatible node configuration and appropriate resource specifications.

They should not be assumed to be enabled in a standard cluster.

## **6. Kubernetes networking and storage performance**

### **6.1 Kubernetes network architecture**

Each networking stage may introduce packet processing, connection tracking, encryption, buffering, queueing or proxy overhead.

### **6.2 Pod network namespaces**

A typical Linux CNI implementation can connect a pod network namespace to node networking through a virtual Ethernet pair.

Not every CNI implementation uses the same network architecture.

Some use overlay networks, some use direct routing, and others use cloud-native interfaces or eBPF-based processing.

### **6.3 Container Network Interface**

CNI defines an interface for configuring container networking.

Representative implementations include:

| Implementation   | Typical architecture                    |
| ---------------- | --------------------------------------- |
| Flannel          | Overlay or routed networking            |
| Calico           | Routing and network policy              |
| Cilium           | eBPF-oriented networking and policy     |
| Cloud-native CNI | Integration with cloud virtual networks |

Actual performance depends on configuration, kernel version, topology, encapsulation, encryption and workload.

### **6.4 Service networking**

A Kubernetes Service commonly exposes a virtual IP address associated with eligible backend endpoints.

The Service IP is a logical abstraction. It does not necessarily correspond to a conventional listening network interface.

### **6.5 iptables, IPVS and eBPF**

| Dimension              | iptables                    | IPVS                          | eBPF-based data plane            |
| ---------------------- | --------------------------- | ----------------------------- | -------------------------------- |
| Primary mechanism      | Netfilter rules             | Kernel load balancing         | Programmable kernel hooks        |
| Lookup behavior        | Rule-chain dependent        | Connection and service tables | Map and program dependent        |
| Extensibility          | Rule-based                  | Load-balancing oriented       | Highly programmable              |
| Observability          | Rule and conntrack counters | IPVS statistics               | Program-specific telemetry       |
| Operational complexity | Rule management             | Kernel configuration          | Program and kernel compatibility |

There is no universal performance ranking that applies to every Kubernetes deployment.

### **6.6 Connection tracking**

Linux connection tracking maintains state for network flows.

It is commonly involved in NAT and stateful firewall processing.

Important failure scenarios include:

| Condition                  | Potential symptom                   |
| -------------------------- | ----------------------------------- |
| Conntrack table exhaustion | Dropped connections                 |
| Excessive connection churn | CPU and allocation pressure         |
| Stale entries              | Unexpected routing behavior         |
| NAT port exhaustion        | Connection establishment failures   |
| Large flow population      | Increased kernel memory consumption |

Read-only diagnostics:

```bash
cat /proc/sys/net/netfilter/nf_conntrack_count

cat /proc/sys/net/netfilter/nf_conntrack_max

ss -s
```

These files may be unavailable depending on permissions and kernel configuration.

### **6.7 Overlay network overhead**

Suppose an underlying network has an MTU of 1,500 bytes.

An illustrative encapsulation overhead of 50 bytes reduces the available inner-packet size to:

\\[ MTU\_{inner}=1500-50=1450 \\]

Incorrect MTU configuration can cause fragmentation, retransmission or connectivity problems.

The exact overhead depends on encapsulation, IP version, encryption and protocol headers.

### **6.8 DNS and CoreDNS**

DNS performance can be affected by:

- Search-domain expansion.
- `ndots` configuration.
- Cache behavior.
- Excessive client connection creation.
- CoreDNS CPU limits.
- Upstream DNS latency.
- Large numbers of service records.

This connects directly to the HttpClient connection lifetime and DNS refresh discussion in Lesson 71.

### **6.9 Ingress and Gateway API**

Ingress and Gateway API describe traffic-routing configuration. A controller and data-plane implementation perform the actual routing.

Gateway API provides more expressive role-oriented routing abstractions than traditional Ingress.

Performance depends on the selected implementation rather than the Kubernetes API object alone.

### **6.10 Network policies**

Network policies define permitted traffic relationships.

Enforcement requires a compatible networking implementation.

Policy evaluation can involve kernel rules, eBPF programs, identity lookups or other mechanisms.

Security policies should be retained while investigating their actual resource costs.

### **6.11 Kubernetes storage architecture**

The CSI control plane handles storage lifecycle operations. Steady-state application I/O follows the mounted storage data path.

### **6.12 Storage types**

| Storage type             | Persistence         | Typical performance consideration |
| ------------------------ | ------------------- | --------------------------------- |
| Container writable layer | Container lifecycle | Copy-up and layered filesystem    |
| `emptyDir`               | Pod lifecycle       | Node storage contention           |
| Memory-backed `emptyDir` | Pod lifecycle       | Memory accounting and pressure    |
| Local persistent volume  | Node-associated     | Locality and node failure         |
| Network block storage    | Storage-dependent   | Network latency and IOPS limits   |
| Network filesystem       | Storage-dependent   | Metadata and protocol overhead    |

### **6.13 Storage latency and queue depth**

Using Little's Law:

\\[ OutstandingIO=IOPS\times MeanLatency \\]

For 20,000 IOPS at 2 ms mean latency:

\\[ L=20000(0.002)=40 \\]

Approximately 40 outstanding I/O operations are required in the simplified steady-state model.

Increasing queue depth can improve throughput until the storage system saturates, after which latency may rise significantly.

### **6.14 Database workloads in Kubernetes**

Database deployment requires additional considerations beyond ordinary stateless application deployment:

| Concern          | Engineering requirement                 |
| ---------------- | --------------------------------------- |
| Persistent data  | Durable volume configuration            |
| Transaction log  | Predictable write and flush latency     |
| Recovery         | Verified backups and restore procedures |
| Failover         | Fencing and authoritative leadership    |
| Storage locality | Scheduling compatibility                |
| Memory           | Buffer pool and page-cache accounting   |
| Replication      | Network capacity and consistency        |
| Shutdown         | Database-specific recovery semantics    |

A StatefulSet provides stable identity and storage association. It does not independently implement database replication, consensus or financial correctness.

## **7. Containerized .NET performance and lifecycle management**

### **7.1 CLR execution under resource limits**

Modern .NET runtimes account for supported container resource restrictions when determining aspects of runtime behavior.

Exact behavior depends on the runtime version, operating system and configuration.

### **7.2 Processor count detection**

```csharp
Console.WriteLine(
    $"Processor count: {Environment.ProcessorCount}");

Console.WriteLine(
    $"Server GC: {System.Runtime.GCSettings.IsServerGC}");
```

`Environment.ProcessorCount` is not necessarily the number of physical CPU cores installed in the host.

It reflects the runtime's effective processor-count determination.

The `DOTNET_PROCESSOR_COUNT` environment variable can override that determination in supported runtimes.

Such overrides should be tested rather than used to conceal an inappropriate CPU limit.

### **7.3 Server GC inside containers**

Server GC can use multiple managed heaps and dedicated GC threads.

Potential advantages:

- Greater collection parallelism.
- Higher throughput for suitable workloads.
- Reduced contention between allocation paths.

Potential costs:

- Increased heap footprint.
- Additional CPU demand.
- More aggressive competition for restricted CPU bandwidth.

A GC configuration that performs well on a large unrestricted server may behave differently inside a 500m CPU container.

### **7.4 GC heap limits**

Illustrative runtime configuration:

```json
{
  "runtimeOptions": {
    "configProperties": {
      "System.GC.Server": true,
      "System.GC.HeapHardLimitPercent": 60
    }
  }
}
```

For a 1 GiB memory-limited container, a 60% managed heap budget would conceptually reserve approximately:

\\[ 1024(0.60)=614.4\ MiB \\]

The remaining memory must accommodate native allocations, runtime structures, stacks, buffers, libraries and other charged memory.

Actual runtime interpretation and effective GC configuration must be verified.

### **7.5 Runtime diagnostics**

```csharp
using System.Runtime;

var info = GC.GetGCMemoryInfo();

Console.WriteLine(new
{
    Environment.ProcessorCount,
    GCSettings.IsServerGC,
    info.TotalAvailableMemoryBytes,
    info.HeapSizeBytes,
    info.MemoryLoadBytes,
    info.HighMemoryLoadThresholdBytes,
    AllocatedBytes = GC.GetTotalAllocatedBytes(),
    ThreadPool.ThreadCount,
    ThreadPool.PendingWorkItemCount
});
```

Correlate these values with:

```bash
cat /sys/fs/cgroup/cpu.max

cat /sys/fs/cgroup/cpu.stat

cat /sys/fs/cgroup/memory.current

cat /sys/fs/cgroup/memory.events
```

A runtime memory metric and a cgroup memory metric describe different boundaries.

### **7.6 Thread-pool starvation versus CPU throttling**

| Signal                   | Thread-pool starvation           | CPU throttling                        |
| ------------------------ | -------------------------------- | ------------------------------------- |
| Pending work             | Often increases                  | May increase                          |
| Thread count             | May grow                         | May grow                              |
| CPU utilization          | Can be low with blocking         | Often near allowed bandwidth          |
| Cgroup throttle counters | Not necessarily elevated         | Increase during throttling            |
| Typical cause            | Blocking or insufficient workers | Exhausted CPU quota                   |
| Remediation              | Remove blocking and bound work   | Correct resource budget or CPU demand |

Both conditions can occur simultaneously.

Increasing thread-pool minimum threads does not create additional CPU capacity.

### **7.7 Startup and warm-up**

A managed service can experience different performance during:

Readiness does not necessarily establish that steady-state throughput has been reached.

EF Core model initialization, database pool establishment, JIT compilation and cache population can continue to influence performance after startup.

### **7.8 Kubernetes health probes**

| Probe     | Purpose                                              | Failure consequence         |
| --------- | ---------------------------------------------------- | --------------------------- |
| Startup   | Determine whether initialization completed           | Container may restart       |
| Readiness | Determine whether pod should receive service traffic | Endpoint becomes ineligible |
| Liveness  | Determine whether container should be restarted      | Container restart           |

A liveness probe should not indiscriminately depend on every remote database or service.

A downstream outage could otherwise cause healthy application processes to restart repeatedly, amplifying the incident.

### **7.9 ASP.NET Core health endpoints**

```csharp
using Microsoft.AspNetCore.Diagnostics.HealthChecks;

builder.Services.AddHealthChecks();

var app = builder.Build();

app.MapHealthChecks(
    "/health/live",
    new HealthCheckOptions
    {
        Predicate = _ => false
    });

app.MapHealthChecks("/health/ready");

app.Run();
```

This is a minimal example. The readiness endpoint needs appropriate registered health checks and an explicit application readiness contract.

### **7.10 Graceful shutdown**

Endpoint removal, signal delivery and load-balancer updates are not a perfectly synchronized atomic operation.

The application must tolerate requests arriving during the transition.

Illustrative ASP.NET Core configuration:

```csharp
builder.Services.Configure<HostOptions>(options =>
{
    options.ShutdownTimeout =
        TimeSpan.FromSeconds(20);
});
```

Kubernetes:

```yaml
terminationGracePeriodSeconds: 30
```

The application shutdown timeout should fit within the infrastructure termination budget, including applicable lifecycle-hook overhead.

### **7.11 Financial shutdown invariants**

For payment processing:

- Stop admitting new operations when draining.
- Preserve durable operation identities.
- Complete eligible transactions within the available budget.
- Resolve uncertain commit outcomes.
- Preserve transactional outbox records.
- Acknowledge messages only according to the durability contract.
- Recover unfinished work after restart.

A termination grace period alone does not implement these guarantees.

## **8. Kubernetes autoscaling engineering**

### **8.1 Autoscaling architecture**

Autoscaling is a feedback-control system with measurement delays, reconciliation intervals, actuation delays and workload variability.

### **8.2 Horizontal Pod Autoscaler**

The basic HPA replica calculation is:

\\[ DesiredReplicas= \left\lceil CurrentReplicas \frac{CurrentMetric}{TargetMetric} \right\rceil \\]

Suppose four replicas have average CPU utilization of 90%, with a target of 60%.

\\[ DesiredReplicas= \left\lceil4\frac{90}{60}\right\rceil=6 \\]

Actual HPA behavior includes additional handling for missing metrics, unready pods, tolerances, stabilization and scaling policies.

### **8.3 CPU utilization relative to requests**

Suppose a pod requests 500m CPU and currently consumes 400m.

\\[ Utilization=\frac{400}{500}=80\\% \\]

If the CPU request is changed to 1,000m while actual consumption remains 400m:

\\[ Utilization=\frac{400}{1000}=40\\% \\]

The observed HPA utilization changes even though actual CPU demand remains identical.

Resource requests therefore affect both scheduling and CPU-based autoscaling.

### **8.4 Interactive HPA model**

iframe

### **8.5 Autoscaling metric selection**

| Metric             | Suitable workload           | Limitation                           |
| ------------------ | --------------------------- | ------------------------------------ |
| CPU utilization    | CPU-bound APIs              | Misses downstream waiting            |
| Memory utilization | Some memory-bound services  | Memory may not decline after scaling |
| Requests/s         | Predictable request costs   | Ignores workload complexity          |
| Active requests    | Concurrent API workloads    | Sensitive to downstream latency      |
| Queue depth        | Messaging consumers         | Ignores message processing cost      |
| Oldest message age | Processing-delay objectives | May be noisy                         |
| Consumer lag       | Partitioned streams         | Partition concurrency constraints    |
| Latency            | User-facing objectives      | Feedback delay and instability       |

Scaling on latency alone can be dangerous when latency is caused by an already saturated shared database.

Additional application replicas may worsen the bottleneck.

### **8.6 Queue-based scaling**

For a consumer with mean processing capacity \\(\mu\\) per replica:

\\[ N\_{steady}= \left\lceil\frac{\lambda}{\mu}\right\rceil \\]

To also drain backlog \\(Q\\) within time \\(T\\):

\\[ N= \left\lceil \frac{\lambda+Q/T}{\mu} \right\rceil \\]

Example:

- Arrival rate: 2,000 messages/s.
- Existing backlog: 120,000 messages.
- Required recovery time: 120 seconds.
- Per-consumer capacity: 250 messages/s.

\\[ N= \left\lceil \frac{2000+120000/120}{250} \right\rceil=12 \\]

This assumes linear scaling and sufficient broker, partition and database capacity.

### **8.7 Vertical Pod Autoscaler**

VPA provides resource recommendations and, depending on configuration and supported cluster capabilities, can apply resource adjustments.

| Benefit                      | Risk                                           |
| ---------------------------- | ---------------------------------------------- |
| Better resource sizing       | Pod disruption or resize constraints           |
| Reduced overprovisioning     | Changed HPA utilization denominator            |
| Improved scheduling accuracy | Resource fragmentation                         |
| Better memory budgeting      | Incorrect recommendations during atypical load |

Using VPA and HPA against the same resource signal requires careful coordination.

### **8.8 Cluster autoscaling**

Cluster autoscaling adjusts infrastructure capacity rather than application replica count.

A typical scale-out path is:

Node provisioning, bootstrap, image retrieval and application startup can make infrastructure scaling considerably slower than ordinary replica creation.

### **8.9 KEDA**

Kubernetes Event-driven Autoscaling can connect external event sources to application scaling.

Representative triggers include:

- Kafka consumer lag.
- RabbitMQ queue depth.
- Azure Service Bus messages.
- Redis Streams.
- Prometheus metrics.

Scaling consumers requires understanding broker partitions, message ownership, acknowledgements and downstream database capacity.

This directly extends Lesson 70.

### **8.10 Stabilization and oscillation**

Raw replica recommendationIllustrative stabilized replicas

246810012345678

Illustrative feedback-control behavior, not measured Kubernetes HPA output.

Stabilization windows and scaling policies reduce unnecessary replica oscillation.

### **8.11 Scaling and database connection multiplication**

Suppose each payment replica can establish 100 database connections.

| Replicas | Potential connections |
| -------- | --------------------- |
| 2        | 200                   |
| 4        | 400                   |
| 8        | 800                   |
| 16       | 1,600                 |
| 32       | 3,200                 |

Increasing application capacity can exhaust database connection capacity.

A simplified replica ceiling is:

\\[ N\_{max}= \left\lfloor \frac{DatabaseConnectionBudget} {ConnectionsPerReplica} \right\rfloor \\]

If the database allocates 600 connections to this service and each replica has a pool maximum of 50:

\\[ N\_{max}=\left\lfloor600/50\right\rfloor=12 \\]

This connects Lessons 67, 68, 69, 70 and 71 into a single infrastructure capacity problem.

## **9. Source-code investigation**

### **9.1 Linux kernel**

Official repository: [Linux kernel source](https://github.com/torvalds/linux?utm_source=chatgpt.com).

Representative investigation areas:

| Source area           | Investigation target                     |
| --------------------- | ---------------------------------------- |
| `kernel/sched/`       | CPU scheduling and bandwidth             |
| `kernel/sched/fair.c` | Fair scheduling and bandwidth accounting |
| `kernel/cgroup/`      | Cgroup infrastructure                    |
| `mm/memcontrol.c`     | Memory cgroup accounting                 |
| `mm/vmscan.c`         | Memory reclaim                           |
| `mm/oom_kill.c`       | OOM handling                             |
| `kernel/sched/psi.c`  | Pressure Stall Information               |
| `block/blk-cgroup.c`  | Block I/O cgroup infrastructure          |
| `fs/overlayfs/`       | Layered filesystem behavior              |
| `net/netfilter/`      | Packet filtering and connection tracking |

The exact symbols and execution paths vary with kernel releases.

### **9.2 CPU bandwidth investigation**

Conceptual execution path:

Representative investigation commands:

```bash
git clone https://github.com/torvalds/linux.git

cd linux

git rev-parse HEAD

rg 'throttle_cfs_rq' kernel/sched

rg 'unthrottle_cfs_rq' kernel/sched

rg 'memory_events' mm

rg 'psi_task_change' kernel
```

### **9.3 Memory accounting investigation**

This is a conceptual diagram rather than an exact kernel call stack.

### **9.4 Container runtime source**

| Project                   | Repository                                                                                           | Investigation area                 |
| ------------------------- | ---------------------------------------------------------------------------------------------------- | ---------------------------------- |
| containerd                | [containerd/containerd](https://github.com/containerd/containerd?utm_source=chatgpt.com)             | Image, snapshot and task lifecycle |
| runc                      | [opencontainers/runc](https://github.com/opencontainers/runc?utm_source=chatgpt.com)                 | OCI execution and Linux isolation  |
| CRI-O                     | [cri-o/cri-o](https://github.com/cri-o/cri-o?utm_source=chatgpt.com)                                 | Kubernetes runtime integration     |
| Docker Engine             | [moby/moby](https://github.com/moby/moby?utm_source=chatgpt.com)                                     | Container lifecycle and daemon     |
| OCI runtime specification | [opencontainers/runtime-spec](https://github.com/opencontainers/runtime-spec?utm_source=chatgpt.com) | Runtime configuration contract     |

### **9.5 Kubernetes source**

Official repository: [kubernetes/kubernetes](https://github.com/kubernetes/kubernetes?utm_source=chatgpt.com).

| Representative source area         | Purpose                       |
| ---------------------------------- | ----------------------------- |
| `pkg/scheduler/`                   | Scheduling orchestration      |
| `pkg/scheduler/framework/`         | Scheduling framework          |
| `pkg/scheduler/framework/plugins/` | Scheduling plugins            |
| `pkg/kubelet/`                     | Node-local lifecycle          |
| `pkg/kubelet/cm/`                  | Container resource management |
| `pkg/kubelet/eviction/`            | Node-pressure eviction        |
| `pkg/controller/podautoscaler/`    | Horizontal autoscaling        |
| `pkg/proxy/`                       | Service proxy implementations |

Example source exploration:

```bash
git clone https://github.com/kubernetes/kubernetes.git

cd kubernetes

git rev-parse HEAD

rg 'NodeResourcesFit' pkg/scheduler

rg 'scheduleOne' pkg/scheduler

rg 'HorizontalController' pkg/controller

rg 'eviction' pkg/kubelet/eviction
```

### **9.6 .NET container resource detection**

Official repository: [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com).

Investigate:

- Linux cgroup resource detection.
- Effective processor-count calculation.
- GC memory-limit initialization.
- Thread-pool configuration.
- Runtime environment overrides.

Representative areas include the CoreCLR GC implementation, platform abstraction layer and native Unix support libraries.

**Evidence boundary:** no upstream source repository was downloaded or checked out during this lesson. The paths above are representative investigation targets. The actual BankPerf source, local procfs data, cgroup files and regression tests were inspected and executed.

## **10. BankPerf v0.14 — Actual implementation**

### **10.1 Inherited package verification**

The actual BankPerf v0.13 archive from Lesson 71 was available.

It was extracted, and its complete regression suite was executed before adding the new container resource laboratory.

## **BankPerf v0.14**

Container resource observability and capacity engineering

Download BankPerf v0.14 source code

Inherited regression

# **135/135**

26.083 seconds

Complete regression

# **148/148**

27.177 seconds

Inherited files preserved

# **125/125**

Byte-for-byte verified

Archive files

# **134**

ZIP integrity verified

### **10.2 Actual implementation architecture**

### **10.3 New source files**

| File                            | Purpose                                       |
| ------------------------------- | --------------------------------------------- |
| `container_lab.py`              | Resource discovery and controlled experiments |
| `test_container_lab.py`         | Thirteen new regression tests                 |
| `container-benchmarks.json`     | Actual resource snapshots and measurements    |
| `baseline-v14.txt`              | Complete inherited baseline                   |
| `regression-v14.txt`            | Complete final regression                     |
| `README-v14.md`                 | Reproduction instructions                     |
| `deploy/Dockerfile`             | Multi-stage managed application image         |
| `deploy/kubernetes.yaml`        | Deployment, Service, HPA and PDB              |
| `deploy/prometheus-queries.txt` | Representative monitoring queries             |

### **10.4 Actual environment capabilities**

| Capability               | Observed result |
| ------------------------ | --------------- |
| Linux procfs             | Available       |
| Cgroups v2               | Available       |
| Cgroup membership        | Available       |
| Cgroup mount information | Available       |
| CPU affinity             | Available       |
| CPU quota                | Available       |
| CPU weight               | Available       |
| CPU usage counters       | Available       |
| Memory accounting        | Available       |
| Memory event counters    | Available       |
| I/O accounting           | Available       |
| Per-cgroup PSI files     | Unavailable     |
| Docker                   | Not found       |
| Podman                   | Not found       |
| containerd               | Not found       |
| runc                     | Not found       |
| crictl                   | Not found       |
| kubectl                  | Not found       |
| .NET executable          | Not found       |
| Redis server             | Not found       |
| RabbitMQ server          | Not found       |
| Kafka server launcher    | Not found       |
| perf                     | Not found       |
| dotnet-counters          | Not found       |

No Kubernetes cluster was contacted.

No container image was built or started.

The actual experiments use the existing Linux execution environment and its accessible cgroup accounting.

### **10.5 Actual cgroup discovery**

Observed process membership:

```plaintext
0::/
```

Observed mount information:

```plaintext
59 55 0:24 / /sys/fs/cgroup ro,nosuid,nodev,noexec,relatime - cgroup2 cgroup2 rw,nsdelegate
```

The process-visible cgroup filesystem is mounted read-only.

This provides an appropriate environment for read-only resource investigation.

### **10.6 Actual resource configuration**

CPU quota

# **4 CPUs**

400,000 / 100,000 µs

CPU affinity

# **5 CPUs**

Logical CPUs 0–4

Memory limit

# **4 GiB**

4,294,967,296 bytes

CPU weight

# **100**

Observed cgroup weight

Initial cgroup memory usage

**560.5 MiB / 4096 MiB**

Actual initial measurement: 587,702,272 bytes. This is cgroup-wide memory accounting, not the Python process's private memory.

The distinction between CPU affinity and CPU quota is visible in this environment.

Five logical CPUs are eligible for execution, while the observed cgroup quota represents four CPUs of aggregate bandwidth.

Applicable hidden ancestor or infrastructure constraints are not independently verified.

### **10.7 Actual numeric resource parser**

```python
def limit(s):
    if s is None or s == 'max':
        return None

    try:
        n = int(s)
        return n if n >= 0 else None

    except (ValueError, TypeError):
        return None
```

The numeric helper supports nonnegative integer values and the cgroups v2 `max` representation.

One limitation is that missing, malformed and unlimited values all map to `None`.

The structured report preserves the original raw file contents so those states remain distinguishable there.

### **10.8 Actual counter parser**

```python
def counters(s):
    out = {}

    for line in (s or '').splitlines():
        p = line.split()

        if (
            len(p) == 2
            and limit(p[1]) is not None
        ):
            out[p[0]] = int(p[1])

    return out
```

Example:

```python
raw = """
usage_usec 1200000
nr_periods 100
nr_throttled 5
"""

print(counters(raw))
```

Expected result:

```python
{
    "usage_usec": 1200000,
    "nr_periods": 100,
    "nr_throttled": 5
}
```

The parser is suitable for simple two-column counter files such as `cpu.stat` and `memory.events`.

It does not parse the more complex `io.stat` and PSI formats.

### **10.9 Actual counter delta calculation**

```python
def delta(a, b):
    return {
        k: (
            b[k] - v
            if k in b and b[k] >= v
            else None
        )
        for k, v in a.items()
    }
```

For:

```python
before = {
    "usage_usec": 1000000,
    "nr_throttled": 10
}

after = {
    "usage_usec": 1400000,
    "nr_throttled": 12
}
```

The result is:

```python
{
    "usage_usec": 400000,
    "nr_throttled": 2
}
```

A missing or decreasing counter produces `None` rather than a misleading negative resource consumption measurement.

This is appropriate for cumulative counters, not arbitrary gauges.

### **10.10 Actual CPU quota calculation**

```python
def quota(s):
    p = (s or '').split()

    if len(p) != 2:
        return None

    a, b = map(limit, p)

    return (
        a / b
        if a is not None and b
        else None
    )
```

Examples:

| Input           | Result |
| --------------- | ------ |
| `50000 100000`  | 0.5    |
| `200000 100000` | 2      |
| `400000 100000` | 4      |
| `max 100000`    | None   |
| `100000 0`      | None   |

### **10.11 Actual cgroup mount resolution**

The implementation does not blindly assume that every process's cgroup is located at `/sys/fs/cgroup`.

It combines `/proc/self/cgroup` with `/proc/self/mountinfo`.

```python
def locate(membership=None, mountinfo=None):
    membership = (
        read('/proc/self/cgroup')
        if membership is None
        else membership
    )

    mountinfo = (
        read('/proc/self/mountinfo')
        if mountinfo is None
        else mountinfo
    )

    paths = [
        line[3:]
        for line in (membership or '').splitlines()
        if line.startswith('0::')
    ]

    for line in (mountinfo or '').splitlines():
        left, sep, right = line.partition(' - ')
        p = left.split()

        if (
            sep
            and right.startswith('cgroup2 ')
            and len(p) >= 5
            and paths
        ):
            root, mount = p[3:5]

            if '\\' in root + mount:
                continue

            try:
                rel = Path(paths[0]).relative_to(root)
            except ValueError:
                continue

            if '..' not in rel.parts:
                return Path(mount) / rel

    return None
```

Limitations include escaped mount paths, multiple possible mount candidates, cgroups v1 and ancestor-limit traversal.

### **10.12 Actual resource snapshots**

The laboratory records:

```python
FILES = (
    'cpu.max',
    'cpu.weight',
    'cpu.stat',
    'cpuset.cpus.effective',
    'memory.current',
    'memory.max',
    'memory.high',
    'memory.events',
    'memory.stat',
    'memory.swap.max',
    'io.stat',
    'io.max',
    'cpu.pressure',
    'memory.pressure',
    'io.pressure',
    'pids.max'
)
```

Process-level observations include monotonic time, process CPU time, minor and major page faults and peak RSS.

The report also retains accessible `/proc/pressure` contents and namespace identifiers.

### **10.13 Resource accounting boundaries**

Cgroup deltas cannot automatically be attributed exclusively to the benchmark process.

## **11. Actual controlled resource performance experiments**

### **11.1 Experimental design**

Eighteen actual local workload trials were executed.

Each configuration was repeated three times.

| Case | Workload                            | Amount            |
| ---- | ----------------------------------- | ----------------- |
| A    | SHA-256 computation                 | 64 MiB processed  |
| B    | SHA-256 computation                 | 256 MiB processed |
| C    | Memory allocation and page touching | 4 MiB             |
| D    | Memory allocation and page touching | 16 MiB            |
| E    | Temporary file writes and fsync     | 4 MiB             |
| F    | Temporary file writes and fsync     | 16 MiB            |

The workloads are sequential and conservatively bounded.

No cgroup configuration was modified. No OOM condition was deliberately induced.

### **11.2 Actual CPU workload**

```python
h = hashlib.sha256()

block = b'x' * 1048576

for _ in range(n * 16):
    h.update(block)

check = h.hexdigest()
```

The CPU workload repeatedly hashes a 1 MiB input buffer.

For `n=4`, it processes 64 MiB.

For `n=16`, it processes 256 MiB.

It does not allocate a separate 256 MiB input buffer.

### **11.3 Actual memory workload**

```python
buf = bytearray(n * 1048576)

for i in range(0, len(buf), 4096):
    buf[i] = 1

check = sum(buf[::4096])
```

The workload allocates memory and touches one byte every 4,096 bytes.

Expected deterministic checksums:

| Allocation | Expected checksum |
| ---------- | ----------------- |
| 4 MiB      | 1,024             |
| 16 MiB     | 4,096             |

The number of observed minor page faults does not necessarily equal the number of touched positions because allocator reuse and operating-system memory behavior affect page mapping.

### **11.4 Actual I/O workload**

```python
with tempfile.TemporaryFile() as f:
    for _ in range(n):
        f.write(b'x' * 1048576)

    f.flush()
    os.fsync(f.fileno())

    check = f.tell()
```

The temporary file is automatically cleaned up.

The experiment includes buffered file writes and an explicit filesystem synchronization call.

It does not establish the underlying storage device's physical durability guarantees or independently measure raw device IOPS.

### **11.5 Actual elapsed-time results**

Median elapsed time

Median process CPU time

0 ms75 ms150 ms225 ms300 msCPU 64 MiBCPU 256 MiBMemory 4 MiBMemory 16 MiBI/O 4 MiBI/O 16 MiB

| Workload      | Median elapsed | Median CPU time | Median minor faults |
| ------------- | -------------- | --------------- | ------------------- |
| CPU 64 MiB    | 57.159 ms      | 57.161 ms       | 0                   |
| CPU 256 MiB   | 277.814 ms     | 270.412 ms      | 0                   |
| Memory 4 MiB  | 3.299 ms       | 2.585 ms        | 768                 |
| Memory 16 MiB | 6.140 ms       | 6.142 ms        | 3,072               |
| I/O 4 MiB     | 12.167 ms      | 3.741 ms        | 0                   |
| I/O 16 MiB    | 53.784 ms      | 28.275 ms       | 0                   |

The CPU and wall-clock snapshots are collected sequentially, not atomically. Small differences where CPU time slightly exceeds elapsed time are measurement-boundary artifacts and should not be overinterpreted.

### **11.6 CPU throughput analysis**

For the 64 MiB workload:

\\[ X=\frac{64}{0.057159} \approx1119.7\ MiB/s \\]

For the 256 MiB workload:

\\[ X=\frac{256}{0.277814} \approx921.5\ MiB/s \\]

0 MiB/s300 MiB/s600 MiB/s900 MiB/s1.2K MiB/s64 MiB256 MiB

The larger workload produced lower derived throughput.

Potential contributors include scheduling variability, CPU frequency behavior, competing execution and measurement overhead.

The experiment does not independently identify the cause.

### **11.7 Actual CPU throttling evidence**

Historical throttled periods at initial snapshot

# **61**

Additional throttled periods in recorded trials

# **0**

Historical CPU periods

# **11,451**

Actual controlled trials

# **18**

The initial cgroup counters included:

```plaintext
nr_periods 11451
nr_throttled 61
throttled_usec 3123757
```

The historical throttled-period ratio is approximately:

\\[ \frac{61}{11451}\times100 \approx0.533\\% \\]

These counters existed before the new experiments.

They cannot be attributed to the new BankPerf workload.

**No additional throttled periods were observed during the recorded trials.**

This is consistent with the conservative sequential workloads and observed four-CPU quota. It does not demonstrate performance under a restrictive CPU limit.

### **11.8 Actual memory accounting**

Initial cgroup memory categories included:

| Category              | Observed bytes | Approximate MiB |
| --------------------- | -------------- | --------------- |
| Anonymous memory      | 551,931,904    | 526.4           |
| File memory           | 5,095,424      | 4.9             |
| Kernel memory         | 29,880,320     | 28.5            |
| Current cgroup memory | 587,702,272    | 560.5           |

0 MiB150 MiB300 MiB450 MiB600 MiBAnonymousFileKernel

These categories are snapshots collected from kernel accounting files.

Some detailed `memory.stat` fields overlap or represent subcategories, so summing every field would produce incorrect results.

### **11.9 Page fault observations**

The median minor page-fault counts were:

- 768 for the 4 MiB memory workload.
- 3,072 for the 16 MiB memory workload.

The fourfold increase in workload size corresponded to a fourfold increase in observed median minor faults.

However, the observed counts were below the respective 1,024 and 4,096 touched positions.

Allocator behavior and page reuse may contribute to this difference. No page-level tracing was performed.

### **11.10 Actual I/O throughput**

For the 4 MiB temporary-file workload:

\\[ X=\frac{4}{0.012167}\approx328.8\ MiB/s \\]

For the 16 MiB workload:

\\[ X=\frac{16}{0.053784}\approx297.5\ MiB/s \\]

These are application-level effective write-and-sync rates.

They are not direct measurements of an isolated physical storage device.

The report retains actual per-device `io.stat` snapshots, but does not yet parse them into interval read/write byte and IOPS calculations.

### **11.11 CPU versus non-CPU elapsed time**

For the 16 MiB I/O workload:

\\[ T\_{elapsed}=53.784ms \\]

\\[ T\_{CPU}=28.275ms \\]

The approximate difference is:

\\[ T\_{difference}=25.509ms \\]

This difference can include blocking, scheduling delays, filesystem synchronization and measurement-boundary effects.

It should not be labeled exclusively as disk waiting time without additional tracing.

### **11.12 Actual measurement evidence**

| Evidence category            | Result        |
| ---------------------------- | ------------- |
| CPU computation              | Executed      |
| Memory allocation            | Executed      |
| Page touching                | Executed      |
| Temporary-file I/O           | Executed      |
| Filesystem synchronization   | Executed      |
| Process CPU measurement      | Executed      |
| Page-fault measurement       | Executed      |
| Cgroup CPU counter deltas    | Executed      |
| Cgroup memory event deltas   | Executed      |
| Raw I/O accounting snapshots | Captured      |
| Per-cgroup PSI               | Unavailable   |
| Actual quota modification    | Not performed |
| Actual OOM experiment        | Not performed |
| Kubernetes scheduling        | Not executed  |
| Kubernetes autoscaling       | Not executed  |

Download the complete structured resource measurement report

## **12. Scheduling simulation and deployment implementation**

### **12.1 Actual first-fit scheduling model**

```python
def schedule(nodes, pods):
    """
    First fit, integer millicores and MiB.
    Not the Kubernetes scheduler.
    """

    free = [list(x) for x in nodes]
    placement = []

    for cpu, mem in pods:
        if cpu <= 0 or mem <= 0:
            raise ValueError('positive requests')

        i = next(
            (
                i
                for i, (c, m) in enumerate(free)
                if c >= cpu and m >= mem
            ),
            None
        )

        placement.append(i)

        if i is not None:
            free[i][0] -= cpu
            free[i][1] -= mem

    return placement, free
```

### **12.2 Actual simulation result**

Input:

```python
nodes = [
    (2000, 4096),
    (2000, 4096)
]

pods = [
    (750, 1024)
] * 5

placement, remaining = schedule(nodes, pods)
```

Observed simulation output:

```python
placement = [0, 0, 1, 1, None]

remaining = [
    [500, 2048],
    [500, 2048]
]
```

**Node 0**

Pod 1

750m · 1024 MiB

Pod 2

750m · 1024 MiB

500m CPU remaining

**Node 1**

Pod 3

750m · 1024 MiB

Pod 4

750m · 1024 MiB

500m CPU remaining

**Pod 5 — Pending**

Requires 750m CPU and 1024 MiB

Both nodes retain 500m CPU. Neither has enough individually for the fifth pod.

The result demonstrates resource fragmentation.

The simulation does not implement Kubernetes scheduling plugins, preemption, affinities, scoring or topology constraints.

### **12.3 Actual autoscaling model**

```python
def scale(
    replicas,
    observed,
    target,
    minimum,
    maximum
):
    if (
        not all(
            math.isfinite(x)
            for x in (
                replicas,
                observed,
                target,
                minimum,
                maximum
            )
        )
        or replicas < 1
        or observed < 0
        or target <= 0
        or not 1 <= minimum <= maximum
    ):
        raise ValueError('bounds')

    return max(
        minimum,
        min(
            maximum,
            math.ceil(
                replicas * observed / target
            )
        )
    )
```

Actual executed simulation:

```python
scale(4, 90, 60, 2, 12)
```

Result:

```plaintext
6
```

The model implements bounded replica arithmetic only.

It does not reproduce Kubernetes reconciliation, missing-metric handling, stabilization or startup behavior.

### **12.4 Actual Dockerfile**

The package includes `deploy/Dockerfile`:

```dockerfile
FROM mcr.microsoft.com/dotnet/sdk:8.0 AS build

WORKDIR /src

COPY MicroLab/ ./

RUN sed -i \
    's|UseUrls("http://127.0.0.1:5087")|UseUrls("http://0.0.0.0:5087")|' \
    Program.cs \
    && dotnet publish -c Release -o /out

FROM mcr.microsoft.com/dotnet/aspnet:8.0

WORKDIR /app

COPY --from=build /out .

USER $APP_UID

EXPOSE 5087

ENTRYPOINT ["dotnet", "MicroLab.dll"]
```

The inherited MicroLab listens exclusively on loopback.

To permit pod-network traffic, the Dockerfile changes the listener address in the image build copy.

The original inherited source file remains byte-for-byte unchanged.

The internal dependency calls continue using loopback.

This is an educational packaging decision, not a production deployment architecture. The Dockerfile was not built in the current environment.

### **12.5 Actual Kubernetes Deployment**

```yaml
apiVersion: apps/v1
kind: Deployment

metadata:
  name: bankperf-micro

spec:
  replicas: 2

  selector:
    matchLabels:
      app: bankperf-micro

  template:
    metadata:
      labels:
        app: bankperf-micro

    spec:
      terminationGracePeriodSeconds: 30

      containers:
        - name: micro
          image: bankperf-micro:local
          imagePullPolicy: IfNotPresent

          ports:
            - containerPort: 5087

          resources:
            requests:
              cpu: 250m
              memory: 128Mi
            limits:
              cpu: "1"
              memory: 512Mi

          securityContext:
            runAsNonRoot: true
            allowPrivilegeEscalation: false
            capabilities:
              drop:
                - ALL

          startupProbe:
            tcpSocket:
              port: 5087
            periodSeconds: 2
            failureThreshold: 30

          readinessProbe:
            httpGet:
              path: /dep/0/0
              port: 5087
            periodSeconds: 5

          livenessProbe:
            tcpSocket:
              port: 5087
            periodSeconds: 10
```

The probes are compatible in intent with the inherited synthetic application's available endpoints.

They are not complete production health contracts.

The selected resource requests and limits are illustrative and have not been validated by managed workload measurements.

### **12.6 Actual Service**

```yaml
apiVersion: v1
kind: Service

metadata:
  name: bankperf-micro

spec:
  selector:
    app: bankperf-micro

  ports:
    - port: 80
      targetPort: 5087
```

The default Service type is ClusterIP.

### **12.7 Actual Horizontal Pod Autoscaler**

```yaml
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler

metadata:
  name: bankperf-micro

spec:
  scaleTargetRef:
    apiVersion: apps/v1
    kind: Deployment
    name: bankperf-micro

  minReplicas: 2
  maxReplicas: 8

  metrics:
    - type: Resource
      resource:
        name: cpu
        target:
          type: Utilization
          averageUtilization: 70

  behavior:
    scaleDown:
      stabilizationWindowSeconds: 300
```

This requires an appropriate Kubernetes resource metrics API.

The HPA configuration was not applied to a cluster.

### **12.8 Actual PodDisruptionBudget**

```yaml
apiVersion: policy/v1
kind: PodDisruptionBudget

metadata:
  name: bankperf-micro

spec:
  minAvailable: 1

  selector:
    matchLabels:
      app: bankperf-micro
```

A PodDisruptionBudget constrains certain voluntary disruptions.

It does not prevent node failure, OOM killing or every form of application unavailability.

### **12.9 Deployment architecture**

The application remains the inherited synthetic MicroLab.

It does not become a real banking payment system merely by being deployed into Kubernetes.

Download Kubernetes manifests · Download Dockerfile

## **13. Observability, diagnostics and practical laboratories**

### **13.1 Container observability stack**

Different telemetry sources answer different questions.

| Source             | Primary information                      |
| ------------------ | ---------------------------------------- |
| cgroups            | Actual resource accounting and limits    |
| cAdvisor           | Container resource metrics               |
| kube-state-metrics | Kubernetes object state                  |
| Metrics Server     | Resource metrics used by Kubernetes APIs |
| OpenTelemetry      | Application metrics and traces           |
| Node Exporter      | Node-level operating-system metrics      |
| Grafana            | Visualization and investigation          |

Metrics Server is not a complete long-term monitoring system.

### **13.2 CPU usage PromQL**

```promql
sum by (pod) (
  rate(
    container_cpu_usage_seconds_total{
      container="micro"
    }[5m]
  )
)
```

The result represents average CPU cores consumed over the selected interval, subject to the actual metric source and labels.

### **13.3 CPU throttling PromQL**

```promql
sum by (pod) (
  rate(
    container_cpu_cfs_throttled_periods_total{
      container="micro"
    }[5m]
  )
)
/
sum by (pod) (
  rate(
    container_cpu_cfs_periods_total{
      container="micro"
    }[5m]
  )
)
```

This calculates a throttled-period ratio.

Metric availability varies by environment and cgroup instrumentation.

The query requires appropriate handling of zero denominators and missing series in production dashboards.

### **13.4 Memory monitoring**

```promql
sum by (pod) (
  container_memory_working_set_bytes{
    container="micro"
  }
)
```

A container working-set metric is an approximation and should not be treated as identical to managed heap size or process RSS.

### **13.5 Kubernetes diagnostics**

```bash
kubectl get nodes -o wide

kubectl get pods -o wide

kubectl describe pod <pod-name>

kubectl describe node <node-name>

kubectl top pods --containers

kubectl top nodes

kubectl get hpa

kubectl describe hpa bankperf-micro
```

Investigate Kubernetes events:

```bash
kubectl get events \
  --sort-by=.metadata.creationTimestamp
```

Useful event categories include:

| Event or condition | Potential investigation            |
| ------------------ | ---------------------------------- |
| FailedScheduling   | Resource and placement constraints |
| OOMKilled          | Container memory boundary          |
| Evicted            | Node pressure                      |
| Unhealthy          | Probe failure                      |
| BackOff            | Repeated container startup failure |
| ImagePullBackOff   | Registry or image availability     |
| ScalingLimited     | Autoscaler bounds or policies      |

### **13.6 Runtime diagnostics**

On a node with authorized runtime access:

```bash
crictl pods

crictl ps

crictl stats

crictl inspect <container-id>
```

These commands were not executed because the runtime tools were unavailable.

### **13.7 Lab A — Reproduce BankPerf v0.14**

```bash
unzip bankperf_v14.zip -d bankperf_v14

cd bankperf_v14

python -m unittest discover -v

python container_lab.py > local-container.json
```

Use Python 3.11 or later on Linux.

### **13.8 Lab B — Inspect actual resource boundaries**

```bash
cat /proc/self/cgroup

grep cgroup /proc/self/mountinfo

cat /sys/fs/cgroup/cpu.max

cat /sys/fs/cgroup/cpu.weight

cat /sys/fs/cgroup/cpu.stat

cat /sys/fs/cgroup/memory.current

cat /sys/fs/cgroup/memory.max

cat /sys/fs/cgroup/memory.events
```

If the process belongs to a nested cgroup, resolve its actual path before interpreting these files.

### **13.9 Lab C — Compare CPU quota and affinity**

```python
import os

from container_lab import locate, read, quota

root = locate()

print("Affinity:", os.sched_getaffinity(0))

if root:
    raw = read(root / "cpu.max")

    print("CPU configuration:", raw)
    print("CPU bandwidth:", quota(raw))
```

This experiment is supported by the current Linux environment.

### **13.10 Lab D — Controlled resource experiments**

```python
from container_lab import workload

for kind in ("cpu", "memory", "io"):
    for n in (4, 16):
        result = workload(kind, n)

        print(
            kind,
            n,
            result["elapsed_s"],
            result["cpu_s"],
            result["faults"],
            result["cpu_delta"]
        )
```

The laboratory rejects workload sizes above its configured maximum of 16 units.

These bounds were selected for conservative local execution.

### **13.11 Lab E — Scheduling fragmentation**

```python
from container_lab import schedule

nodes = [
    (4000, 8192),
    (4000, 8192)
]

pods = [
    (1500, 2048)
] * 5

placement, remaining = schedule(nodes, pods)

print(placement)
print(remaining)
```

The modeled result is four placed pods and one pending pod.

This is a deterministic simulation, not a real Kubernetes scheduling event.

### **13.12 Lab F — Autoscaling capacity**

```python
from container_lab import scale

for utilization in (30, 60, 90, 120):
    replicas = scale(
        replicas=4,
        observed=utilization,
        target=60,
        minimum=2,
        maximum=12
    )

    print(utilization, replicas)
```

Expected model results:

| Utilization | Desired replicas |
| ----------- | ---------------- |
| 30%         | 2                |
| 60%         | 4                |
| 90%         | 6                |
| 120%        | 8                |

### **13.13 Lab G — Build the container image**

On a compatible development machine:

```bash
docker build \
  -f deploy/Dockerfile \
  -t bankperf-micro:local \
  .
```

Run an isolated local container:

```bash
docker run --rm \
  --cpus=1 \
  --memory=512m \
  -p 127.0.0.1:5087:5087 \
  bankperf-micro:local
```

From another terminal:

```bash
curl \
  'http://127.0.0.1:5087/aggregate/10?parallel=true'
```

Expected source-derived response:

```json
{
  "id": 10,
  "checksum": 93
}
```

This Docker laboratory is provided for reproduction but was not executed here.

### **13.14 Lab H — Controlled CPU limit comparison**

On an isolated machine, compare the same application under:

| Configuration | CPU limit | Memory limit |
| ------------- | --------- | ------------ |
| A             | 500m      | 512 MiB      |
| B             | 1 CPU     | 512 MiB      |
| C             | 2 CPUs    | 512 MiB      |
| D             | 4 CPUs    | 512 MiB      |

Keep request workload, image, payload size, connection policy and measurement duration consistent.

Capture:

- Validated goodput.
- Response latency distributions.
- CPU usage.
- Throttled periods.
- Thread-pool queue length.
- GC collections.
- Memory consumption.
- HTTP rejection rates.

This proposed experiment would establish stronger causal evidence about CPU quota effects than the current read-only resource laboratory.

### **13.15 Lab I — Kubernetes deployment**

Use a disposable development cluster with the locally built image available to its nodes.

```bash
kubectl config current-context

kubectl apply -f deploy/kubernetes.yaml

kubectl rollout status deployment/bankperf-micro

kubectl get pods -o wide

kubectl get hpa
```

Access the internal Service through a local port forward:

```bash
kubectl port-forward \
  service/bankperf-micro \
  5087:80
```

Cleanup:

```bash
kubectl delete -f deploy/kubernetes.yaml
```

Verify the cluster context before applying or deleting resources. Do not use these commands against a production banking cluster.

### **13.16 Complete regression evidence**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 135 tests in 26.083s

OK
```

Final regression:

```plaintext
----------------------------------------------------------------------
Ran 148 tests in 27.177s

OK
```

New regression coverage:

| Test             | Validated behavior                          |
| ---------------- | ------------------------------------------- |
| `test_limit`     | Unlimited and nonnegative resource values   |
| `test_missing`   | Missing resource files                      |
| `test_malformed` | Malformed counter rejection                 |
| `test_delta`     | Counter deltas, resets and missing counters |
| `test_quota`     | CPU quota calculations                      |
| `test_locate`    | Cgroup mount-path resolution                |
| `test_memory`    | Actual touched-memory checksum              |
| `test_io`        | Actual temporary-file byte count            |
| `test_cpu`       | Actual SHA-256 checksum                     |
| `test_bounds`    | Invalid workload rejection                  |
| `test_schedule`  | Resource placement constraints              |
| `test_scale`     | Bounded autoscaling arithmetic              |
| `test_snapshot`  | Unavailable cgroup handling                 |

**Complete regression passed**

**148/148**

135 inherited tests13 new tests

Supporting evidence: Inherited baseline · Complete regression · Reproduction instructions.

## **14. Enterprise banking container performance engineering**

### **14.1 Reference deployment architecture**

### **14.2 Payment service CPU throttling incident**

Illustrative incident:

| Metric                 | Before | During incident |
| ---------------------- | ------ | --------------- |
| Request rate           | 800/s  | 850/s           |
| CPU limit per pod      | 500m   | 500m            |
| Throttled-period ratio | 1%     | 48%             |
| API p99                | 80 ms  | 420 ms          |
| Database p99           | 15 ms  | 16 ms           |
| HTTP timeout rate      | 0.1%   | 4%              |

The database latency remains relatively stable while application throttling and response latency increase.

This suggests investigating application CPU demand and resource limits before changing database indexes or connection pools.

The numbers are illustrative, not BankPerf measurements.

### **14.3 Memory pressure and cascading failures**

Mitigation requires controlling outstanding work, not merely increasing replica counts.

### **14.4 Replica multiplication and database saturation**

Suppose a payment deployment has:

- Eight replicas.
- Maximum 50 database connections per replica.
- A database connection budget of 600.

Current potential connections:

\\[ 8(50)=400 \\]

If HPA increases replicas to 16:

\\[ 16(50)=800 \\]

The service can exceed its database connection budget by 200 connections.

Potential connections

Database connection budget

03507001K1.4K48121624

The autoscaler should operate within an end-to-end resource budget.

### **14.5 Banking capacity model**

iframe

### **14.6 Redis and cache saturation**

Scaling application pods increases the number of Redis clients and potentially the number of concurrent cache operations.

A cache outage can redirect demand toward the database.

The appropriate controls include per-service connection budgets, bounded fallback concurrency, cache-stampede protection and admission control.

Kubernetes autoscaling cannot repair an unbounded cache fallback design.

### **14.7 Messaging consumer scaling**

Suppose a Kafka topic has 12 partitions.

Increasing a single consumer group from 12 to 24 consumers does not ordinarily allow 24 consumers to simultaneously own those 12 partitions.

Additional consumers may remain idle.

Other constraints include:

| Constraint              | Performance implication                    |
| ----------------------- | ------------------------------------------ |
| Partition count         | Maximum useful partition-level parallelism |
| Ordering contract       | Limits concurrent processing               |
| Database capacity       | Limits durable completion throughput       |
| Consumer rebalancing    | Temporary processing disruption            |
| Message processing cost | Determines per-consumer capacity           |
| Idempotency             | Required for safe replay and redelivery    |

Queue-based autoscaling should incorporate these constraints.

### **14.8 Availability-zone placement**

Topology spread constraints can distribute application replicas across zones.

Illustrative configuration:

```yaml
topologySpreadConstraints:
  - maxSkew: 1
    topologyKey: topology.kubernetes.io/zone
    whenUnsatisfiable: DoNotSchedule
    labelSelector:
      matchLabels:
        app: payments
```

Strict topology constraints can improve failure-domain separation while also making scheduling more restrictive.

### **14.9 Capacity under zone failure**

Suppose a service has nine replicas evenly distributed across three zones.

Each replica provides 500 validated requests/s.

Normal capacity:

\\[ 9(500)=4500/s \\]

After losing one zone:

\\[ 6(500)=3000/s \\]

If normal offered traffic is 3,500 requests/s, the remaining replicas cannot sustain demand without overload protection or additional capacity.

High availability requires sufficient capacity after failure, not simply multiple replicas.

### **14.10 Rolling deployment performance**

During a rolling deployment:

New replicas may introduce:

- Cold JIT execution.
- Empty connection pools.
- EF Core model initialization.
- Cache misses.
- Increased database authentication activity.
- Temporary resource demand from overlapping replicas.

A rollout can therefore cause a performance incident even when the new application code is functionally correct.

### **14.11 Resource isolation for banking workloads**

| Workload              | Preferred isolation concern       |
| --------------------- | --------------------------------- |
| Payment authorization | Tail latency and CPU availability |
| Fraud evaluation      | CPU and memory variability        |
| Account inquiry       | Cache and database concurrency    |
| Settlement            | Durable processing throughput     |
| Reconciliation        | Batch CPU and storage demand      |
| Historical replay     | Strict resource and rate budgets  |
| Notification          | Independent failure containment   |

Use workload-specific resource budgets and, where justified, dedicated node pools.

Avoid allowing historical replay or reconciliation workloads to consume all resources required by real-time payments.

## **15. Production runbooks, engineering decisions and technical debt**

### **15.1 Runbook — CPU throttling**

| Step | Investigation                                          |
| ---- | ------------------------------------------------------ |
| 1    | Identify affected pods and endpoints                   |
| 2    | Compare CPU requests, limits and observed usage        |
| 3    | Measure throttled-period and throttled-time deltas     |
| 4    | Inspect node CPU contention                            |
| 5    | Correlate application latency and thread-pool behavior |
| 6    | Inspect GC CPU consumption                             |
| 7    | Determine whether workload demand changed              |
| 8    | Test bounded resource or application adjustments       |
| 9    | Verify goodput and downstream capacity                 |
| 10   | Confirm that the remediation preserves correctness     |

Do not assume that removing CPU limits is always appropriate. Resource isolation and workload interference must also be considered.

### **15.2 Runbook — OOMKilled container**

Investigate previous container logs:

```bash
kubectl logs <pod-name> --previous
```

A terminated process may no longer be available for memory-dump collection. Diagnostic preparation must precede incidents.

### **15.3 Runbook — pending pods**

| Investigation              | Purpose                               |
| -------------------------- | ------------------------------------- |
| Pod resource requests      | Determine required capacity           |
| Node allocatable resources | Determine placement capacity          |
| Taints and tolerations     | Determine node eligibility            |
| Affinity constraints       | Determine placement restrictions      |
| Topology spread            | Determine failure-domain requirements |
| PVC and volume topology    | Determine storage constraints         |
| Cluster autoscaler         | Determine provisioning status         |
| Quotas and admission       | Determine namespace restrictions      |

Do not reduce resource requests merely to make pods schedulable without checking actual workload requirements.

### **15.4 Runbook — HPA scales but latency worsens**

Horizontal scaling is effective only when the application replicas are a meaningful limiting resource.

### **15.5 Runbook — Kubernetes networking latency**

Investigate the request path in order:

| Boundary    | Diagnostic target                            |
| ----------- | -------------------------------------------- |
| Application | Serialization and connection management      |
| Pod         | CPU throttling and socket behavior           |
| DNS         | CoreDNS latency and failures                 |
| Service     | Endpoint availability and routing            |
| Node        | Conntrack, packet drops and CPU              |
| CNI         | Routing, encapsulation and policies          |
| Network     | RTT, retransmissions and congestion          |
| Destination | Admission, queues and application processing |

The connection-reuse anomaly from Lesson 71 remains unresolved. Kubernetes networking adds further variables and does not establish its cause.

### **15.6 Engineering decision matrix**

| Requirement                     | Candidate approach                  | Trade-off                         |
| ------------------------------- | ----------------------------------- | --------------------------------- |
| Predictable CPU allocation      | Appropriate requests and limits     | Potential unused capacity         |
| Low CPU jitter                  | CPU Manager and dedicated resources | Reduced placement flexibility     |
| Memory isolation                | Memory limits                       | OOM risk when undersized          |
| Memory pressure visibility      | PSI and memory events               | Kernel and telemetry availability |
| Deployment density              | Resource bin packing                | Contention and failure impact     |
| Failure-domain isolation        | Topology spread                     | Scheduling constraints            |
| Burst protection                | Admission and concurrency limits    | Rejections                        |
| Elastic API capacity            | HPA                                 | Scaling delay                     |
| Event-driven workloads          | KEDA                                | Broker and metric dependencies    |
| Resource right-sizing           | VPA                                 | Resize and HPA interactions       |
| Infrastructure elasticity       | Cluster autoscaling                 | Provisioning delay                |
| Durable storage                 | Appropriate CSI volumes             | Storage and topology constraints  |
| Safe deployment                 | Readiness and graceful shutdown     | Longer rollout duration           |
| Voluntary disruption protection | PDB                                 | Maintenance constraints           |
| Financial recovery              | Durable idempotency and outbox      | Additional transaction work       |

### **15.7 Architecture decision records**

Continuing from ADR-PERF-214:

| ADR          | Decision                                                               |
| ------------ | ---------------------------------------------------------------------- |
| ADR-PERF-215 | Extend the actual BankPerf v0.13 archive                               |
| ADR-PERF-216 | Preserve all 125 inherited files                                       |
| ADR-PERF-217 | Execute the inherited regression baseline                              |
| ADR-PERF-218 | Use read-only Linux resource discovery                                 |
| ADR-PERF-219 | Resolve cgroup v2 paths using process membership and mount information |
| ADR-PERF-220 | Preserve raw resource configuration values                             |
| ADR-PERF-221 | Distinguish process and cgroup accounting                              |
| ADR-PERF-222 | Reject invalid workload sizes                                          |
| ADR-PERF-223 | Bound memory allocation to 16 MiB of primary payload                   |
| ADR-PERF-224 | Bound temporary-file writes to 16 MiB                                  |
| ADR-PERF-225 | Use deterministic CPU and memory workloads                             |
| ADR-PERF-226 | Preserve cumulative-counter reset semantics                            |
| ADR-PERF-227 | Do not modify cgroup resource controls                                 |
| ADR-PERF-228 | Do not deliberately induce OOM conditions                              |
| ADR-PERF-229 | Separate scheduling simulation from actual Kubernetes                  |
| ADR-PERF-230 | Separate replica arithmetic from actual HPA                            |
| ADR-PERF-231 | Preserve inherited managed application source                          |
| ADR-PERF-232 | Adapt the listener only in the container build copy                    |
| ADR-PERF-233 | Provide non-root container configuration                               |
| ADR-PERF-234 | Record unavailable container and managed capabilities                  |

### **15.8 Risk register**

| Risk                                                 | Severity | Mitigation                                   |
| ---------------------------------------------------- | -------- | -------------------------------------------- |
| Financial transaction interrupted during termination | Critical | Durable operation identity and recovery      |
| Duplicate payment after restart                      | Critical | Transactional idempotency                    |
| Database saturation from replica multiplication      | Critical | Aggregate connection and workload budgets    |
| CPU throttling                                       | High     | Resource sizing and CPU-demand optimization  |
| Memory-limit termination                             | High     | Working-set budgeting and memory diagnostics |
| Cache fallback amplification                         | High     | Bounded fallback                             |
| Autoscaling oscillation                              | High     | Stabilization and appropriate metrics        |
| Node resource fragmentation                          | High     | Placement and capacity planning              |
| Zone failure capacity shortage                       | High     | Failure-mode capacity reservation            |
| Probe-driven restart storm                           | High     | Correct probe semantics                      |
| Unverified container configuration                   | High     | Isolated build and integration testing       |
| Misattributed cgroup counters                        | High     | Explicit measurement boundaries              |
| Storage durability assumptions                       | High     | Storage-specific validation                  |

### **15.9 Technical debt**

Continuing from PERF-TD407:

| ID         | Outstanding capability                                                |
| ---------- | --------------------------------------------------------------------- |
| PERF-TD408 | Resolve inherited managed compilation                                 |
| PERF-TD409 | Build and execute the MicroLab container image                        |
| PERF-TD410 | Validate actual OCI runtime behavior                                  |
| PERF-TD411 | Establish an isolated Kubernetes environment                          |
| PERF-TD412 | Validate Deployment and Service manifests                             |
| PERF-TD413 | Validate actual HPA behavior                                          |
| PERF-TD414 | Validate PodDisruptionBudget behavior                                 |
| PERF-TD415 | Implement cgroups v1 resource adapter                                 |
| PERF-TD416 | Support escaped cgroup mount paths                                    |
| PERF-TD417 | Traverse applicable ancestor resource limits                          |
| PERF-TD418 | Distinguish unlimited, missing and malformed numeric states           |
| PERF-TD419 | Parse per-device I/O counters                                         |
| PERF-TD420 | Calculate interval I/O throughput and IOPS                            |
| PERF-TD421 | Parse PSI stall counters                                              |
| PERF-TD422 | Calculate interval PSI pressure                                       |
| PERF-TD423 | Improve process memory accounting                                     |
| PERF-TD424 | Measure isolated per-container resource consumption                   |
| PERF-TD425 | Execute controlled CPU quota comparisons                              |
| PERF-TD426 | Execute controlled memory-pressure comparisons                        |
| PERF-TD427 | Measure CPU affinity and NUMA effects                                 |
| PERF-TD428 | Compare container filesystem and persistent-volume I/O                |
| PERF-TD429 | Measure image retrieval and startup latency                           |
| PERF-TD430 | Measure managed runtime container detection                           |
| PERF-TD431 | Compare GC configurations under CPU and memory limits                 |
| PERF-TD432 | Implement production-oriented health endpoints                        |
| PERF-TD433 | Implement application drain protocol                                  |
| PERF-TD434 | Validate financial recovery during shutdown                           |
| PERF-TD435 | Implement richer scheduling constraints                               |
| PERF-TD436 | Implement autoscaling stabilization simulation                        |
| PERF-TD437 | Model delayed scaling and backlog recovery                            |
| PERF-TD438 | Validate actual Kubernetes networking                                 |
| PERF-TD439 | Investigate CNI and service-routing overhead                          |
| PERF-TD440 | Resolve inherited HTTP connection-reuse anomaly                       |
| PERF-TD441 | Resolve inherited deadline overshoot                                  |
| PERF-TD442 | Validate Redis and distributed brokers                                |
| PERF-TD443 | Deploy Prometheus and Grafana monitoring                              |
| PERF-TD444 | Add actual OpenTelemetry instrumentation                              |
| PERF-TD445 | Add capability-detection and deployment-validation regressions        |
| PERF-TD446 | Add warm-up and randomized benchmark ordering                         |
| PERF-TD447 | Add statistically supported performance regression gates              |
| PERF-TD448 | Pin upstream source revisions and inspect actual implementation paths |

### **15.10 Explicit implementation limitations**

| Area                                | Actual status    |
| ----------------------------------- | ---------------- |
| Inherited package preservation      | Verified         |
| Complete Python regression          | 148 tests passed |
| Linux resource discovery            | Executed         |
| Cgroups v2 resource reading         | Executed         |
| CPU workload                        | Executed         |
| Memory workload                     | Executed         |
| Temporary-file I/O                  | Executed         |
| CPU counter deltas                  | Implemented      |
| Memory event deltas                 | Implemented      |
| Actual CPU throttling during trials | None observed    |
| Per-device I/O interval analysis    | Not implemented  |
| PSI interval analysis               | Not implemented  |
| Per-cgroup PSI                      | Unavailable      |
| Cgroups v1                          | Not implemented  |
| Ancestor resource-limit resolution  | Not implemented  |
| Docker image build                  | Unverified       |
| Kubernetes deployment               | Unverified       |
| Kubernetes scheduling               | Simulated only   |
| Kubernetes autoscaling              | Simulated only   |
| Managed execution                   | Unavailable      |
| Prometheus deployment               | Not executed     |
| Financial transaction effects       | Not implemented  |
| Upstream source checkout            | Not performed    |

I selected the workload sizes, three repetitions per configuration, scheduling algorithm, autoscaling model, .NET 8 image, Kubernetes resource requests and limits, probe settings and replica bounds for reproducibility. These choices were not supplied as production requirements and should not be treated as validated deployment recommendations.

The Dockerfile changes the inherited listener address only within its build copy. The Kubernetes configuration is untested, and the basic probes and termination grace period do not implement a complete application readiness or financial shutdown protocol.

The original requested scope is therefore partially implemented at the experimental level: actual local Linux resource measurements are complete, but actual container runtime, Kubernetes, managed-runtime and distributed infrastructure validation remain outstanding.

## **16. References, engineering summary and next milestone**

### **16.1 Technical references**

| Subject                    | Reference                                                                                                                                   |
| -------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------- |
| Linux cgroups v2           | [Kernel cgroups v2 documentation](https://docs.kernel.org/admin-guide/cgroup-v2.html?utm_source=chatgpt.com)                                |
| Pressure Stall Information | [Linux PSI documentation](https://docs.kernel.org/accounting/psi.html?utm_source=chatgpt.com)                                               |
| OverlayFS                  | [Linux OverlayFS documentation](https://docs.kernel.org/filesystems/overlayfs.html?utm_source=chatgpt.com)                                  |
| OCI                        | [Open Container Initiative](https://opencontainers.org/?utm_source=chatgpt.com)                                                             |
| containerd                 | [containerd documentation](https://containerd.io/?utm_source=chatgpt.com)                                                                   |
| Kubernetes architecture    | [Kubernetes components](https://kubernetes.io/docs/concepts/overview/components/?utm_source=chatgpt.com)                                    |
| Resource management        | [Kubernetes container resources](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/?utm_source=chatgpt.com)     |
| Scheduling                 | [Kubernetes scheduling framework](https://kubernetes.io/docs/concepts/scheduling-eviction/scheduling-framework/?utm_source=chatgpt.com)     |
| CPU Manager                | [Kubernetes CPU management policies](https://kubernetes.io/docs/tasks/administer-cluster/cpu-management-policies/?utm_source=chatgpt.com)   |
| Autoscaling                | [Horizontal Pod Autoscaling](https://kubernetes.io/docs/tasks/run-application/horizontal-pod-autoscale/?utm_source=chatgpt.com)             |
| Networking                 | [Kubernetes networking](https://kubernetes.io/docs/concepts/services-networking/?utm_source=chatgpt.com)                                    |
| Probes                     | [Kubernetes container probes](https://kubernetes.io/docs/concepts/configuration/liveness-readiness-startup-probes/?utm_source=chatgpt.com)  |
| Disruptions                | [Kubernetes disruptions](https://kubernetes.io/docs/concepts/workloads/pods/disruptions/?utm_source=chatgpt.com)                            |
| KEDA                       | [KEDA documentation](https://keda.sh/docs/?utm_source=chatgpt.com)                                                                          |
| .NET GC configuration      | [Microsoft GC runtime configuration](https://learn.microsoft.com/en-us/dotnet/core/runtime-config/garbage-collector?utm_source=chatgpt.com) |
| Prometheus                 | [Prometheus documentation](https://prometheus.io/docs/?utm_source=chatgpt.com)                                                              |
| OpenTelemetry              | [OpenTelemetry documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                        |

These references are provided for further study and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                   | Engineering implication                        |
| ------------------------------------------- | ---------------------------------------------- |
| Containers share a kernel                   | Host resource contention remains relevant      |
| Namespaces and cgroups differ               | Visibility is not resource allocation          |
| CPU affinity differs from quota             | Eligible CPUs are not guaranteed bandwidth     |
| CPU weight differs from limit               | Relative allocation is not a hard ceiling      |
| Memory accounting has multiple boundaries   | Heap, RSS and cgroup usage are different       |
| Resource requests influence scheduling      | Aggregate free resources may be fragmented     |
| CPU requests influence HPA                  | Configuration changes alter utilization ratios |
| Autoscaling introduces delay                | Admission control remains necessary            |
| Replica scaling multiplies dependencies     | Database and cache budgets must be coordinated |
| Health probes have different purposes       | Avoid unnecessary restart amplification        |
| Graceful shutdown is a correctness contract | Infrastructure timeouts alone are insufficient |
| Storage abstractions hide physical behavior | Validate latency and durability independently  |
| Cgroup counters can include other processes | Do not falsely attribute resource usage        |
| Simulation is not infrastructure evidence   | Label modeled and measured behavior separately |

### **16.3 BankPerf implementation evolution**

**BankPerf v0.1**

Lesson 59 — End-to-End Performance

10 tests

**BankPerf v0.2**

Lesson 60 — Operating System Performance

19 tests

**BankPerf v0.3**

Lesson 61 — CPU & Memory Performance

25 tests

**BankPerf v0.4**

Lesson 62 — Network Performance

35 tests

**BankPerf v0.5**

Lesson 63 — .NET Runtime & CLR

46 tests

**BankPerf v0.6**

Lesson 64 — .NET Garbage Collection

60 tests

**BankPerf v0.7**

Lesson 65 — Async/Await & Thread Pool

73 tests

**BankPerf v0.8**

Lesson 66 — ASP.NET Core Performance

81 tests

**BankPerf v0.9**

Lesson 67 — EF Core Performance

90 tests

**BankPerf v0.10**

Lesson 68 — ADO.NET & Connection Pooling

100 tests

**BankPerf v0.11**

Lesson 69 — Redis Performance

113 tests

**BankPerf v0.12**

Lesson 70 — Messaging Performance

125 tests

**BankPerf v0.13**

Lesson 71 — API & Microservices Performance

135 tests

**BankPerf v0.14**

Lesson 72 — Container & Kubernetes Performance

148 tests

**BankPerf v0.15 — Next**

Distributed Tracing & Profiling

### **16.4 Remaining Phase 05 lessons**

| Lesson | Topic                           | BankPerf |
| ------ | ------------------------------- | -------- |
| 73     | Distributed Tracing & Profiling | v0.15    |
| 74     | End-to-End Performance Capstone | v1.0     |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **69.23%**

72 of 104 lessons

Phase 05 coverage

# **87.50%**

14 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

14/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

32 lessons remaining. Curriculum coverage does not independently establish mastery.

# **Next lesson — Lesson 73: Distributed Tracing & Profiling**

Lesson 73 integrates observability across the entire application and infrastructure stack.

We will investigate how to reconstruct distributed execution, identify critical paths, attribute CPU and allocation costs, correlate database activity and distinguish actual bottlenecks from misleading aggregate metrics.

### **Proposed BankPerf v0.15 architecture**

### **Complete Lesson 73 prompt**

Start Lesson 73 — Distributed Tracing & Profiling.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include observability fundamentals, metrics, logs, traces, profiles, events, telemetry correlation, RED, USE, golden signals, service-level indicators, service-level objectives, observability architecture and performance investigation methodology.

Include distributed tracing fundamentals, traces, spans, trace IDs, span IDs, parent-child relationships, span links, span kinds, attributes, events, status, resource attributes, instrumentation scope, context propagation, W3C Trace Context, traceparent, tracestate, baggage and asynchronous context propagation.

Include OpenTelemetry architecture, API, SDK, instrumentation libraries, exporters, processors, samplers, OTLP, OpenTelemetry Collector, receivers, processors, connectors, exporters, batching, memory limiting, retry, telemetry backpressure and collector scaling.

Include head sampling, tail sampling, probability sampling, parent-based sampling, adaptive sampling, sampling bias, rare-event preservation, high-cardinality attributes, telemetry cost, sensitive-data redaction and banking compliance considerations.

Include distributed trace analysis, span trees, dependency graphs, critical-path analysis, inclusive time, exclusive time, overlapping spans, asynchronous fan-out, fan-in, queueing, clock skew, missing spans, orphan spans, incomplete traces, retries, duplicate attempts and trace reconstruction.

Include CPU profiling, sampling profilers, instrumentation profilers, wall-clock profiling, on-CPU profiling, off-CPU profiling, stack unwinding, symbol resolution, flame graphs, allocation profiling, heap profiling, memory retention, lock contention profiling, thread-pool profiling, GC profiling, I/O profiling and network profiling.

Include .NET Activity, ActivitySource, DiagnosticSource, DiagnosticListener, Meter, EventSource, EventPipe, ETW, dotnet-counters, dotnet-trace, dotnet-dump, dotnet-gcdump, PerfView, BenchmarkDotNet, OpenTelemetry .NET instrumentation and continuous profiling.

Include Linux perf, eBPF, uprobes, kprobes, tracepoints, scheduler events, process and cgroup resource attribution, CPU throttling correlation, PSI, page faults, storage latency, socket diagnostics and profiling inside containers and Kubernetes.

Include mathematical models for sampling probability, rare-event detection, sampling error, telemetry bandwidth, trace storage, cardinality growth, profiler overhead, CPU attribution, critical paths, exclusive span duration, interval union, clock skew and performance regression detection.

Correlate distributed tracing and profiling with Lessons 01–32 and 59–72, including SQL execution plans, cardinality estimation, database waits, operating-system scheduling, CPU caches, networking, CLR, garbage collection, async execution, ASP.NET Core, EF Core, ADO.NET, Redis, messaging, microservices, Linux cgroups and Kubernetes.

Implement BankPerf v0.14 to v0.15 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–72, unavailable Redis and distributed broker validation, the HTTP connection-reuse anomaly, deadline overshoot, incomplete cgroup resource accounting and unverified Docker and Kubernetes deployment.

Detect actual Python profiling capabilities, .NET SDK and runtime, EventPipe tools, perf, eBPF tooling, OpenTelemetry packages, collector availability, container runtime availability and Kubernetes access.

Implement a bounded distributed tracing laboratory using actual local HTTP dependency communication where supported. Generate and propagate trace and span identities, record parent-child relationships, operation identities, monotonic timing, status, retry attempts and validated business-result checksums.

Implement a trace analyzer that validates span identity uniqueness, parent relationships, missing parents, invalid intervals, cycles, overlapping child intervals, inclusive and exclusive duration, dependency attribution and critical-path calculations under explicitly documented assumptions.

Implement actual Python CPU profiling, allocation tracing and bounded resource-correlation experiments using supported standard-library capabilities. Clearly distinguish actual measured profiles from illustrative flame graphs and unavailable managed or native profiles.

Where compatible managed execution is available, implement and validate a .NET ActivitySource, Meter and OpenTelemetry laboratory using the inherited managed application. Otherwise provide reproducible managed source and configuration without fabricating compilation or execution evidence.

Provide representative OpenTelemetry Collector configuration, Prometheus queries, Grafana investigation guidance, trace backend integration and containerized observability configuration. Validate actual configurations only where compatible tooling is available.

Implement meaningful regression tests covering trace-context parsing, identifier validation, propagation, span relationships, missing spans, cycle detection, interval union, overlapping spans, exclusive duration, critical-path calculations, sampling behavior, profiling bounds, checksum validation, resource accounting, capability detection and inherited compatibility.

Execute the complete inherited and new regression suite. Preserve inherited files byte-for-byte unless a necessary compatibility change is explicitly documented.

Include representative OpenTelemetry, .NET runtime, ASP.NET Core, EventPipe, Linux perf and eBPF source-code investigation, architecture diagrams, trace waterfalls, flame graph explanations, mathematical calculations, Python and C# implementations, actual profiling evidence, production diagnostic commands and reproducible laboratories.

Include enterprise banking scenarios for payment latency, database query amplification, connection-pool exhaustion, GC pauses, thread-pool starvation, Redis fallback, message-processing lag, retry storms, CPU throttling, memory pressure, distributed transaction investigation, financial correctness, sensitive telemetry and incident forensics.

Include production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankPerf v0.15 source code, structured trace and profiling reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 73 — Distributed Tracing & Profiling&#x20;

**Lesson 72 completed at the curriculum level.** BankPerf v0.14 preserves all 125 inherited files, passes all 148 Python regression tests and records 18 actual Linux resource performance experiments.

The implementation establishes a reproducible foundation for cgroup-aware performance investigation. Actual container deployment, restrictive CPU-quota experiments, Kubernetes scheduling and autoscaling validation remain explicit engineering follow-up items.
