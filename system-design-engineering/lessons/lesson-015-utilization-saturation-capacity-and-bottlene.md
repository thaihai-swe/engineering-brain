# **Lesson 015 — Utilization, Saturation, Capacity and Bottlenecks**

# **1. Engineering Context and Motivation**

In Lessons 011–014, we established four fundamental dimensions of system performance:

- **Time:** how long an operation takes.
- **Throughput:** how much work a system completes per unit of time.
- **Latency:** how long an individual operation experiences the system.
- **Concurrency:** how much work remains outstanding at a particular moment.

However, these measurements do not independently explain why a system becomes slow, why throughput stops increasing, or why adding infrastructure sometimes fails to improve performance.

To answer those questions, we must understand the physical and logical resources that execute the workload.

Lesson 015 introduces the mathematical and architectural foundations of **resource capacity engineering**.

## **1.1. The fundamental system performance model**

Every operation consumes resources.

A banking transfer may consume application CPU, database CPU, network bandwidth, database connections, memory, account locks, transaction-log bandwidth and replication capacity.

Business workloadAPI requestsApplication CPU and memoryNetwork and dependencycallsDatabase connection poolDatabase CPULocks and latchesStorage I/OTransaction logReplicationMessage productionMessage consumers

Each resource has a finite capacity.

The system's sustainable throughput depends on whether every required resource can support the workload while preserving correctness and meeting performance objectives.

## **1.2. Why utilization alone is insufficient**

Consider five production systems.

| System | CPU utilization | Observed problem                    |
| ------ | --------------- | ----------------------------------- |
| A      | 95%             | High throughput, acceptable latency |
| B      | 25%             | Database connection exhaustion      |
| C      | 40%             | Account-level lock contention       |
| D      | 60%             | Storage latency and queue growth    |
| E      | 15%             | Thread-pool starvation              |

Only System A has obviously high CPU utilization, but all five require investigation.

Low CPU utilization does not prove that a system has spare end-to-end capacity.

High CPU utilization does not necessarily prove that a system is overloaded.

The distinction between **utilization, saturation, pressure and bottlenecks** is fundamental to senior performance engineering.

## **1.3. The capacity engineering mental model**

A capacity engineer must understand every layer of this model rather than simply monitor infrastructure utilization percentages.

# **2. Prerequisites and Learning Objectives**

## **2.1. Mathematical foundations from previous lessons**

| Previous lesson | Required concepts                                          |
| --------------- | ---------------------------------------------------------- |
| Lesson 011      | Time units, byte units, engineering calculations           |
| Lesson 012      | Response time, service time, waiting time                  |
| Lesson 013      | Throughput, goodput, RPS, TPS, QPS, IOPS                   |
| Lesson 014      | Concurrency, parallelism, Little's Law, resource occupancy |

We will reuse the following equations:

\\[ R=W+S \\]

\\[ L=XR \\]

\\[ N=X(R+Z) \\]

\\[ X=\frac{CompletedOperations}{ObservationTime} \\]

We will extend these into operational resource-capacity laws.

## **2.2. Learning objectives**

By the end of this lesson, you should understand how to calculate resource utilization from workload demand, derive throughput ceilings, identify bottlenecks across hardware and software boundaries, model mixed workloads, interpret saturation metrics, provision failure headroom and design controlled experiments that identify sustainable capacity.

We will also connect these principles to CPU scheduling, database internals, memory management, storage systems, network interfaces and enterprise banking architecture.

# **3. Terminology and Foundational Concepts**

## **3.1. Resource**

A resource is a finite physical or logical entity required to perform work.

| Physical resource  | Logical resource      |
| ------------------ | --------------------- |
| CPU core           | ThreadPool worker     |
| Physical memory    | Database connection   |
| SSD                | Semaphore permit      |
| Network interface  | Transaction lock      |
| Memory controller  | Message consumer slot |
| Storage controller | API admission slot    |

A logical resource can become exhausted even when its underlying physical resources remain underutilized.

## **3.2. Busy time and idle time**

For a single resource observed over interval \\(T\\):

\\[ T=B+I \\]

Where:

- \\(B\\) is busy time.
- \\(I\\) is idle time.
- \\(T\\) is total observation time.

For example, during a 10-second observation window, a CPU spends seven seconds executing work and three seconds idle.

\\[ B=7s,\qquad I=3s \\]

Utilization:

\\[ U=\frac{B}{T} \\]

\\[ U=\frac{7}{10}=70\\% \\]

## **3.3. Resource utilization**

Resource utilization measures the fraction of available resource capacity consumed during an observation interval.

\\[ \boxed{U=\frac{ConsumedCapacity}{AvailableCapacity}} \\]

Utilization is dimensionless.

It is commonly represented as a fraction between zero and one, or a percentage between 0% and 100%.

The precise definition depends on the resource.

| Resource          | Utilization interpretation                          |
| ----------------- | --------------------------------------------------- |
| CPU               | Fraction of available execution time consumed       |
| Memory            | Fraction of a defined memory budget occupied        |
| Connection pool   | Fraction of connection slots occupied               |
| Network           | Traffic rate relative to link capacity              |
| Storage bandwidth | Transferred bytes relative to sustainable bandwidth |
| Exclusive lock    | Fraction of time the lock is held                   |

These percentages are not directly interchangeable. Memory occupancy, for example, is fundamentally different from CPU busy time.

## **3.4. Resource occupancy**

Occupancy measures how many units of a resource are currently held or consumed.

Suppose a database connection pool has 100 connections, of which 35 are checked out.

\\[ Occupancy=35 \\]

\\[ U=\frac{35}{100}=35\\% \\]

Occupancy may be instantaneous, time-weighted, average or peak.

## **3.5. Saturation**

Saturation occurs when demand reaches or exceeds the resource's ability to provide additional service without waiting, rejection or other degradation.

Common indicators include runnable threads waiting for CPU, requests waiting for connections, storage requests accumulating, memory reclaim activity, lock waiters and network packet drops.

A resource may experience intermittent saturation even when its long-window average utilization is relatively low.

## **3.6. Resource pressure**

Pressure describes the impact of resource scarcity on workload progress.

For example, Linux Pressure Stall Information (PSI) measures time during which tasks experience stalls related to CPU, memory or I/O pressure.

Pressure is particularly useful when utilization does not adequately explain application latency.

## **3.7. Capacity terminology**

| Capacity type        | Definition                                              |
| -------------------- | ------------------------------------------------------- |
| Provisioned capacity | Infrastructure or resource units allocated              |
| Theoretical maximum  | Upper bound under ideal assumptions                     |
| Effective capacity   | Capacity available after real constraints and overhead  |
| Sustainable capacity | Workload supportable over time under defined objectives |
| Service capacity     | Rate at which a resource can complete its work          |
| Burst capacity       | Temporarily supportable workload                        |
| Failure capacity     | Capacity remaining after specified failures             |
| Spare capacity       | Capacity not currently consumed                         |
| Capacity headroom    | Reserved margin for growth, variability or failures     |

Consider a database theoretically capable of 10,000 transactions/s.

Its measured maximum may be 8,000 TPS, while its sustainable production capacity under a p99 latency objective may be only 6,000 TPS.

All three numbers can be correct.

## **3.8. Bottleneck**

A bottleneck is a resource or constraint that limits further improvement in the performance objective under the current workload and configuration.

A bottleneck may be:

- Physical: CPU, memory bandwidth, storage or network.
- Logical: locks, connection pools or concurrency permits.
- Architectural: a serialized workflow or hot partition.
- External: a third-party API quota.
- Operational: a latency SLO, cost budget or failure-headroom requirement.

A bottleneck is workload-dependent and may migrate after optimization.

# **4. Conceptual Mental Models**

## **4.1. Utilization versus saturation**

Busy resource

Idle resource

Waiting operation

Utilization answers:

> How much resource capacity is being consumed?

Saturation answers:

> Is additional work experiencing resource scarcity?

Pressure answers:

> How much is that scarcity delaying useful work?

## **4.2. Throughput, latency and saturation**

Normalized throughputNormalized latency

07014021028010%30%50%70%85%95%100%120%150%

Illustrative normalized saturation curves. The two series have different underlying physical units and are normalized only to illustrate their shapes.

At low load, throughput increases approximately linearly.

As the system approaches capacity, waiting time grows. Eventually throughput may plateau or decline because of coordination overhead, retries, memory pressure or excessive scheduling.

## **4.3. The weakest-resource principle**

Imagine a pipeline containing four processing stages.

If every business operation visits every stage exactly once:

\\[ X\_{system}\leq\min(6000,4000,2500,5000) \\]

\\[ \boxed{X\_{system}\leq2500/s} \\]

Optimizing the API from 6,000 to 12,000 operations/s does not increase this system's maximum throughput.

The database remains the limiting resource.

## **4.4. Average utilization can hide bursts**

Consider a resource that is completely busy for 100 ms and then idle for 900 ms.

Its one-second average utilization is:

\\[ U=\frac{100}{1000}=10\\% \\]

However, requests arriving during the busy interval may experience significant waiting.

This is why measurement interval, burst distribution and per-resource queue metrics matter.

# **5. Mathematical Foundations and Operational Performance Laws**

Operational analysis derives performance relationships from observable workload counts, elapsed times and resource consumption.

These laws are especially valuable because several do not require assumptions about exponential service times or Poisson arrivals.

## **5.1. Fundamental notation**

| Symbol    | Meaning                                | Unit                       |
| --------- | -------------------------------------- | -------------------------- |
| \\(T\\)   | Observation duration                   | seconds                    |
| \\(C_0\\) | Completed business operations          | operations                 |
| \\(C_k\\) | Completed visits to resource \\(k\\)   | visits                     |
| \\(B_k\\) | Aggregate resource busy time           | resource-seconds           |
| \\(m_k\\) | Number of equivalent resource units    | units                      |
| \\(X_0\\) | Business throughput                    | operations/s               |
| \\(X_k\\) | Resource throughput                    | visits/s                   |
| \\(V_k\\) | Resource visits per business operation | visits/operation           |
| \\(S_k\\) | Mean service demand per resource visit | resource-seconds/visit     |
| \\(D_k\\) | Resource demand per business operation | resource-seconds/operation |
| \\(U_k\\) | Mean normalized utilization            | dimensionless              |

## **5.2. Throughput law**

For an observation interval \\(T\\):

\\[ \boxed{X_0=\frac{C_0}{T}} \\]

If 120,000 API operations complete in 60 seconds:

\\[ X_0=\frac{120000}{60}=2000\ RPS \\]

## **5.3. Forced-flow law**

Define the average visit ratio:

\\[ V_k=\frac{C_k}{C_0} \\]

Resource throughput:

\\[ X_k=\frac{C_k}{T} \\]

Substitute:

\\[ X_k=\frac{C_k}{C_0}\frac{C_0}{T} \\]

Therefore:

\\[ \boxed{X_k=V_kX_0} \\]

Suppose each banking transfer generates five database statements and three events.

At 500 TPS:

\\[ X\_{SQL}=5(500)=2500\ statements/s \\]

\\[ X\_{events}=3(500)=1500\ events/s \\]

Retries, cache misses, fan-out and replication can all increase resource visit ratios.

The measurement must account for boundary effects and unfinished work when visits and business completions occur in different observation windows.

## **5.4. Service-demand law**

Mean resource service time per visit:

\\[ S_k=\frac{B_k}{C_k} \\]

Total resource demand per business operation:

\\[ D_k=\frac{B_k}{C_0} \\]

Substitute:

\\[ D_k= \frac{B_k}{C_k} \frac{C_k}{C_0} \\]

Therefore:

\\[ \boxed{D_k=V_kS_k} \\]

Example:

A business operation makes four database CPU-consuming visits, each requiring 0.75 ms of CPU time.

\\[ D\_{DB}=4(0.75)=3ms \\]

This is CPU demand, not necessarily database elapsed response time.

## **5.5. Utilization law**

For one resource unit:

\\[ U_k=\frac{B_k}{T} \\]

Using the service-demand definition:

\\[ B_k=C_0D_k \\]

Substitute:

\\[ U_k=\frac{C_0D_k}{T} \\]

Therefore:

\\[ \boxed{U_k=X_0D_k} \\]

For \\(m_k\\) equivalent resource units:

\\[ \boxed{U_k=\frac{X_0D_k}{m_k}} \\]

This is one of the most important equations in capacity engineering.

### **Worked example**

A service handles 3,000 RPS.

Each request consumes 2 ms of application CPU.

The deployment provides eight equivalent CPU cores.

Aggregate CPU demand:

\\[ 3000(0.002)=6\ CPU\text{-}seconds/s \\]

Normalized utilization:

\\[ U=\frac{6}{8}=75\\% \\]

The workload occupies an average of six CPU core-equivalents.

## **5.6. Service-demand estimation from measurements**

Rearranging the utilization law:

\\[ \boxed{D_k=\frac{m_kU_k}{X_0}} \\]

Suppose a database has eight effective cores, measured utilization of 60%, and throughput of 2,400 operations/s.

\\[ D\_{DB}=\frac{8(0.60)}{2400} \\]

\\[ \boxed{D\_{DB}=0.002s=2ms} \\]

If background activity consumes 0.8 core-equivalents:

\\[ D\_{foreground}= \frac{8(0.60)-0.8}{2400} \\]

\\[ D\_{foreground}=1.667ms \\]

Ignoring background activity can overestimate per-request resource demand.

## **5.7. Bottleneck law**

For a single resource:

\\[ U_k=X_0D_k \\]

Because sustainable utilization cannot exceed one:

\\[ X_0D_k\leq1 \\]

Therefore:

\\[ X_0\leq\frac{1}{D_k} \\]

For \\(m_k\\) equivalent units:

\\[ X_0\leq\frac{m_k}{D_k} \\]

Across all required resources:

\\[ \boxed{ X\_{max}\leq \min_k\left(\frac{m_k}{D_k}\right) } \\]

Equivalently:

\\[ \boxed{ X\_{max}\leq \frac{1}{\max_k(D_k/m_k)} } \\]

This is a theoretical resource-capacity bound, not a guarantee of achievable throughput.

It assumes that the specified demands and effective resource capacities remain applicable as workload increases.

## **5.8. Sustainable capacity with utilization targets**

Production systems generally need headroom.

Let \\(u_k^\*\\) be the selected utilization ceiling for resource \\(k\\).

Then:

\\[ \boxed{ X\_{planned}\leq \min_k\left(\frac{m_ku_k^\*}{D_k}\right) } \\]

For eight CPU cores, 2 ms CPU demand and a 70% target:

\\[ X\_{planned}\leq \frac{8(0.7)}{0.002} \\]

\\[ \boxed{X\_{planned}\leq2800\ RPS} \\]

The theoretical CPU ceiling is 4,000 RPS, but the selected planning ceiling is 2,800 RPS.

A utilization target such as 70% is an engineering assumption requiring validation, not a universal production standard.

## **5.9. Interactive utilization and capacity calculator**

Offered throughput

**3,000 RPS**

CPU demand per request

**2 ms**

Effective CPU cores

**8**

Background CPU demand

**0 cores**

Planning utilization target

**70%**

Required CPU utilization

# **75.00%**

Required core-equivalents

# **6.00**

Theoretical CPU throughput bound

# **4,000/s**

Planning throughput bound

# **2,800/s**

Cores required at target

# **9**

The workload fits the theoretical CPU capacity but exceeds the selected planning target.Constant per-request CPU demand and fixed background activity. Other resources and latency constraints are excluded.

## **5.10. Resource occupancy law**

From Little's Law:

\\[ L_k=X_kH_k \\]

Where \\(H_k\\) is the mean resource-holding duration.

For a database connection pool:

\\[ L\_{connections}=X\_{checkout}H\_{connection} \\]

If 1,000 connections are checked out per second and the mean holding duration is 30 ms:

\\[ L\_{connections}=1000(0.03)=30 \\]

For a 50-connection pool:

\\[ U\_{pool}=\frac{30}{50}=60\\% \\]

Unlike CPU service demand, connection-holding duration may include CPU execution, network waiting, lock waiting and other periods during which the connection remains occupied.

This distinction becomes critical when diagnosing database bottlenecks.

# **6. Internal Resource Architecture and Component Mechanisms**

## **6.1. Complete resource hierarchy**

A modern application consumes resources at multiple architectural layers.

Business operationsApplication runtimeThread pools and taskqueuesHeap and garbage collectorConnection poolsOperating system schedulerVirtual memory managerNetwork stackCPU cores and cachesPhysical memoryStorage subsystemNetwork interfaceMemory controllerStorage controller and SSD

A bottleneck can appear at any layer, including a software-imposed limit that prevents the hardware from being fully utilized.

## **6.2. CPU utilization**

CPU utilization measures the fraction of available processor time consumed during an observation interval.

For \\(m\\) equivalent cores:

\\[ U\_{CPU}=\frac{\sum\_{i=1}^{m}B_i}{mT} \\]

Suppose four cores are observed for ten seconds.

| Core  | Busy time | Utilization |
| ----- | --------- | ----------- |
| CPU 0 | 10 s      | 100%        |
| CPU 1 | 8 s       | 80%         |
| CPU 2 | 4 s       | 40%         |
| CPU 3 | 2 s       | 20%         |
| Total | 24 s      | 60%         |

CPU 0

100%

CPU 1

80%

CPU 2

40%

CPU 3

20%

Aggregate utilization

**60%**

Although aggregate utilization is only 60%, CPU 0 is fully occupied.

If a critical single-threaded operation depends on CPU 0, adding workload may increase its latency without significantly increasing aggregate CPU utilization.

## **6.3. Linux CPU accounting**

Linux exposes cumulative CPU-time categories through `/proc/stat`.

| Category     | Meaning                                                       |
| ------------ | ------------------------------------------------------------- |
| `user`       | Execution in user mode                                        |
| `nice`       | User-mode execution with adjusted scheduling priority         |
| `system`     | Kernel-mode execution                                         |
| `idle`       | Idle processor time                                           |
| `iowait`     | Accounting associated with idle time while I/O is outstanding |
| `irq`        | Hardware interrupt processing                                 |
| `softirq`    | Software interrupt processing                                 |
| `steal`      | Time taken by the hypervisor for other virtual execution      |
| `guest`      | Guest virtual CPU execution                                   |
| `guest_nice` | Adjusted-priority guest execution                             |

CPU utilization is calculated from differences between two samples, not from the cumulative values themselves.

For a conventional Linux busy-time calculation excluding idle and iowait:

\\[ U\_{busy}= 1-\frac{\Delta Idle+\Delta IOWait}{\Delta Total} \\]

Guest fields must not be added again when they are already included in user and nice accounting.

Important distinctions:

- Iowait is not CPU computation.
- Iowait is not a direct measurement of application I/O latency.
- Steal time indicates unavailable virtual CPU execution capacity.
- High system time may indicate networking, system calls, memory management or other kernel work.

## **6.4. CPU execution demand versus elapsed time**

Suppose a request experiences:

| Component                 | Duration |
| ------------------------- | -------- |
| Application CPU execution | 3 ms     |
| CPU scheduling delay      | 7 ms     |
| Database waiting          | 30 ms    |
| Network waiting           | 10 ms    |
| Total response time       | 50 ms    |

Its application CPU demand is 3 ms, not 50 ms.

At 2,000 RPS:

\\[ D\_{CPU,total}=2000(0.003)=6 \\]

The workload requires six CPU core-equivalents.

Meanwhile:

\\[ L\_{API}=2000(0.05)=100 \\]

There are 100 average outstanding requests but only six average CPU core-equivalents consumed.

## **6.5. CPU run queues and scheduling pressure**

Runnable threadsCPU run queueOS schedulerCPU core 1CPU core 2CPU core 3CPU core 4Completed CPU burst

A runnable thread is ready to execute but may not currently own a processor.

When runnable demand exceeds effective CPU capacity, scheduling delays increase.

Useful measurements include:

| Metric                      | Diagnostic meaning                   |
| --------------------------- | ------------------------------------ |
| Runnable tasks              | Demand for CPU execution             |
| Scheduler run-queue latency | Time runnable tasks wait             |
| Context switches/s          | Scheduling activity                  |
| CPU PSI                     | Time affected by CPU contention      |
| Per-core utilization        | Localized CPU pressure               |
| CPU throttling              | Enforcement of CPU allocation limits |

A large run queue combined with high CPU utilization is stronger evidence of CPU saturation than utilization alone.

## **6.6. Linux load average**

Linux load average represents an exponentially smoothed population of runnable tasks and tasks in certain uninterruptible sleep states.

It is commonly reported over 1-, 5- and 15-minute intervals.

For example:

```plaintext
load average: 12.4, 9.8, 7.2
```

On a machine with eight effective CPU cores, a load average of 12.4 warrants investigation.

However, it does not prove that 12.4 tasks are competing exclusively for CPU. Uninterruptible I/O-related waits can contribute.

Load average is not a CPU utilization percentage.

## **6.7. CPU quotas and container throttling**

A container may have access to many logical processors but receive a smaller aggregate CPU-time entitlement.

For Linux cgroup v2:

```plaintext
cpu.max

200000 100000
```

The first number is quota and the second is period, expressed in microseconds.

\\[ EffectiveCPUQuota= \frac{200000}{100000}=2 \\]

The container is entitled to approximately two CPU-seconds per second.

In this simplified example, four simultaneously executing threads consume 200 CPU-ms within 50 ms of wall-clock time. The group may then be throttled until quota becomes available.

Actual enforcement depends on kernel scheduling and cgroup configuration.

A container can therefore experience significant latency even when the physical host has idle CPU capacity.

# **7. Memory Utilization, Memory Pressure and Storage Internals**

## **7.1. Memory architecture**

Application objectsManaged heapNative allocationsThread stacksProcess virtual memoryResident physical pagesNonresident pagesPhysical RAMBacking storage or swapCPU caches

Memory capacity engineering requires distinguishing several different measurements.

| Metric              | Meaning                                                |
| ------------------- | ------------------------------------------------------ |
| Virtual memory size | Virtual address-space mappings                         |
| RSS                 | Resident physical pages attributed to a process        |
| Working set         | Pages actively needed over a relevant interval         |
| Committed memory    | Memory committed under the OS/runtime accounting model |
| Managed heap        | Runtime-managed object storage                         |
| Page cache          | Cached filesystem data                                 |
| Available memory    | Estimated memory available without severe reclaim      |
| Swap usage          | Pages stored in swap space                             |

These values should not be added indiscriminately because their accounting boundaries may overlap.

## **7.2. Memory occupancy versus memory pressure**

Suppose a server has 32 GiB RAM.

| Memory category              | Occupancy |
| ---------------------------- | --------- |
| Application processes        | 12 GiB    |
| Kernel and other allocations | 3 GiB     |
| Reclaimable filesystem cache | 13 GiB    |
| Free memory                  | 4 GiB     |

Raw occupied memory:

\\[ U=\frac{28}{32}=87.5\\% \\]

However, a substantial portion of the occupied memory is reclaimable cache.

This does not necessarily indicate memory pressure.

Better evidence includes reclaim activity, major page faults, swap-in/out, memory PSI, allocation stalls, GC pauses and out-of-memory events.

## **7.3. Working-set capacity**

For an application with a baseline working set \\(M_b\\), request concurrency \\(L\\), and mean retained memory per request \\(m_r\\):

\\[ M\_{working}\approx M_b+Lm_r \\]

For:

\\[ M_b=600MiB,\quad L=4000,\quad m_r=128KiB \\]

\\[ M\_{working}=600+500=1100MiB \\]

This model excludes additional caches, fragmentation, transient allocations and runtime headroom.

## **7.4. Paging and swapping**

When a process accesses a page that is not currently mapped into its accessible resident memory, a page fault occurs.

A minor fault can be resolved without reading the required page from backing storage. A major fault requires I/O to obtain it.

Memory accessPage available?Continue executionPage faultRequires backing storageI/O?Resolve minor faultMajor fault and I/O waitYesNoNoYes

Heavy memory pressure may trigger reclaim, swapping and additional storage I/O.

This can produce a feedback loop:

Memory pressureReclaim and pagingStorage pressureLonger request latencyMore in-flight requestsMore retained memory

This is one reason overload can become self-reinforcing.

## **7.5. Garbage collection pressure**

For a managed application:

\\[ AllocationRate=Xa \\]

Where \\(a\\) is the average allocated bytes per completed operation.

Suppose:

\\[ X=5000/s,\quad a=80KiB \\]

\\[ AllocationRate=400000KiB/s \\]

\\[ \boxed{AllocationRate=390.625MiB/s} \\]

Even when most objects are short-lived, the runtime must allocate and reclaim memory at a substantial rate.

Potential consequences include:

- More frequent garbage collections.
- Increased GC CPU demand.
- Stop-the-world pauses.
- Promotion of surviving objects.
- Large-object heap pressure.
- Increased retained memory.

Allocation rate is not the same as retained memory growth.

An application may allocate hundreds of MiB per second while maintaining a relatively stable heap.

## **7.6. Memory bandwidth saturation**

CPU performance may be limited by memory bandwidth rather than arithmetic execution capacity.

The introductory Roofline model expresses a computational throughput bound as:

\\[ \boxed{ P\leq\min(P\_{peak},B\_{memory}I) } \\]

Where:

- \\(P\_{peak}\\): peak computational throughput.
- \\(B\_{memory}\\): sustainable memory bandwidth.
- \\(I\\): arithmetic intensity, operations per byte transferred.

Suppose:

\\[ P\_{peak}=500GFLOPS \\]

\\[ B\_{memory}=50GB/s \\]

\\[ I=2FLOP/byte \\]

Then:

\\[ B\_{memory}I=100GFLOPS \\]

The workload is memory-bandwidth limited to approximately 100 GFLOPS under the model.

Adding arithmetic execution units does not eliminate the bandwidth constraint.

0 GFLOPS150 GFLOPS300 GFLOPS450 GFLOPS600 GFLOPS05101520

This concept will become especially important in Phase 03, when we investigate CPU caches, NUMA and hardware architecture.

## **7.7. Storage resource architecture**

Database queryDatabase buffer poolPage cached?Memory accessFile system and block layerStorage submission queueStorage controllerSSD channels and flashCompletion queueYesNo

Storage capacity is multidimensional.

A storage device may be limited by IOPS, byte throughput, queue depth, write endurance, latency, controller processing or cloud-provisioned limits.

## **7.8. IOPS and bandwidth relationship**

\\[ Bandwidth=IOPS\times MeanIOSize \\]

Suppose a device provides:

\\[ IOPS\_{max}=20000 \\]

\\[ Bandwidth\_{max}=500MiB/s \\]

For 8 KiB operations:

\\[ Bandwidth=20000(8KiB)=156.25MiB/s \\]

The IOPS limit is reached before the bandwidth limit.

For 64 KiB operations:

\\[ IOPS\_{bandwidth}= \frac{500MiB/s}{64KiB} \\]

\\[ IOPS\_{bandwidth}=8000/s \\]

The bandwidth limit is reached before the IOPS limit.

General capacity bound:

\\[ \boxed{ IOPS\_{effective}\leq \min\left( IOPS\_{max}, \frac{Bandwidth\_{max}}{MeanIOSize} \right) } \\]

## **7.9. Interactive storage bottleneck calculator**

Provisioned IOPS

**20,000**

Bandwidth

**500 MiB/s**

Average I/O size

**8 KiB**

Mean I/O response time

**2 ms**

Maximum outstanding I/O

**32**

Provisioned IOPS

**20,000 IOPS**

Bandwidth capacity

**64,000 IOPS**

Queue-depth/latency bound

**16,000 IOPS**

Modeled IOPS ceiling

# **16,000**

Corresponding bandwidth

# **125.0 MiB/s**

**Limiting constraint:** Queue-depth/latency bound

Assumes fixed mean I/O size and latency. Real device latency changes with queue depth, access pattern and read/write mixture.

## **7.10. Storage queue depth**

Applying Little's Law:

\\[ L\_{IO}=X\_{IO}R\_{IO} \\]

At 20,000 IOPS and 2 ms mean I/O response time:

\\[ L\_{IO}=20000(0.002)=40 \\]

Approximately 40 outstanding I/O operations are required on average.

If the application permits only eight outstanding operations:

\\[ X\_{IO}\leq\frac{8}{0.002}=4000/s \\]

Insufficient concurrency can prevent the application from exploiting provisioned storage capacity.

Excessive concurrency, however, can increase storage queueing latency.

## **7.11. Why disk busy percentage is insufficient**

A traditional disk busy-time metric may report 100% whenever at least one I/O is outstanding.

For a highly parallel NVMe device, this does not necessarily mean all internal service channels are saturated.

Investigate busy time together with:

| Metric                       | Purpose                       |
| ---------------------------- | ----------------------------- |
| Read/write IOPS              | Operation rate                |
| Read/write bandwidth         | Byte rate                     |
| Mean and tail latency        | Service degradation           |
| Outstanding I/O              | Resource occupancy            |
| Queueing duration            | Waiting pressure              |
| Provisioned-limit throttling | External capacity enforcement |
| Device errors                | Reliability degradation       |

# **8. Network, Database and Logical Resource Bottlenecks**

## **8.1. Network bandwidth utilization**

For a network link with capacity \\(C\\) bits/s and observed traffic \\(B\\) bits/s:

\\[ U\_{network}=\frac{B}{C} \\]

Suppose a 1 Gbit/s interface carries 600 Mbit/s:

\\[ U=60\\% \\]

For full-duplex Ethernet, transmit and receive capacity should normally be evaluated separately.

Do not automatically add inbound and outbound traffic and divide by a single-direction link capacity.

## **8.2. Packet-rate limitations**

A network can become packet-processing limited before reaching its byte-throughput ceiling.

Consider a 10 Gbit/s link and a device capable of processing two million packets/s.

For small packets, the packet-processing limit may dominate.

For Ethernet minimum-size frames, an illustrative wire-time calculation includes:

\\[ 64+8+12=84\ bytes \\]

This includes the minimum frame, preamble/start delimiter and interframe gap.

The theoretical packet rate is:

\\[ PPS=\frac{10^{10}}{84(8)} \\]

\\[ PPS\approx14.88\ million/s \\]

A device limited to two million packets/s cannot reach line rate using only minimum-size frames.

The relevant capacity dimensions include:

| Resource           | Possible bottleneck                |
| ------------------ | ---------------------------------- |
| NIC bandwidth      | Large transfers                    |
| Packet processing  | Small packets                      |
| CPU interrupts     | High packet rates                  |
| TLS computation    | Encryption/decryption              |
| Socket buffers     | Outstanding network data           |
| Connection tables  | Many simultaneous connections      |
| NAT/SNAT resources | Outbound connection exhaustion     |
| External quotas    | Provider-imposed throughput limits |

## **8.3. Database resource architecture**

Database requestConnection and sessionWorker schedulingParser and optimizerExecution operatorsBuffer poolLocks and latchesMemory grantsData storageTransaction logDurable log flushReplication transportReplica receive and apply

A database is not a single resource. It is a collection of interacting resource centers.

## **8.4. Database CPU saturation**

Typical CPU-intensive database operations include scans, joins, sorts, aggregations, expression evaluation, query compilation and decompression.

Database CPU demand can increase even when query throughput remains unchanged.

For example:

\\[ X=2000\ QPS \\]

Original CPU demand:

\\[ D=2ms/query \\]

\\[ CPU\_{required}=4\ cores \\]

After a query-plan regression:

\\[ D'=5ms/query \\]

\\[ CPU\_{required}'=10\ cores \\]

On an eight-core database, the original workload fits comfortably, while the regressed workload cannot be sustained.

The workload did not increase. Resource demand per operation increased.

## **8.5. Lock contention versus latch contention**

| Mechanism | Primary purpose                                 |
| --------- | ----------------------------------------------- |
| Lock      | Protect logical transactional consistency       |
| Latch     | Protect internal in-memory structures           |
| Mutex     | Provide mutual exclusion                        |
| Semaphore | Control access to a finite resource population  |
| Spinlock  | Short-duration synchronization through spinning |

Database locks may protect rows, keys, ranges or tables.

Latches may protect pages, buffer structures or other internal state.

A workload can experience severe lock or latch contention with low aggregate database CPU utilization.

## **8.6. Connection pool saturation**

Suppose:

\\[ P=100,\quad H=40ms \\]

The idealized connection-pool capacity is:

\\[ X\_{pool}\leq\frac{100}{0.04}=2500/s \\]

If database contention increases connection holding time to 200 ms:

\\[ X\_{pool}'\leq\frac{100}{0.2}=500/s \\]

0/s1.5K/s3K/s4.5K/s6K/s2065110155200

Increasing the connection pool may temporarily reduce application-side waiting while worsening database-side contention.

The correct intervention depends on why connections remain occupied.

## **8.7. Transaction-log bottlenecks**

A database using write-ahead logging generally requires appropriate log durability before acknowledging a durable commit.

Potential constraints include:

- Log-generation bandwidth.
- Log-device write latency.
- Durable flush rate.
- Group-commit efficiency.
- Log-buffer contention.
- Synchronous replication acknowledgment latency.

Suppose each transfer generates 12 KiB of transaction log and the log subsystem sustains 60 MiB/s.

\\[ X\_{log,bandwidth}\leq \frac{60(1024)}{12} \\]

\\[ X\_{log,bandwidth}\leq5120\ TPS \\]

However, assume durable flush latency is 2 ms and each flush commits an average of four transactions.

For a simplified single serialized flush path:

\\[ X\_{log,flush}\leq\frac{4}{0.002}=2000\ TPS \\]

The flush path becomes the tighter constraint.

Group-commit size and flush latency are workload-dependent, so these should be treated as conditional bounds.

## **8.8. Replication pressure**

Replication introduces several independent capacity boundaries.

Primary log generationLog senderNetworkReplica receive bufferReplica durable storageReplica apply workers

If log generation is 100 MiB/s but replica apply capacity is 80 MiB/s:

\\[ BacklogGrowth=100-80=20MiB/s \\]

After five minutes:

\\[ Backlog=20(300)=6000MiB \\]

\\[ Backlog\approx5.86GiB \\]

For asynchronous replication, this may increase replica lag and recovery exposure.

For synchronous replication, the effect on primary commits depends on the required acknowledgment stage: receipt, durable flush or apply.

## **8.9. Hot partitions and workload skew**

Suppose a database has four shards, each capable of 1,000 TPS.

Uniform traffic would suggest:

\\[ X\_{aggregate}\leq4000\ TPS \\]

But suppose traffic distribution is:

| Shard   | Traffic share |
| ------- | ------------- |
| Shard 1 | 50%           |
| Shard 2 | 20%           |
| Shard 3 | 20%           |
| Shard 4 | 10%           |

Shard 1 limits total throughput:

\\[ 0.5X\leq1000 \\]

\\[ \boxed{X\leq2000\ TPS} \\]

At 2,000 TPS:

Shard 1

1000 / 1,000 TPS

Shard 2

400 / 1,000 TPS

Shard 3

400 / 1,000 TPS

Shard 4

200 / 1,000 TPS

Aggregate provisioned capacity is 4,000 TPS, but effective capacity for this workload distribution is only 2,000 TPS.

# **9. Queueing Models and Nonlinear Saturation**

## **9.1. Why waiting time grows nonlinearly**

A resource needs spare capacity to absorb variation in arrivals and service times.

At low utilization, idle periods absorb temporary bursts.

Near saturation, those idle periods become rare, and waiting work accumulates.

The classical M/M/1 queue provides an introductory mathematical model.

## **9.2. M/M/1 assumptions**

The model assumes Poisson arrivals, exponentially distributed service durations, one server, an unlimited waiting buffer and a stable arrival rate below service capacity.

Let:

\\[ \lambda=ArrivalRate \\]

\\[ \mu=ServiceRate \\]

\\[ \rho=\frac{\lambda}{\mu} \\]

Steady state requires:

\\[ \rho<1 \\]

## **9.3. Deriving the stationary population**

For the birth-death process, adjacent states satisfy:

\\[ \lambda P_n=\mu P\_{n+1} \\]

Therefore:

\\[ P\_{n+1}=\rho P_n \\]

Recursively:

\\[ P_n=\rho^nP_0 \\]

Because all state probabilities sum to one:

\\[ \sum\_{n=0}^{\infty}P_n=1 \\]

\\[ P_0\sum\_{n=0}^{\infty}\rho^n=1 \\]

Using the geometric series:

\\[ P_0\frac{1}{1-\rho}=1 \\]

Thus:

\\[ P_0=1-\rho \\]

And:

\\[ \boxed{P_n=(1-\rho)\rho^n} \\]

## **9.4. Deriving mean population**

\\[ L=\sum\_{n=0}^{\infty}nP_n \\]

Substitute:

\\[ L=(1-\rho)\sum\_{n=0}^{\infty}n\rho^n \\]

Using:

\\[ \sum\_{n=0}^{\infty}n\rho^n= \frac{\rho}{(1-\rho)^2} \\]

Therefore:

\\[ \boxed{L=\frac{\rho}{1-\rho}} \\]

## **9.5. Deriving mean response time**

From Little's Law:

\\[ L=\lambda R \\]

\\[ R=\frac{L}{\lambda} \\]

Substitute:

\\[ R=\frac{\rho}{\lambda(1-\rho)} \\]

Since:

\\[ \rho=\frac{\lambda}{\mu} \\]

We obtain:

\\[ \boxed{R=\frac{1}{\mu-\lambda}} \\]

If mean service time is:

\\[ S=\frac{1}{\mu} \\]

Then:

\\[ \boxed{R=\frac{S}{1-\rho}} \\]

Mean queue waiting time:

\\[ W_q=R-S \\]

\\[ \boxed{W_q=\frac{\rho S}{1-\rho}} \\]

## **9.6. Latency amplification near saturation**

Assume mean service time of 10 ms.

| Utilization | Mean response time | Amplification |
| ----------- | ------------------ | ------------- |
| 10%         | 11.11 ms           | 1.11×         |
| 50%         | 20 ms              | 2×            |
| 70%         | 33.33 ms           | 3.33×         |
| 80%         | 50 ms              | 5×            |
| 90%         | 100 ms             | 10×           |
| 95%         | 200 ms             | 20×           |
| 99%         | 1,000 ms           | 100×          |

0 ms300 ms600 ms900 ms1.2K ms1035608599

This is why a small increase in utilization near saturation can produce a disproportionately large increase in latency.

## **9.7. Tail latency in the M/M/1 model**

Under the classical FCFS M/M/1 assumptions, stationary response time has the distribution:

\\[ P(R\leq t)=1-e^{-(\mu-\lambda)t} \\]

The \\(p\\)-quantile is:

\\[ \boxed{ R_p=\frac{-\ln(1-p)}{\mu-\lambda} } \\]

For p99:

\\[ R\_{99}=\frac{\ln(100)}{\mu-\lambda} \\]

At 90% utilization and 10 ms mean service time:

\\[ \mu=100/s,\quad\lambda=90/s \\]

\\[ R\_{99}=\frac{4.60517}{10} \\]

\\[ R\_{99}\approx460.52ms \\]

Even though mean service time is only 10 ms, queueing creates a much larger tail.

## **9.8. Interactive saturation and queueing calculator**

Mean service duration

**10 ms**

Offered utilization

**80%**

Service capacity

# **100.0/s**

Arrival rate

# **80.0/s**

Mean response time

# **50.0 ms**

Modeled p99 response time

# **230.3 ms**

Mean queue population

# **3.20**

Latency amplification

# **5.00×**

Classical M/M/1 analytical model. Not a general prediction for multicore applications or production databases.

## **9.9. Service-time variability and Kingman's approximation**

Mean utilization alone does not determine queueing latency.

For a stable G/G/1 queue, Kingman's approximation is:

\\[ \boxed{ W_q\approx \frac{\rho}{1-\rho} \frac{C_a^2+C_s^2}{2}S } \\]

Where:

\\[ C_a=\frac{\sigma\_{interarrival}}{\mu\_{interarrival}} \\]

\\[ C_s=\frac{\sigma\_{service}}{\mu\_{service}} \\]

These are coefficients of variation.

Assume:

\\[ \rho=0.8,\quad S=10ms \\]

| Arrival variability \\(C_a\\) | Service variability \\(C_s\\) | Approximate queue wait |
| ----------------------------- | ----------------------------- | ---------------------- |
| 0.5                           | 0.5                           | 10 ms                  |
| 1.0                           | 1.0                           | 40 ms                  |
| 1.0                           | 2.0                           | 100 ms                 |
| 2.0                           | 2.0                           | 160 ms                 |

All four workloads have the same mean utilization and service demand, but their waiting times differ substantially.

This explains why bursty traffic and highly variable database queries require more headroom.

# **10. Multi-Class Workloads and Capacity Regions**

## **10.1. Why single-workload models are insufficient**

An enterprise banking system processes different operation classes.

A balance inquiry, transaction-history query and financial transfer do not consume equal resource quantities.

Capacity engineering therefore requires a resource-demand matrix.

## **10.2. Multi-class utilization law**

Let:

- \\(X_c\\): throughput of workload class \\(c\\).
- \\(D\_{kc}\\): demand at resource \\(k\\) per class-\\(c\\) operation.
- \\(m_k\\): effective capacity of resource \\(k\\).

Then:

\\[ \boxed{ U_k=\frac{\sum_cX_cD\_{kc}}{m_k} } \\]

With background demand \\(b_k\\):

\\[ \boxed{ U_k=\frac{b_k+\sum_cX_cD\_{kc}}{m_k} } \\]

## **10.3. Example resource-demand matrix**

| Resource                | Balance inquiry | History query | Transfer |
| ----------------------- | --------------- | ------------- | -------- |
| Application CPU         | 1 ms            | 3 ms          | 5 ms     |
| Database CPU            | 0.8 ms          | 2.5 ms        | 9 ms     |
| DB connection occupancy | 4 ms            | 15 ms         | 35 ms    |
| Physical data I/O       | 1               | 8             | 6        |
| Transaction log         | 0 KiB           | 0 KiB         | 12 KiB   |

These are illustrative service demands.

For a resource such as storage IOPS, the equivalent constraint is:

\\[ \sum_c X_cV\_{IO,c}\leq C\_{IOPS} \\]

The units must match the capacity dimension.

## **10.4. Capacity region**

A capacity region describes the combinations of workload throughputs that satisfy all modeled resource constraints.

For two workload classes, reads \\(x\\) and writes \\(y\\), assume:

\\[ 0.001x+0.004y\leq4 \\]

\\[ 0.002x+0.008y\leq6 \\]

\\[ 0.002x+0.020y\leq10 \\]

These represent application CPU, database CPU and connection occupancy constraints.

Rearrange:

\\[ x+4y\leq4000 \\]

\\[ x+4y\leq3000 \\]

\\[ x+10y\leq5000 \\]

With:

\\[ x\geq0,\quad y\geq0 \\]

The feasible region is the intersection of these inequalities.

App CPU

DB CPU

Connections

Feasible region

Read throughput

**1,500/s**

Write throughput

**300/s**

Application CPU

67.5%

Database CPU

90.0%

Connections

90.0%

**The selected workload satisfies all three modeled capacity constraints.**

Linear capacity region with constant service demands. Latency, workload variability and failure headroom are not included.

## **10.5. Fixed workload mixture**

Let the total throughput be \\(X\\), and workload proportions be \\(p_c\\).

\\[ X_c=p_cX \\]

Then:

\\[ U_k= \frac{X\sum_cp_cD\_{kc}}{m_k} \\]

Define weighted mean demand:

\\[ \bar D_k=\sum_cp_cD\_{kc} \\]

The fixed-mixture capacity bound becomes:

\\[ \boxed{ X\_{max}\leq \min_k\frac{m_k}{\bar D_k} } \\]

If the workload mixture changes, the capacity bound changes even if total RPS remains constant.

This is particularly important for banking systems during salary-payment days, statement-generation periods and financial settlement windows.

# **11. Bottleneck Identification, Migration and Optimization**

## **11.1. Bottleneck identification**

A useful investigation sequence is:

Observe latency orthroughput degradationIdentify affected workloadTrace critical execution pathMeasure resource utilizationMeasure waiting andsaturationEstimate per-operationresource demandCalculate capacity boundsForm bottleneck hypothesisControlled resourceinterventionPerformance improves?Evidence supportshypothesisInvestigate alternativeconstraintsIdentify next bottleneckYesNo

Correlation is useful, but intervention provides stronger evidence.

If CPU utilization is high and doubling CPU capacity improves throughput while other conditions remain controlled, the CPU-bottleneck hypothesis gains support.

If performance does not improve, investigate serialization, external limits or other resources.

## **11.2. Bottleneck migration**

Consider a service with four resource constraints.

| Resource        | Initial throughput bound |
| --------------- | ------------------------ |
| Application CPU | 6,000/s                  |
| Database CPU    | 2,500/s                  |
| Storage IOPS    | 3,500/s                  |
| Transaction log | 5,000/s                  |

Initial system bound:

\\[ X\_{max}\leq2500/s \\]

Suppose database optimization halves CPU demand.

New database capacity:

\\[ X\_{DB}'=5000/s \\]

The storage subsystem now limits throughput:

\\[ X\_{max}'\leq3500/s \\]

After storage optimization raises its bound to 7,000/s:

\\[ X\_{max}''\leq5000/s \\]

Database CPU and transaction-log capacity become joint limiting constraints.

Application capacity multiplier

**1.0×**

Database capacity multiplier

**1.0×**

Storage capacity multiplier

**1.0×**

Log capacity multiplier

**1.0×**

Application CPU

6,000/s

Database CPU

2,500/s

Storage

3,500/s

Transaction log

5,000/s

System throughput bound

# **2,500/s**

**Current bottleneck:** Database CPU

Independent fixed-capacity model. Optimizing a resource that is not limiting throughput does not change this bound.

## **11.3. Optimization through demand reduction**

Capacity can be improved without increasing infrastructure.

From:

\\[ X\_{max}=\frac{m}{D} \\]

If demand decreases by fraction \\(r\\):

\\[ D'=D(1-r) \\]

Then:

\\[ \frac{X\_{max}'}{X\_{max}}= \frac{1}{1-r} \\]

| Demand reduction | Theoretical resource capacity increase |
| ---------------- | -------------------------------------- |
| 10%              | 11.11%                                 |
| 20%              | 25%                                    |
| 30%              | 42.86%                                 |
| 50%              | 100%                                   |
| 75%              | 300%                                   |

These improvements apply to the optimized resource's capacity, not necessarily the entire system.

## **11.4. Architectural alternatives**

| Optimization      | Resource demand affected       | Possible trade-off              |
| ----------------- | ------------------------------ | ------------------------------- |
| Query indexing    | CPU and storage I/O            | Additional write amplification  |
| Caching           | Database visits and CPU        | Staleness and invalidation      |
| Compression       | Storage and network bytes      | CPU consumption                 |
| Batching          | Fixed per-operation overhead   | Additional waiting latency      |
| Asynchronous I/O  | Thread occupancy               | Downstream concurrency pressure |
| Partitioning      | Serialized resource contention | Distributed coordination        |
| Read replicas     | Primary read demand            | Replication lag                 |
| Denormalization   | Read-time computation          | Write complexity                |
| Connection reuse  | Establishment overhead         | Connection occupancy management |
| Admission control | Offered resource demand        | Rejections or deferred work     |

An optimization can reduce one resource demand while increasing another.

That is why capacity analysis must be multidimensional.

# **12. Capacity Planning, Headroom and Failure-Domain Engineering**

## **12.1. Capacity headroom**

Let:

\\[ C=AvailableCapacity \\]

\\[ D=CurrentDemand \\]

Spare capacity:

\\[ C\_{spare}=C-D \\]

Headroom as a fraction of provisioned capacity:

\\[ \boxed{H=1-\frac{D}{C}} \\]

For eight cores consuming six core-equivalents:

\\[ H=1-\frac{6}{8}=25\\% \\]

However, growth relative to current demand is:

\\[ G=\frac{C-D}{D} \\]

\\[ G=\frac{2}{6}=33.33\\% \\]

A system with 25% capacity headroom can theoretically support 33.33% more demand, assuming unchanged resource demand per operation.

The denominator matters.

## **12.2. Required capacity for forecast growth**

Suppose:

- Current throughput: 4,000 RPS.
- Expected growth: 30%.
- CPU demand: 2 ms/request.
- Target utilization: 70%.

Forecast throughput:

\\[ X_f=4000(1.3)=5200/s \\]

CPU demand:

\\[ D_f=5200(0.002)=10.4 \\]

Required effective cores:

\\[ m\geq\frac{10.4}{0.7} \\]

\\[ \boxed{m\geq15\ cores} \\]

If instances provide four equivalent cores each, at least four instances are required before considering failure headroom.

## **12.3. N+1 provisioning**

Suppose each instance provides capacity \\(c\\), there are \\(n\\) instances, and the system must tolerate one instance failure.

Remaining capacity:

\\[ C\_{failure}=(n-1)c \\]

For demand \\(D\\) and failure-mode utilization target \\(u_f\\):

\\[ D\leq(n-1)cu_f \\]

Therefore:

\\[ \boxed{ n\geq1+\left\lceil\frac{D}{cu_f}\right\rceil } \\]

Example:

\\[ D=10.4,\quad c=4,\quad u_f=0.8 \\]

\\[ n\geq1+\left\lceil\frac{10.4}{3.2}\right\rceil \\]

\\[ \boxed{n\geq5\ instances} \\]

Normal utilization:

\\[ U\_{normal}=\frac{10.4}{20}=52\\% \\]

After losing one instance:

\\[ U\_{failure}=\frac{10.4}{16}=65\\% \\]

## **12.4. Interactive failure-capacity planner**

Forecast CPU demand

**10.4 cores**

Effective cores per instance

**4**

Normal utilization ceiling

**70%**

Failure-mode utilization ceiling

**80%**

Simultaneous instance failures

**1**

Minimum modeled deployment

# **5 instances**

Normal utilization

# **52.0%**

Utilization after failure

# **65.0%**

Assumes homogeneous instances, balanced routing and unchanged demand. Shared dependencies and correlated failure domains require separate modeling.

## **12.5. Failure domains**

N+1 instances do not guarantee availability if all instances share one failure domain.

Regional load balancerAvailability Zone AAvailability Zone BAvailability Zone CApplication instancesApplication instancesApplication instancesDatabase architecture

For zone-level resilience, calculate remaining capacity after losing the largest relevant zone.

\\[ C\_{surviving}=C\_{total}-C\_{largest\ zone} \\]

The same principle applies to racks, clusters, database replicas and regions.

## **12.6. Overprovisioning versus underprovisioning**

| Condition                           | Consequence                             |
| ----------------------------------- | --------------------------------------- |
| Underprovisioned                    | High latency, rejection, saturation     |
| Exactly provisioned for mean demand | Insufficient burst and failure headroom |
| Deliberately overprovisioned        | Reliability margin at additional cost   |
| Excessively overprovisioned         | Unnecessary infrastructure expense      |

Capacity planning is a constrained optimization problem.

\\[ \min Cost(Configuration) \\]

Subject to:

\\[ Goodput\geq BusinessTarget \\]

\\[ R\_{p99}\leq LatencySLO \\]

\\[ Availability\geq AvailabilitySLO \\]

\\[ Correctness=true \\]

And all required failure-capacity constraints.

# **13. Reliability, Overload Protection and Resource Isolation**

## **13.1. Offered demand versus admitted demand**

Define:

\\[ \lambda_o=OfferedArrivalRate \\]

\\[ \lambda_a=AdmittedArrivalRate \\]

\\[ \mu=CompletionCapacity \\]

For stable operation, admitted demand must remain within sustainable capacity over the relevant period.

If:

\\[ \lambda_o>\mu \\]

The system must eventually reject, defer, shed or reduce some offered work.

Otherwise, backlog grows.

## **13.2. Overload feedback loop**

Resource saturationLonger response timesMore outstanding requestsHigher memory andconnection occupancyTimeoutsClient retriesAdditional offered workload

Retries can transform a moderate capacity deficit into a cascading failure.

## **13.3. Resource isolation**

A noisy neighbor is a workload that consumes shared resources and degrades another workload's performance.

For example, a banking statement-export service may consume database CPU, storage bandwidth and memory grants needed by financial transfers.

Incoming workloadsCritical paymentsInteractive readsBackground reportingReserved payment budgetRead concurrency budgetRestricted reporting budgetShared database

Isolation mechanisms include separate worker pools, bounded queues, workload groups, CPU quotas, memory limits, separate database deployments, dedicated partitions and priority-aware admission control.

Isolation must protect the actual shared bottleneck.

## **13.4. Backpressure, admission control and load shedding**

| Mechanism            | Function                                                          |
| -------------------- | ----------------------------------------------------------------- |
| Backpressure         | Signals upstream producers to slow down                           |
| Admission control    | Decides whether new work enters the system                        |
| Load shedding        | Rejects or drops eligible work under pressure                     |
| Rate limiting        | Bounds arrivals per time interval                                 |
| Concurrency limiting | Bounds outstanding work                                           |
| Circuit breaker      | Avoids repeatedly calling unhealthy dependencies                  |
| Bulkhead             | Restricts failure and resource consumption to a workload boundary |

For banking transfers, rejecting a request before admission is different from abandoning a transaction after it may have committed.

Financial operations require explicit idempotency and status-recovery semantics.

## **13.5. Autoscaling fundamentals**

A simple proportional replica-sizing model is:

\\[ n\_{desired}= \left\lceil n\_{current} \frac{U\_{observed}}{U\_{target}} \right\rceil \\]

Suppose:

\\[ n\_{current}=4 \\]

\\[ U\_{observed}=90\\% \\]

\\[ U\_{target}=60\\% \\]

Then:

\\[ n\_{desired}= \left\lceil4\frac{0.9}{0.6}\right\rceil \\]

\\[ n\_{desired}=6 \\]

This assumes utilization scales approximately inversely with replica count.

It does not hold when the bottleneck is a shared database, external dependency or serialized account lock.

## **13.6. Autoscaling delay**

InfrastructureAutoscalerMetricsLoadInfrastructureAutoscalerMetricsLoadWorkload increasesAggregated pressure signalRequest additional instancesProvision and initializeInstance readyAdditional service capacity

Autoscaling is not instantaneous.

The total reaction time includes measurement windows, decision delay, provisioning, startup, readiness checks and traffic redistribution.

If offered load exceeds existing capacity by 500 requests/s for 30 seconds:

\\[ ExcessWork=500(30)=15000 \\]

Without sufficient burst capacity or admission control, 15,000 additional requests accumulate or must be rejected.

# **14. Observability and Bottleneck Investigation Methodology**

## **14.1. The USE Method**

Brendan Gregg's USE Method investigates each resource through three dimensions:

**Utilization, Saturation and Errors.**

| Resource    | Utilization            | Saturation                       | Errors               |
| ----------- | ---------------------- | -------------------------------- | -------------------- |
| CPU         | Busy percentage        | Run-queue delay, PSI             | Hardware faults      |
| Memory      | Occupancy              | Reclaim, swap, allocation stalls | OOM events           |
| Storage     | IOPS and bandwidth     | Queue depth, latency             | I/O errors           |
| Network     | Bit and packet rates   | Drops, queue pressure            | Interface errors     |
| Connections | Checked-out fraction   | Pool waiters                     | Acquisition timeouts |
| Locks       | Held-time fraction     | Lock waiters                     | Deadlocks            |
| Workers     | Active worker fraction | Work queue                       | Rejected work        |

The method is resource-oriented.

## **14.2. The RED Method**

The RED Method investigates services through:

**Rate, Errors and Duration.**

| Dimension | Example                          |
| --------- | -------------------------------- |
| Rate      | Requests/s                       |
| Errors    | Failed requests/s or error ratio |
| Duration  | Response-time distribution       |

RED identifies service-level symptoms.

USE helps investigate the underlying resource constraints.

RED: API latency increasesDistributed tracesDatabase operationdominatesUSE: Database CPUUSE: ConnectionsUSE: LocksUSE: StorageHot-account contentionidentified

## **14.3. Linux diagnostic commands**

```bash
# CPU utilization by processor
mpstat -P ALL 1

# Per-process CPU activity
pidstat -u 1

# Scheduling and context switches
pidstat -w 1

# Runnable tasks, memory and I/O
vmstat 1

# Storage throughput, queueing and latency
iostat -xz 1

# Memory availability
free -h

# Network interface activity
sar -n DEV 1

# TCP statistics
ss -s
```

Pressure Stall Information:

```bash
cat /proc/pressure/cpu
cat /proc/pressure/memory
cat /proc/pressure/io
```

Container resource limits:

```bash
cat /sys/fs/cgroup/cpu.max
cat /sys/fs/cgroup/cpu.stat
cat /sys/fs/cgroup/memory.current
cat /sys/fs/cgroup/memory.max
cat /sys/fs/cgroup/memory.events
```

These paths assume a compatible Linux cgroup v2 environment.

## **14.4. .NET runtime diagnostics**

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime
```

Investigate:

| Metric category           | Interpretation                   |
| ------------------------- | -------------------------------- |
| CPU consumption           | Application execution demand     |
| ThreadPool thread count   | Worker population                |
| ThreadPool queue length   | Scheduling pressure              |
| Allocation rate           | Managed memory allocation demand |
| GC collections and pauses | Memory-management overhead       |
| Heap size                 | Retained managed memory          |
| Working set               | Resident process memory          |
| Exception rate            | Failure and overhead indicators  |

Exact counter names depend on the runtime and diagnostic-tool versions.

## **14.5. SQL Server bottleneck investigation**

```sql
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms
FROM sys.dm_os_wait_stats
ORDER BY wait_time_ms DESC;
```

Use interval deltas because these counters are cumulative.

| Wait category         | Possible interpretation                       |
| --------------------- | --------------------------------------------- |
| `SOS_SCHEDULER_YIELD` | CPU-intensive execution or scheduler pressure |
| `PAGEIOLATCH_*`       | Waiting for database pages involving I/O      |
| `WRITELOG`            | Transaction-log flush waiting                 |
| `LCK_M_*`             | Transactional lock waiting                    |
| `PAGELATCH_*`         | In-memory page synchronization                |
| `RESOURCE_SEMAPHORE`  | Query execution memory-grant waiting          |
| `THREADPOOL`          | Database worker availability                  |
| `HADR_SYNC_COMMIT`    | Synchronous availability-group commit waiting |

Wait types provide diagnostic evidence, not automatic root-cause conclusions.

## **14.6. PostgreSQL bottleneck investigation**

```sql
SELECT
    wait_event_type,
    wait_event,
    state,
    COUNT(*) AS sessions
FROM pg_stat_activity
WHERE datname = current_database()
GROUP BY
    wait_event_type,
    wait_event,
    state
ORDER BY sessions DESC;
```

Blocking relationships:

```sql
SELECT
    pid,
    pg_blocking_pids(pid) AS blocking_pids,
    wait_event_type,
    wait_event,
    query
FROM pg_stat_activity
WHERE cardinality(pg_blocking_pids(pid)) > 0;
```

Repeated sampling and correlation with throughput and latency are required.

## **14.7. Diagnostic evidence matrix**

| Observation                           | Hypothesis                      | Confirming evidence                |
| ------------------------------------- | ------------------------------- | ---------------------------------- |
| High CPU and high run-queue delay     | CPU saturation                  | CPU profiles, scheduling latency   |
| Low CPU and high connection wait      | Connection occupancy constraint | Pool metrics, long hold times      |
| High storage latency and I/O queue    | Storage pressure                | Device latency, throttling         |
| High memory occupancy without stalls  | Possibly healthy caching        | Available memory, reclaim metrics  |
| Rising memory PSI                     | Memory pressure                 | Reclaim, faults, allocation stalls |
| High database lock waits              | Logical contention              | Blocking graph, hot keys           |
| High log flush waits                  | Commit-path constraint          | Flush latency and log throughput   |
| Increasing replica lag                | Replication deficit             | Generation versus apply rates      |
| One saturated shard                   | Workload skew                   | Per-shard traffic distribution     |
| Low host CPU but container throttling | CPU quota constraint            | cgroup throttling counters         |

# **15. Standalone C#/.NET and Python Implementations**

## **15.1. C# — Multi-resource capacity modeling engine**

This standalone implementation calculates resource demand, utilization and fixed-mixture throughput bounds.

Create a console application:

```bash
dotnet new console -n CapacityModelLab
cd CapacityModelLab
```

Replace `Program.cs`:

```csharp

public sealed record Workload(
    string Name,
    double Rate
);

public sealed record Resource(
    string Name,
    double Capacity,
    double TargetUtilization,
    double BackgroundDemand,
    double[] DemandPerOperation
);

public static class Program
{
    public static void Main()
    {
        Workload[] workloads =
        [
            new("Balance", 1800),
            new("History", 514),
            new("Transfer", 232)
        ];

        Resource[] resources =
        [
            new(
                "Application CPU",
                12, 0.70, 0,
                [0.001, 0.003, 0.005]
            ),
            new(
                "Database CPU",
                8, 0.70, 0,
                [0.0008, 0.0025, 0.009]
            ),
            new(
                "DB connections",
                90, 0.70, 0,
                [0.004, 0.015, 0.035]
            ),
            new(
                "Storage IOPS",
                12000, 0.70, 0,
                [1, 8, 6]
            )
        ];

        double totalRate =
            workloads.Sum(w => w.Rate);

        double maxScale =
            double.PositiveInfinity;

        double plannedScale =
            double.PositiveInfinity;

        string bottleneck = "";

        foreach (Resource resource in resources)
        {
            if (resource.Capacity <= 0 ||
                resource.BackgroundDemand < 0 ||
                resource.TargetUtilization <= 0 ||
                resource.TargetUtilization > 1 ||
                resource.DemandPerOperation.Length
                    != workloads.Length ||
                resource.DemandPerOperation.Any(d => d < 0))
            {
                throw new ArgumentException(
                    "Invalid resource configuration."
                );
            }

            double foreground = workloads
                .Select((w, i) =>
                    w.Rate *
                    resource.DemandPerOperation[i])
                .Sum();

            double total =
                foreground +
                resource.BackgroundDemand;

            double utilization =
                total / resource.Capacity;

            double hardScale =
                foreground == 0
                ? double.PositiveInfinity
                : Math.Max(
                    0,
                    (resource.Capacity -
                     resource.BackgroundDemand)
                    / foreground
                );

            double targetScale =
                foreground == 0
                ? double.PositiveInfinity
                : Math.Max(
                    0,
                    (resource.Capacity *
                     resource.TargetUtilization -
                     resource.BackgroundDemand)
                    / foreground
                );

            if (hardScale < maxScale)
            {
                maxScale = hardScale;
                bottleneck = resource.Name;
            }

            plannedScale =
                Math.Min(plannedScale, targetScale);

            Console.WriteLine(
                $"{resource.Name,-20} " +
                $"Demand={total,10:F3} " +
                $"Utilization={utilization,8:P2} " +
                $"Scale={hardScale:F3}x"
            );
        }

        Console.WriteLine();

        Console.WriteLine(
            $"Bottleneck: {bottleneck}"
        );

        Console.WriteLine(
            $"Hard capacity bound: " +
            $"{totalRate * maxScale:F2} RPS"
        );

        Console.WriteLine(
            $"Planning capacity bound: " +
            $"{totalRate * plannedScale:F2} RPS"
        );
    }
}

```

This example uses .NET 8/C# 12 collection-expression syntax.

The model treats each resource's demand and capacity in compatible units.

For CPU, demand is CPU-seconds per operation. For connections, demand is connection-seconds per operation. For storage, demand is I/O operations per business operation.

## **15.2. C# — Measuring process CPU demand**

The following implementation measures process CPU time and elapsed wall-clock time.

```csharp

using System.Diagnostics;

using Process process =
    Process.GetCurrentProcess();

const int Jobs = 32;
const int Iterations = 1_000_000;

static long Compute(int iterations)
{
    long result = 0;

    for (long i = 0; i < iterations; i++)
    {
        result += i * i % 97;
    }

    return result;
}

// Warm-up.
_ = Compute(Iterations);

foreach (int workers in new[] { 1, 2, 4, 8 })
{
    process.Refresh();

    TimeSpan cpuBefore =
        process.TotalProcessorTime;

    var timer = Stopwatch.StartNew();

    long[] results = new long[Jobs];

    Parallel.For(
        0,
        Jobs,
        new ParallelOptions
        {
            MaxDegreeOfParallelism = workers
        },
        index =>
        {
            results[index] =
                Compute(Iterations);
        }
    );

    timer.Stop();

    process.Refresh();

    double cpuSeconds =
        (process.TotalProcessorTime - cpuBefore)
        .TotalSeconds;

    double wallSeconds =
        timer.Elapsed.TotalSeconds;

    double throughput =
        Jobs / wallSeconds;

    double demandMs =
        cpuSeconds * 1000 / Jobs;

    double occupiedCores =
        cpuSeconds / wallSeconds;

    Console.WriteLine(
        $"Workers={workers} " +
        $"Throughput={throughput:F2}/s " +
        $"CPU demand={demandMs:F3} ms/job " +
        $"Occupied cores={occupiedCores:F3}"
    );

    GC.KeepAlive(results);
}

```

The important measurements are:

\\[ D\_{CPU}= \frac{\Delta CPUTime}{CompletedJobs} \\]

\\[ OccupiedCores= \frac{\Delta CPUTime}{\Delta WallTime} \\]

Normalized CPU utilization requires an appropriate effective CPU-capacity denominator.

Process CPU time also includes runtime and other process activity during the measurement window.

## **15.3. C# — Bounded admission under saturation**

```csharp

using System.Diagnostics;
using System.Threading.RateLimiting;

using var limiter = new ConcurrencyLimiter(
    new ConcurrencyLimiterOptions
    {
        PermitLimit = 8,
        QueueLimit = 16,
        QueueProcessingOrder =
            QueueProcessingOrder.OldestFirst
    }
);

int completed = 0;
int rejected = 0;

async Task ProcessAsync(int id)
{
    using RateLimitLease lease =
        await limiter.AcquireAsync(1);

    if (!lease.IsAcquired)
    {
        Interlocked.Increment(ref rejected);
        return;
    }

    await Task.Delay(50);

    Interlocked.Increment(ref completed);
}

var timer = Stopwatch.StartNew();

await Task.WhenAll(
    Enumerable.Range(0, 100)
        .Select(ProcessAsync)
);

timer.Stop();

Console.WriteLine(
    $"Completed: {completed}"
);

Console.WriteLine(
    $"Rejected: {rejected}"
);

Console.WriteLine(
    $"Elapsed: {timer.Elapsed.TotalMilliseconds:F2} ms"
);

if (completed + rejected != 100)
{
    throw new InvalidOperationException(
        "Work conservation failed."
    );
}

```

For a console application, add the `System.Threading.RateLimiting` package if it is not already available through the project's framework references.

This experiment demonstrates explicit rejection rather than unlimited queue growth.

The service operation is simulated using `Task.Delay`, not actual financial processing.

## **15.4. Python — Reusable multi-class capacity model**

```python

from dataclasses import dataclass
from math import inf, isfinite


@dataclass(frozen=True)
class Resource:
    name: str
    capacity: float
    demands: tuple[float, ...]
    target: float = 0.70
    background: float = 0.0


def analyze(rates, resources):
    rates = tuple(rates)

    if any(not isfinite(x) or x < 0 for x in rates):
        raise ValueError("Invalid workload rates")

    results = []

    for resource in resources:
        if resource.capacity <= 0:
            raise ValueError("Invalid capacity")

        if not 0 < resource.target <= 1:
            raise ValueError("Invalid target")

        if resource.background < 0:
            raise ValueError("Invalid background")

        if len(resource.demands) != len(rates):
            raise ValueError("Demand vector mismatch")

        if any(d < 0 for d in resource.demands):
            raise ValueError("Negative demand")

        foreground = sum(
            rate * demand
            for rate, demand
            in zip(rates, resource.demands)
        )

        total = foreground + resource.background

        utilization = total / resource.capacity

        def scale(limit):
            remaining = limit - resource.background

            if remaining < 0:
                return 0.0

            if foreground == 0:
                return inf

            return remaining / foreground

        results.append({
            "name": resource.name,
            "demand": total,
            "utilization": utilization,
            "hard_scale": scale(resource.capacity),
            "planned_scale": scale(
                resource.capacity * resource.target
            ),
        })

    return results


rates = (1800, 514, 232)

resources = [
    Resource(
        "Application CPU", 12,
        (0.001, 0.003, 0.005)
    ),
    Resource(
        "Database CPU", 8,
        (0.0008, 0.0025, 0.009)
    ),
    Resource(
        "DB connections", 90,
        (0.004, 0.015, 0.035)
    ),
    Resource(
        "Storage IOPS", 12000,
        (1, 8, 6)
    ),
]

results = analyze(rates, resources)

for row in results:
    print(
        row["name"],
        f'{row["utilization"]:.2%}',
        f'{row["hard_scale"]:.3f}x'
    )

bottleneck = min(
    results,
    key=lambda r: r["hard_scale"]
)

print("Bottleneck:", bottleneck["name"])
print(
    "Capacity bound:",
    sum(rates) * bottleneck["hard_scale"]
)

```

This model can be extended to include message-processing slots, transaction-log throughput, replication bandwidth and external dependency quotas.

## **15.5. Python — Linux CPU utilization sampler**

```python

import time


def read_cpu():
    with open("/proc/stat") as f:
        values = list(
            map(int, f.readline().split()[1:])
        )

    # First eight fields:
    # user, nice, system, idle,
    # iowait, irq, softirq, steal
    fields = values[:8]

    return {
        "total": sum(fields),
        "idle": fields[3],
        "iowait": fields[4],
        "steal": fields[7],
    }


before = read_cpu()

time.sleep(1)

after = read_cpu()

delta = {
    key: after[key] - before[key]
    for key in before
}

total = delta["total"]

if total > 0:
    nonidle = (
        total
        - delta["idle"]
        - delta["iowait"]
    )

    print(
        "Non-idle:",
        f"{100 * nonidle / total:.2f}%"
    )

    print(
        "I/O wait:",
        f'{100 * delta["iowait"] / total:.2f}%'
    )

    print(
        "Steal:",
        f'{100 * delta["steal"] / total:.2f}%'
    )

```

This is a Linux-specific reference implementation. It measures aggregate host-visible CPU accounting rather than container-specific CPU consumption.

# **16. Enterprise Banking Resource-Capacity and Bottleneck Case Study**

We will consolidate the workload from Lessons 011–014 into a complete multidimensional capacity model.

The baseline workload is carried forward from Lesson 014. Additional storage, network, memory and log-capacity assumptions are introduced explicitly for this lesson.

## **16.1. Banking workload**

| Operation           | Peak rate   | Mean API latency           |
| ------------------- | ----------- | -------------------------- |
| Balance inquiry     | 1,800 RPS   | 50 ms                      |
| Transaction history | 514 RPS     | 150 ms                     |
| Financial transfer  | 232 TPS     | 160 ms                     |
| **Total**           | **2,546/s** | **80.21 ms weighted mean** |

Interactive client population:

\\[ N=100000 \\]

Mean API concurrency:

\\[ L=1800(0.05)+514(0.15)+232(0.16) \\]

\\[ \boxed{L=204.22} \\]

Mean interactive think time:

\\[ Z=\frac{100000}{2546}-0.08021 \\]

\\[ Z\approx39.20s \\]

## **16.2. Infrastructure configuration**

| Component                      | Provisioned capacity |
| ------------------------------ | -------------------- |
| Application instances          | 3                    |
| CPU per instance               | 4 equivalent cores   |
| RAM per instance               | 2 GiB                |
| Database CPU                   | 8 equivalent cores   |
| Database connections           | 90                   |
| Physical data-storage capacity | 12,000 IOPS          |
| Data-storage bandwidth         | 250 MiB/s            |
| Transaction-log bandwidth      | 60 MiB/s             |
| Replication network budget     | 50 MiB/s             |
| Replica apply capacity         | 20 MiB/s per replica |
| Message consumer slots         | 20 per subscription  |
| Event subscriptions            | 4                    |

These capacities are illustrative and are not vendor benchmark results.

## **16.3. Resource-demand matrix**

| Resource demand per operation | Balance | History | Transfer |
| ----------------------------- | ------- | ------- | -------- |
| Application CPU               | 1 ms    | 3 ms    | 5 ms     |
| Database CPU                  | 0.8 ms  | 2.5 ms  | 9 ms     |
| Connection occupancy          | 4 ms    | 15 ms   | 35 ms    |
| Physical data I/O             | 1       | 8       | 6        |
| Transaction log               | 0       | 0       | 12 KiB   |
| API network payload           | 2 KiB   | 24 KiB  | 4 KiB    |
| Managed allocations           | 16 KiB  | 96 KiB  | 48 KiB   |
| Retained request memory       | 64 KiB  | 256 KiB | 128 KiB  |
| Business events               | 0       | 0       | 3        |

For the physical I/O model, assume 8 KiB per operation.

The log model excludes other background and maintenance log generation.

## **16.4. Application CPU capacity**

\\[ D\_{app}=1800(0.001)+514(0.003)+232(0.005) \\]

\\[ D\_{app}=1.8+1.542+1.16 \\]

\\[ \boxed{D\_{app}=4.502\ cores} \\]

With 12 cores:

\\[ U\_{app}=\frac{4.502}{12}=37.52\\% \\]

At a 70% planning target:

\\[ Scale\_{app}= \frac{12(0.7)}{4.502} \\]

\\[ Scale\_{app}=1.866 \\]

The application CPU planning bound is approximately:

\\[ 2546(1.866)\approx4750\ RPS \\]

## **16.5. Database CPU capacity**

\\[ D\_{DB}=1800(0.0008)+514(0.0025)+232(0.009) \\]

\\[ D\_{DB}=1.44+1.285+2.088 \\]

\\[ \boxed{D\_{DB}=4.813\ cores} \\]

The previous lesson used 4.812 core-equivalents as a rounded baseline. The explicit demand matrix here produces 4.813, which will be used consistently in this lesson.

\\[ U\_{DB}=\frac{4.813}{8}=60.16\\% \\]

Hard capacity multiplier:

\\[ Scale\_{DB,hard}=\frac{8}{4.813}=1.662 \\]

At 70% target utilization:

\\[ Scale\_{DB,target}= \frac{5.6}{4.813}=1.1636 \\]

Planning throughput bound:

\\[ \boxed{X\_{DB,target}\approx2962\ RPS} \\]

The database has considerably less growth headroom than the application tier.

## **16.6. Database connection occupancy**

\\[ L\_{connections} =1800(0.004)+514(0.015)+232(0.035) \\]

\\[ =7.2+7.71+8.12 \\]

\\[ \boxed{L\_{connections}=23.03} \\]

\\[ U\_{connections}=\frac{23.03}{90}=25.59\\% \\]

The connection pool has substantial modeled mean occupancy headroom.

However, if all connection holding times increase by a factor of four:

\\[ L\_{connections}'=92.12 \\]

The offered occupancy exceeds the 90-connection limit.

Connection exhaustion may therefore be a secondary consequence of another bottleneck.

## **16.7. Memory requirements**

Retained request memory:

\\[ M\_{balance}=90(64KiB)=5760KiB \\]

\\[ M\_{history}=77.1(256KiB)=19737.6KiB \\]

\\[ M\_{transfer}=37.12(128KiB)=4751.36KiB \\]

Total:

\\[ M\_{requests}=30248.96KiB \\]

\\[ \boxed{M\_{requests}\approx29.54MiB} \\]

Assume each application instance has:

| Memory component                    | Per instance |
| ----------------------------------- | ------------ |
| Baseline runtime and application    | 600 MiB      |
| Application cache                   | 256 MiB      |
| Additional runtime/native allowance | 128 MiB      |
| Retained request memory             | 9.85 MiB     |
| Total modeled occupancy             | 993.85 MiB   |

With 2 GiB per instance:

\\[ U\_{memory}\approx48.53\\% \\]

This is an occupancy estimate, not a prediction of RSS or GC pressure.

## **16.8. Managed allocation rate**

\\[ A=1800(16)+514(96)+232(48) \\]

\\[ A=28800+49344+11136 \\]

\\[ A=89280KiB/s \\]

\\[ \boxed{A=87.1875MiB/s} \\]

Per instance under balanced routing:

\\[ A\_{instance}\approx29.06MiB/s \\]

GC behavior depends on object lifetime, heap configuration, allocation patterns and runtime implementation.

## **16.9. Physical storage IOPS**

\\[ IOPS=1800(1)+514(8)+232(6) \\]

\\[ =1800+4112+1392 \\]

\\[ \boxed{IOPS=7304} \\]

Storage IOPS utilization:

\\[ U\_{IOPS}=\frac{7304}{12000}=60.87\\% \\]

At 8 KiB per I/O:

\\[ Bandwidth=7304(8KiB) \\]

\\[ \boxed{Bandwidth=57.0625MiB/s} \\]

Bandwidth utilization:

\\[ U\_{bandwidth}=\frac{57.0625}{250}=22.83\\% \\]

The storage subsystem is much closer to its IOPS limit than its bandwidth limit.

## **16.10. Transaction-log throughput**

\\[ B\_{log}=232(12KiB) \\]

\\[ B\_{log}=2784KiB/s \\]

\\[ \boxed{B\_{log}=2.71875MiB/s} \\]

At 60 MiB/s provisioned log bandwidth:

\\[ U\_{log}=4.53\\% \\]

Assume average durable flush latency of 2 ms and average group-commit size of two transfers.

Simplified flush capacity:

\\[ X\_{flush}\leq\frac{2}{0.002}=1000\ TPS \\]

Required fraction of this modeled flush capacity:

\\[ U\_{flush}=\frac{232}{1000}=23.2\\% \\]

The log bandwidth has ample headroom under these assumptions, but commit latency and flush capacity remain separate concerns.

## **16.11. Replication demand**

Assume one primary and two replicas, each receiving the generated transaction log.

Aggregate primary replication payload:

\\[ B\_{replication}=2(2.71875) \\]

\\[ \boxed{B\_{replication}=5.4375MiB/s} \\]

Against a 50 MiB/s aggregate network budget:

\\[ U\_{replication}=10.875\\% \\]

Per-replica apply utilization:

\\[ U\_{apply}=\frac{2.71875}{20}=13.59\\% \\]

This excludes replication protocol overhead, retransmissions, maintenance traffic and initial synchronization.

## **16.12. API network demand**

\\[ B\_{API}=1800(2)+514(24)+232(4) \\]

\\[ B\_{API}=16864KiB/s \\]

\\[ \boxed{B\_{API}=16.46875MiB/s} \\]

Convert to decimal network bit rate:

\\[ 16.46875(2^{20})(8) \\]

\\[ \boxed{B\_{API}\approx138.15Mbit/s} \\]

This is modeled application payload traffic, excluding TLS, TCP/IP, Ethernet and other protocol overhead.

## **16.13. Hot-account contention**

Assume 30% of transfers contend on one exclusive account resource.

\\[ X\_{hot}=232(0.3)=69.6/s \\]

Mean exclusive occupancy:

\\[ H=4ms \\]

\\[ U\_{hot}=69.6(0.004)=27.84\\% \\]

If occupancy increases to 15 ms:

\\[ U\_{hot,required}=69.6(0.015)=104.4\\% \\]

The serialized account resource becomes unsustainable even if database CPU and storage capacity remain available.

Maximum transfer throughput:

\\[ X\_{transfer,max}\leq \frac{1}{0.3(0.015)} \\]

\\[ \boxed{X\_{transfer,max}\leq222.22\ TPS} \\]

The target of 232 TPS cannot be sustained under this degraded account-lock model.

## **16.14. Messaging and consumer capacity**

Events generated:

\\[ X\_{events}=232(3)=696/s \\]

Four subscriptions:

\\[ X\_{deliveries}=696(4)=2784/s \\]

Assume each subscription has 20 handlers and mean processing time of 20 ms.

\\[ L\_{consumer}=696(0.02)=13.92 \\]

\\[ U\_{consumer}=\frac{13.92}{20}=69.6\\% \\]

Per-subscription theoretical capacity:

\\[ X\_{consumer,max}=\frac{20}{0.02}=1000/s \\]

Fixed-mixture hard scaling multiplier:

\\[ Scale\_{consumer}=\frac{1000}{696}=1.4368 \\]

This is lower than the database CPU and storage IOPS hard scaling multipliers.

Consequently, the modeled message consumers are the first steady-state resource to exhaust capacity as the entire workload mixture grows.

## **16.15. Complete baseline resource utilization**

Application CPU

37.52%

Application memory occupancy

48.53%

Database CPU

60.16%

Database connections

25.59%

Storage IOPS

60.87%

Storage bandwidth

22.83%

Transaction-log bandwidth

4.53%

Modeled log flush capacity

23.20%

Replication network

10.88%

Replica apply

13.59%

Hot-account lock

27.84%

Message consumers

69.60%

Modeled baseline resource demand relative to provisioned capacity. Memory occupancy is not equivalent to memory pressure.

The most constrained modeled resources are:

| Resource          | Utilization | Hard growth multiplier |
| ----------------- | ----------- | ---------------------- |
| Message consumers | 69.60%      | 1.437×                 |
| Storage IOPS      | 60.87%      | 1.643×                 |
| Database CPU      | 60.16%      | 1.662×                 |
| Application CPU   | 37.52%      | 2.665×                 |

The message-consumer bottleneck is asynchronous: the API may continue accepting transfers temporarily while message backlog grows.

Therefore, API response capacity and end-to-end sustainable business capacity must be distinguished.

## **16.16. Normal versus 50% traffic growth**

At a 1.5× workload multiplier:

\\[ X'=2546(1.5)=3819/s \\]

| Resource               | Baseline demand | 1.5× demand  | Required utilization |
| ---------------------- | --------------- | ------------ | -------------------- |
| Application CPU        | 4.502 cores     | 6.753 cores  | 56.28%               |
| Database CPU           | 4.813 cores     | 7.2195 cores | 90.24%               |
| Connections            | 23.03           | 34.545       | 38.38%               |
| Storage IOPS           | 7,304           | 10,956       | 91.30%               |
| Storage bandwidth      | 57.06 MiB/s     | 85.59 MiB/s  | 34.24%               |
| Log bandwidth          | 2.72 MiB/s      | 4.08 MiB/s   | 6.80%                |
| Consumers/subscription | 13.92 slots     | 20.88 slots  | 104.40%              |

Message consumers cannot sustain the full offered workload.

Per-subscription message arrivals:

\\[ 696(1.5)=1044/s \\]

Backlog growth:

\\[ 1044-1000=44/s \\]

Across four subscriptions:

\\[ BacklogGrowth=176\ deliveries/s \\]

After ten minutes:

\\[ Backlog=176(600) \\]

\\[ \boxed{Backlog=105600\ deliveries} \\]

This assumes no additional consumer slowdown and no initial backlog.

## **16.17. Single application-instance failure**

Normal deployment:

\\[ 3(4)=12\ cores \\]

After one instance failure:

\\[ 2(4)=8\ cores \\]

At baseline traffic:

\\[ U\_{app,failure}=\frac{4.502}{8}=56.28\\% \\]

At 1.5× traffic:

\\[ U\_{app,failure}=\frac{6.753}{8}=84.41\\% \\]

Connection capacity falls from 90 to 60 if each surviving instance retains its 30-connection pool.

Baseline:

\\[ U\_{pool,failure}=\frac{23.03}{60}=38.38\\% \\]

Growth scenario:

\\[ U\_{pool,failure,growth}=\frac{34.545}{60}=57.58\\% \\]

The application tier fits the modeled baseline failure scenario, but the combined growth-and-failure scenario exceeds a proposed 80% application CPU failure-mode target.

## **16.18. Interactive banking capacity simulator**

Traffic multiplier

**1×**

Available application instances

**3**

Database effective cores

**8**

Storage IOPS capacity

**12,000**

Consumer slots per subscription

**20**

DB CPU demand multiplier

**1×**

Connection holding-time multiplier

**1×**

Hot-account lock occupancy

**4 ms**

Offered API throughput

# **2,546 RPS**

Offered financial throughput

# **232.0 TPS**

Application CPU

37.5%

Database CPU

60.2%

DB connections

25.6%

Storage IOPS

60.9%

Storage bandwidth

22.8%

Log bandwidth

4.5%

Replication network

10.9%

Hot-account lock

27.8%

Message consumers

69.6%

Fixed-mixture end-to-end capacity bound

# **3,658 RPS**

**Limiting resource:** Message consumers

Consumer backlog growth per subscription

**0.0/s**

All modeled average resource demands fit. Sustainable SLO-compliant capacity still requires measurement.

Fixed workload mixture and resource-demand model. Excludes additional latency feedback, background activity and stochastic variation.

Try the following scenarios:

| Scenario               | Simulator configuration       |
| ---------------------- | ----------------------------- |
| Baseline               | Default settings              |
| Traffic growth         | Traffic multiplier 1.5×       |
| Instance failure       | Available instances = 2       |
| Query regression       | DB CPU demand multiplier = 2× |
| Connection degradation | Holding-time multiplier = 4×  |
| Hot-account incident   | Lock occupancy = 15 ms        |
| Consumer optimization  | Consumer slots = 40           |
| Storage optimization   | Storage IOPS = 24,000         |

## **16.19. Banking bottleneck migration**

Assume consumer concurrency increases from 20 to 40 per subscription, with unchanged processing duration and sufficient downstream resources.

Consumer capacity:

\\[ X\_{consumer}'=2000/s \\]

Its fixed-mixture capacity multiplier becomes:

\\[ \frac{2000}{696}=2.874 \\]

The next bottleneck is storage IOPS.

If storage capacity then increases from 12,000 to 24,000 IOPS:

\\[ Scale\_{storage}'=\frac{24000}{7304}=3.286 \\]

Database CPU becomes the limiting resource.

If database CPU demand is subsequently reduced by 50%:

\\[ D\_{DB}'=2.4065 \\]

\\[ Scale\_{DB}'=\frac{8}{2.4065}=3.324 \\]

Application CPU becomes the next limiting resource among the modeled constraints.

0 RPS2K RPS4K RPS6K RPS8K RPSBaselineConsumers optimizedStorage optimizedDB CPU optimized

Illustrative bottleneck migration. Capacity increases assume each optimization leaves the other resource demands unchanged.

## **16.20. Proposed production capacity plan**

For 50% forecast growth, use the following initial planning targets:

| Resource                 | Target utilization |
| ------------------------ | ------------------ |
| Application CPU, normal  | 70%                |
| Application CPU, failure | 80%                |
| Database CPU             | 70%                |
| Storage IOPS             | 70%                |
| Message consumers        | 70%                |

Required application instances:

\\[ n\_{normal}= \left\lceil\frac{6.753}{4(0.7)}\right\rceil=3 \\]

\\[ n\_{failure}= 1+\left\lceil\frac{6.753}{4(0.8)}\right\rceil=4 \\]

Required database cores:

\\[ m\_{DB}= \left\lceil\frac{7.2195}{0.7}\right\rceil=11 \\]

Required storage IOPS:

\\[ IOPS\_{required}= \left\lceil\frac{10956}{0.7}\right\rceil=15652 \\]

Required consumer slots per subscription:

\\[ c= \left\lceil\frac{20.88}{0.7}\right\rceil=30 \\]

| Resource                 | Current | Modeled minimum for growth |
| ------------------------ | ------- | -------------------------- |
| Application instances    | 3       | 4                          |
| Database effective cores | 8       | 11                         |
| Storage IOPS             | 12,000  | 15,652                     |
| Consumers/subscription   | 20      | 30                         |

These are minimum values under the selected analytical assumptions, not final infrastructure purchase recommendations.

The actual deployment must account for available instance sizes, database failover capacity, storage latency, consumer failure tolerance and representative performance measurements.

# **17. Practical Laboratories and Controlled Saturation Experiments**

Two experiments were actually executed for this lesson.

The first is a discrete-event queueing simulation. The second is a wall-clock experiment involving bounded asynchronous service slots.

Neither experiment uses a live banking database or production storage system.

## **Laboratory 1 — M/M/1 resource-saturation simulation**

### **17.1. Experimental objective**

Investigate how resource utilization affects mean response time, tail latency and completion throughput.

### **Configuration**

| Parameter                  | Actual configuration                          |
| -------------------------- | --------------------------------------------- |
| Simulation type            | Discrete-event FCFS single server             |
| Arrivals per configuration | 20,000                                        |
| Mean service capacity      | 100 operations/s                              |
| Mean service duration      | 10 ms                                         |
| Arrival rates              | 50, 80, 95, 110/s                             |
| Random seed                | 42                                            |
| Initial state              | Empty system                                  |
| Queue capacity             | Unbounded                                     |
| Observation                | Arrival generation followed by complete drain |

### **Executed Python implementation**

```python

import random
import statistics


def simulate(rate, service_rate=100, n=20000):
    rng = random.Random(42)

    arrival_time = 0.0
    completion_time = 0.0
    total_busy_time = 0.0

    response_times = []

    for _ in range(n):
        arrival_time += rng.expovariate(rate)

        service_time = rng.expovariate(
            service_rate
        )

        service_start = max(
            arrival_time,
            completion_time
        )

        completion_time = (
            service_start + service_time
        )

        response_times.append(
            completion_time - arrival_time
        )

        total_busy_time += service_time

    ordered = sorted(response_times)

    return {
        "offered_rate": rate,
        "utilization":
            total_busy_time / completion_time,
        "mean_response_ms":
            statistics.mean(response_times) * 1000,
        "p99_response_ms":
            ordered[int(0.99 * n) - 1] * 1000,
        "completion_throughput":
            n / completion_time,
    }


for rate in (50, 80, 95, 110):
    print(simulate(rate))

```

### **Actual simulation results**

| Offered rate | Simulated utilization | Mean response | p99 response | Completion throughput |
| ------------ | --------------------- | ------------- | ------------ | --------------------- |
| 50/s         | 50.05%                | 19.75 ms      | 88.55 ms     | 50.03/s               |
| 80/s         | 80.07%                | 50.02 ms      | 219.43 ms    | 80.05/s               |
| 95/s         | 94.91%                | 209.88 ms     | 1,061.58 ms  | 94.89/s               |
| 110/s        | 99.90%                | 9,021.80 ms   | 18,354.97 ms | 99.87/s               |

Simulated completion throughputNominal service capacity

45/s60/s75/s90/s105/s50658095110

Mean response time

p99 response time

0 ms5K ms10K ms15K ms20K ms50/s80/s95/s110/s

### **Comparison with analytical predictions**

| Arrival rate | Analytical mean    | Simulated mean | Relative difference |
| ------------ | ------------------ | -------------- | ------------------- |
| 50/s         | 20 ms              | 19.75 ms       | −1.25%              |
| 80/s         | 50 ms              | 50.02 ms       | +0.04%              |
| 95/s         | 200 ms             | 209.88 ms      | +4.94%              |
| 110/s        | No stationary mean | 9,021.80 ms    | Not applicable      |

The stable-load simulation results are reasonably close to the theoretical mean.

At 110 arrivals/s, the system is unstable under the stationary M/M/1 model.

The reported 9.02-second mean is a finite-run simulation result, not a stationary response time. The simulation stops generating arrivals and eventually drains all remaining work.

### **Principal experimental observation**

Increasing offered load from 95/s to 110/s produced only about 5.25% more completion throughput.

However:

\\[ \frac{9021.8}{209.88}\approx42.99 \\]

Mean response time increased approximately 43-fold.

This illustrates the fundamental difference between throughput saturation and latency growth.

### **Limitations**

The simulation uses one deterministic random seed per configuration, starts from an empty system and does not discard a warm-up interval. It does not provide confidence intervals.

It demonstrates queueing behavior under the specified mathematical assumptions, not measured hardware performance.

## **Laboratory 2 — Bounded service-slot capacity experiment**

### **17.2. Experimental objective**

Measure how increasing the number of service slots affects finite-batch completion throughput.

### **Configuration**

| Parameter                   | Actual value              |
| --------------------------- | ------------------------- |
| Operations per run          | 120                       |
| Simulated service duration  | 10 ms                     |
| Service-slot configurations | 1, 4, 12, 24              |
| Repetitions                 | 3                         |
| Timing                      | Monotonic wall-clock time |
| Reported statistic          | Median                    |
| Service mechanism           | `asyncio.sleep`           |

### **Executed implementation**

```python

import asyncio
import time
import statistics


async def run(slots):
    semaphore = asyncio.Semaphore(slots)

    async def job():
        async with semaphore:
            await asyncio.sleep(0.01)

    started = time.perf_counter()

    await asyncio.gather(
        *(job() for _ in range(120))
    )

    return time.perf_counter() - started


async def main():
    for slots in (1, 4, 12, 24):
        durations = [
            await run(slots)
            for _ in range(3)
        ]

        median = statistics.median(durations)

        print(
            slots,
            median * 1000,
            120 / median
        )


asyncio.run(main())

```

### **Actual execution results**

| Slots | Ideal duration | Measured median | Measured throughput |
| ----- | -------------- | --------------- | ------------------- |
| 1     | 1,200 ms       | 1,332.15 ms     | 90.08/s             |
| 4     | 300 ms         | 321.67 ms       | 373.05/s            |
| 12    | 100 ms         | 106.46 ms       | 1,127.14/s          |
| 24    | 50 ms          | 53.58 ms        | 2,239.78/s          |

Ideal throughput

Measured throughput

0/s650/s1.3K/s2K/s2.6K/s141224

At 24 service slots:

\\[ Efficiency\_{capacity}= \frac{2239.78}{2400} \\]

\\[ \boxed{Efficiency\_{capacity}=93.32\\%} \\]

Measured batch completion speedup relative to one slot:

\\[ Speedup=\frac{1332.15}{53.58} \\]

\\[ Speedup\approx24.86 \\]

This does not establish 24.86-way CPU parallelism. The experiment overlaps asynchronous timer waits, and timing overhead differs between configurations.

### **Experimental limitation**

This is an actual wall-clock software experiment, but it uses simulated service waiting. It does not measure physical CPU saturation, disk saturation or real network capacity.

## **Laboratory 3 — CPU utilization and scheduling saturation**

### **17.3. Local execution procedure**

Use a disposable development or performance-testing machine.

Install a suitable CPU workload generator such as `stress-ng`.

```bash
# Inspect available processors
nproc

# One CPU worker
stress-ng --cpu 1 --timeout 30s --metrics-brief

# Four CPU workers
stress-ng --cpu 4 --timeout 30s --metrics-brief

# Eight CPU workers
stress-ng --cpu 8 --timeout 30s --metrics-brief
```

In separate terminals:

```bash
mpstat -P ALL 1
vmstat 1
pidstat -w 1
```

Observe the relationship between worker count, effective CPU capacity, utilization, runnable population and context-switch activity.

Expected behavior is that CPU utilization eventually approaches its effective ceiling while additional runnable workers primarily increase scheduling competition.

This laboratory was not executed here.

## **Laboratory 4 — Storage IOPS versus bandwidth saturation**

### **17.4. Controlled&#x20;**`fio`**&#x20;experiments**

Use only a dedicated disposable test directory with sufficient available space. Do not target a production database file or raw device.

```bash
mkdir -p /tmp/fio-capacity-lab
```

Small random reads:

```bash
fio --name=random-read \
    --filename=/tmp/fio-capacity-lab/test.bin \
    --size=1G \
    --rw=randread \
    --bs=4k \
    --ioengine=libaio \
    --direct=1 \
    --iodepth=16 \
    --numjobs=1 \
    --runtime=30 \
    --time_based \
    --group_reporting
```

Large sequential reads:

```bash
fio --name=sequential-read \
    --filename=/tmp/fio-capacity-lab/test.bin \
    --size=1G \
    --rw=read \
    --bs=1M \
    --ioengine=libaio \
    --direct=1 \
    --iodepth=16 \
    --numjobs=1 \
    --runtime=30 \
    --time_based \
    --group_reporting
```

The file should be properly initialized before comparing read performance, and the filesystem must support the chosen direct-I/O mode.

Repeat with queue depths 1, 4, 16 and 32.

Record:

| Measurement     | Purpose                    |
| --------------- | -------------------------- |
| IOPS            | Operation-rate capacity    |
| MiB/s           | Bandwidth capacity         |
| Mean latency    | Average service experience |
| p95/p99 latency | Tail degradation           |
| Queue depth     | Outstanding work           |
| CPU usage       | Software overhead          |
| Device errors   | Reliability                |

The laboratory was not executed because no dedicated benchmark storage device was established.

## **Laboratory 5 — Database resource-demand measurement**

### **17.5. Methodology**

Run a representative query workload against a disposable SQL Server or PostgreSQL database.

Measure:

\\[ X=\frac{CompletedQueries}{T} \\]

\\[ D\_{CPU}=\frac{\Delta DatabaseCPUTime}{CompletedQueries} \\]

\\[ D\_{IO}=\frac{\Delta PhysicalIOOperations}{CompletedQueries} \\]

\\[ D\_{log}=\frac{\Delta LogBytes}{CommittedTransactions} \\]

\\[ D\_{connection}= \frac{IntegratedConnectionOccupancy}{CompletedOperations} \\]

Perform separate experiments for balance reads, history queries and transfers.

Then perform a mixed-workload experiment and compare measured utilization with:

\\[ U_k= \frac{\sum_cX_cD\_{kc}}{m_k} \\]

Differences may reveal cache interactions, workload interference, background activity or changing service demands.

This database laboratory is provided for local execution and was not run here.

# **18. Testing, Validation and Experimental Result Analysis**

## **18.1. Capacity model invariants**

A correct capacity model should satisfy several mathematical properties.

| Property                      | Expected behavior                                  |
| ----------------------------- | -------------------------------------------------- |
| Zero foreground demand        | Zero foreground utilization                        |
| Doubling throughput           | Doubles required utilization if demand is constant |
| Doubling capacity             | Halves normalized utilization                      |
| Reducing service demand       | Increases resource throughput bound                |
| Adding a nonlimiting resource | Does not increase current bottleneck bound         |
| Removing capacity             | Cannot enlarge the modeled feasible region         |
| Increasing background demand  | Reduces available foreground capacity              |
| Demand above capacity         | Indicates infeasible offered workload              |

## **18.2. Standalone Python model tests**

```python
import math


def utilization(rate, demand, capacity):
    if rate < 0 or demand < 0 or capacity <= 0:
        raise ValueError("Invalid parameters")

    return rate * demand / capacity


def throughput_bound(resources):
    return min(
        capacity / demand
        for capacity, demand in resources
        if demand > 0
    )


assert utilization(0, 0.002, 8) == 0

assert math.isclose(
    utilization(2000, 0.002, 8),
    0.5
)

assert math.isclose(
    utilization(4000, 0.002, 8),
    1.0
)

assert math.isclose(
    utilization(2000, 0.002, 16),
    0.25
)

assert throughput_bound([
    (8, 0.002),
    (100, 0.05),
]) == 2000

assert throughput_bound([
    (16, 0.002),
    (100, 0.05),
]) == 2000

print("Capacity model tests passed")
```

The final assertion demonstrates that increasing CPU capacity does not improve the system throughput bound when the connection resource remains limiting.

This test listing is a reference for local execution; it was not part of the two executed experiments.

## **18.3. Capacity benchmark methodology**

A representative benchmark should include the following stages.

Establish baselineenvironmentWarm caches and runtimeMeasure idle backgrounddemandRun isolated workloadclassesEstimate resource demandsRun mixed workloadIncrease offered loadMeasure saturation and SLOcomplianceTest failure capacityRepeat and quantifyvariabilitySelect sustainable operatingpoint

## **18.4. Open-loop versus closed-loop measurements**

A closed-loop workload issues new requests after previous requests complete, potentially with think time.

When response time increases, the generated arrival rate may decrease automatically.

An open-loop workload schedules arrivals independently of previous completions.

| Model        | Appropriate use                                     |
| ------------ | --------------------------------------------------- |
| Closed loop  | Interactive users and bounded client populations    |
| Open loop    | External arrival-rate targets and overload analysis |
| Finite batch | Completion-time and batch-processing experiments    |

An overloaded closed-loop benchmark can hide queue growth because the clients reduce their effective offered rate.

Lesson 020 will investigate this problem in detail, including coordinated omission.

## **18.5. Capacity sweep example**

The following dataset is illustrative, not experimentally measured.

| Offered RPS | Successful RPS | DB CPU | p99 latency | Rejection |
| ----------- | -------------- | ------ | ----------- | --------- |
| 1,000       | 1,000          | 24%    | 45 ms       | 0%        |
| 2,000       | 2,000          | 47%    | 75 ms       | 0%        |
| 2,500       | 2,500          | 59%    | 120 ms      | 0%        |
| 3,000       | 3,000          | 71%    | 210 ms      | 0%        |
| 3,500       | 3,450          | 82%    | 420 ms      | 1.43%     |
| 4,000       | 3,700          | 92%    | 900 ms      | 7.50%     |
| 4,500       | 3,600          | 96%    | 1,500 ms    | 20%       |

For a p99 SLO of 300 ms and rejection ceiling of 0.5%, the highest compliant tested operating point is 3,000 RPS.

The observed maximum successful throughput of 3,700 RPS is not the sustainable SLO-compliant capacity.

## **18.6. Actual execution evidence**

| Experiment                         | Status                      |
| ---------------------------------- | --------------------------- |
| M/M/1 discrete-event simulation    | Executed                    |
| Arrival-rate configurations        | 4                           |
| Simulated operations               | 80,000                      |
| Bounded service-slot experiment    | Executed                    |
| Service-slot configurations        | 4                           |
| Repetitions per configuration      | 3                           |
| Actual asynchronous operations     | 1,440                       |
| C# capacity model                  | Provided, not compiled      |
| C# CPU-demand experiment           | Provided, not compiled      |
| C# admission-control experiment    | Provided, not compiled      |
| Physical CPU saturation laboratory | Not executed                |
| Physical storage benchmark         | Not executed                |
| SQL Server/PostgreSQL benchmark    | Not executed                |
| Banking capacity case study        | Analytical and illustrative |

The execution environment did not have a .NET SDK available. The C# examples therefore remain uncompiled reference implementations.

The executed experiments establish queueing and bounded-service behavior under controlled synthetic conditions. They do not establish production banking capacity.

# **19. Best Practices, Anti-patterns and Architecture Review**

## **19.1. Common capacity engineering anti-patterns**

| Anti-pattern                                          | Consequence                              |
| ----------------------------------------------------- | ---------------------------------------- |
| Monitoring only aggregate CPU                         | Hidden single-core bottlenecks           |
| Treating utilization as saturation                    | Incorrect diagnosis                      |
| Treating all memory occupancy as pressure             | Unnecessary memory scaling               |
| Ignoring CPU quotas                                   | Incorrect effective-capacity estimates   |
| Using host CPU as container CPU                       | Misleading utilization                   |
| Ignoring packet-rate constraints                      | Network bottlenecks below link bandwidth |
| Treating storage IOPS as constant                     | Incorrect mixed-I/O capacity estimates   |
| Ignoring service-demand changes                       | Capacity forecasts become invalid        |
| Increasing DB connections blindly                     | Increased database contention            |
| Adding application instances during DB saturation     | More downstream pressure                 |
| Ignoring hot accounts and partitions                  | Overestimated aggregate capacity         |
| Using theoretical maximum as production target        | Poor tail latency and failure resilience |
| Ignoring background workloads                         | Underestimated resource demand           |
| Ignoring asynchronous backlogs                        | Hidden end-to-end capacity deficit       |
| Assuming replicas provide automatic failover capacity | Insufficient recovery performance        |
| Autoscaling exclusively from CPU                      | Missed logical and I/O bottlenecks       |
| Benchmarking only successful requests                 | Hidden rejection and timeout costs       |
| Treating queues as additional throughput capacity     | Unbounded latency growth                 |
| Optimizing without measuring again                    | Missed bottleneck migration              |

## **19.2. Capacity architecture review checklist**

**Capacity engineering review**

0/23

Every workload class has a measured or explicitly assumed resource-demand vector.

CPU time is distinguished from elapsed response time.

Effective CPU quotas and per-core utilization are understood.

Utilization, saturation and pressure are measured separately.

Background resource demand is included.

Memory occupancy is distinguished from reclaim and allocation pressure.

Storage IOPS and bandwidth are modeled independently.

Storage queue depth and tail latency are measured.

Network bandwidth and packet-rate constraints are considered.

Database CPU, locks, latches and log flushes are investigated separately.

Connection and worker holding times are measured.

Hot accounts and workload skew are included in the capacity model.

Replication generation, transport and apply capacity are modeled.

Message-consumer capacity and backlog growth are monitored.

Capacity regions account for changing workload mixtures.

Sustainable capacity is defined by business SLOs.

Normal and failure-mode utilization targets are documented.

Failure-domain capacity is verified.

Admission control protects the actual limiting resources.

Autoscaling does not amplify shared-dependency saturation.

Capacity sweeps include errors, goodput and tail latency.

Bottleneck hypotheses are validated through controlled interventions.

All measured results are distinguished from theoretical assumptions.

&#x20;Copy architecture checklist

## **19.3. Senior engineering optimization priority**

The preferred engineering sequence is to establish the business performance objective, identify the limiting resource, measure its per-operation demand, eliminate unnecessary work, reduce contention, improve resource isolation, introduce appropriate bounded concurrency and add infrastructure only where the evidence justifies it.

After every material optimization, repeat the measurements.

The bottleneck may have migrated.

## **19.4. Architecture decision framework**

| Question                                   | Required evidence                                       |
| ------------------------------------------ | ------------------------------------------------------- |
| Should we scale application instances?     | Application CPU, memory or worker capacity constraint   |
| Should we increase database cores?         | Database CPU demand and scaling evidence                |
| Should we increase storage IOPS?           | IOPS limit, storage latency and queueing                |
| Should we enlarge connection pools?        | Pool waiting with downstream capacity available         |
| Should we introduce caching?               | Repeated expensive reads and acceptable consistency     |
| Should we partition data?                  | Hot-resource contention or capacity imbalance           |
| Should we increase consumer concurrency?   | Consumer backlog and available downstream capacity      |
| Should we introduce load shedding?         | Offered demand exceeds sustainable capacity             |
| Should we provision more failure headroom? | Failure-mode resource demand exceeds acceptable targets |

The decision must be driven by the actual constraint, not by the popularity of a particular technology.

# **20. Summary, Formula Reference and Next Lesson**

## **20.1. Master mathematical formula reference**

### **Operational performance laws**

| Concept                     | Formula                        |
| --------------------------- | ------------------------------ |
| Throughput                  | \\(X=C/T\\)                    |
| Visit ratio                 | \\(V_k=C_k/C_0\\)              |
| Forced-flow law             | \\(X_k=V_kX_0\\)               |
| Service time per visit      | \\(S_k=B_k/C_k\\)              |
| Service-demand law          | \\(D_k=V_kS_k\\)               |
| Single-resource utilization | \\(U_k=XD_k\\)                 |
| Multi-unit utilization      | \\(U_k=XD_k/m_k\\)             |
| Demand estimation           | \\(D_k=m_kU_k/X\\)             |
| Resource occupancy          | \\(L_k=X_kH_k\\)               |
| Multi-class utilization     | \\(U_k=\sum_cX_cD\_{kc}/m_k\\) |

### **Capacity and bottleneck laws**

| Concept                             | Formula                                     |
| ----------------------------------- | ------------------------------------------- |
| Resource throughput bound           | \\(X_k^{max}=m_k/D_k\\)                     |
| System bottleneck bound             | \\(X\_{max}\leq\min_k(m_k/D_k)\\)           |
| Planning capacity bound             | \\(X\_{planned}\leq\min_k(m_ku_k^\*/D_k)\\) |
| Weighted service demand             | \\(\bar D_k=\sum_cp_cD\_{kc}\\)             |
| Capacity-region constraint          | \\(\sum_cX_cD\_{kc}\leq m_k\\)              |
| Capacity headroom                   | \\(1-D/C\\)                                 |
| Growth headroom                     | \\((C-D)/D\\)                               |
| Capacity gain from demand reduction | \\(1/(1-r)\\)                               |
| N+1 provisioning                    | \\(1+\lceil D/(cu_f)\rceil\\)               |

### **Queueing and saturation**

| Concept                  | Formula                                         |
| ------------------------ | ----------------------------------------------- |
| Traffic intensity        | \\(\rho=\lambda/\mu\\)                          |
| M/M/1 mean population    | \\(\rho/(1-\rho)\\)                             |
| M/M/1 mean response time | \\(1/(\mu-\lambda)\\)                           |
| M/M/1 mean queue wait    | \\(\rho S/(1-\rho)\\)                           |
| M/M/1 p-quantile         | \\(-\ln(1-p)/(\mu-\lambda)\\)                   |
| Kingman's approximation  | \\(\frac{\rho}{1-\rho}\frac{C_a^2+C_s^2}{2}S\\) |
| Backlog growth           | \\(\lambda-\mu\\)                               |
| Queue fill time          | \\(Q/(\lambda-\mu)\\)                           |
| Queue drain time         | \\(Q/(\mu-\lambda)\\)                           |

### **Hardware and software resource capacity**

| Concept                  | Formula                                   |
| ------------------------ | ----------------------------------------- |
| CPU quota equivalents    | \\(Quota/Period\\)                        |
| Allocation rate          | \\(X\times BytesAllocatedPerOperation\\)  |
| Retained request memory  | \\(L\times BytesRetainedPerRequest\\)     |
| Storage bandwidth        | \\(IOPS\times MeanIOSize\\)               |
| Storage occupancy        | \\(IOPS\times MeanIOLatency\\)            |
| Connection capacity      | \\(Connections/MeanHoldTime\\)            |
| Serialized lock capacity | \\(1/MeanLockHoldTime\\)                  |
| Log bandwidth capacity   | \\(LogBandwidth/LogBytesPerTransaction\\) |
| Consumer capacity        | \\(HandlerCount/MeanProcessingTime\\)     |
| Network utilization      | \\(TrafficBitRate/LinkCapacity\\)         |
| Roofline bound           | \\(\min(P\_{peak},B\_{memory}I)\\)        |

All equations require clearly defined measurement boundaries, compatible units and appropriate modeling assumptions.

## **20.2. Fundamental engineering distinctions**

| Concept A                 | Concept B                    |
| ------------------------- | ---------------------------- |
| Utilization               | Saturation                   |
| Occupancy                 | Pressure                     |
| Provisioned capacity      | Effective capacity           |
| Theoretical maximum       | Sustainable capacity         |
| Offered throughput        | Completed throughput         |
| Completed throughput      | Business goodput             |
| CPU time                  | Wall-clock time              |
| CPU utilization           | CPU scheduling delay         |
| Memory occupancy          | Memory pressure              |
| Allocation rate           | Retained memory              |
| Storage IOPS              | Storage bandwidth            |
| Network bit rate          | Packet rate                  |
| Database lock             | Database latch               |
| Connection exhaustion     | Database CPU exhaustion      |
| Aggregate capacity        | Hot-partition capacity       |
| Spare capacity            | Failure headroom             |
| API capacity              | End-to-end business capacity |
| Bottleneck identification | Bottleneck migration         |

## **20.3. Banking case study — consolidated results**

| Capacity dimension                  | Baseline model    |
| ----------------------------------- | ----------------- |
| Active interactive clients          | 100,000           |
| API throughput                      | 2,546 RPS         |
| Financial transfers                 | 232 TPS           |
| Mean API latency                    | 80.21 ms          |
| Average in-flight requests          | 204.22            |
| Application CPU demand              | 4.502 cores       |
| Application CPU utilization         | 37.52%            |
| Database CPU demand                 | 4.813 cores       |
| Database CPU utilization            | 60.16%            |
| Average DB connections              | 23.03             |
| Connection utilization              | 25.59%            |
| Retained request memory             | 29.54 MiB         |
| Managed allocation rate             | 87.19 MiB/s       |
| Physical storage IOPS               | 7,304             |
| Storage IOPS utilization            | 60.87%            |
| Storage bandwidth                   | 57.06 MiB/s       |
| Transaction-log bandwidth           | 2.72 MiB/s        |
| Replication payload                 | 5.44 MiB/s        |
| API network payload                 | 138.15 Mbit/s     |
| Hot-account utilization             | 27.84%            |
| Events generated                    | 696/s             |
| Message deliveries                  | 2,784/s           |
| Consumer utilization                | 69.60%            |
| Application CPU after one failure   | 56.28%            |
| First modeled end-to-end bottleneck | Message consumers |

The banking case demonstrates that the resource closest to saturation may be outside the synchronous API request path.

## **20.4. Actual experimental conclusions**

Queueing simulation operations

# **80,000**

Executed asynchronous operations

# **1,440**

Simulated mean latency at 95% offered load

# **209.88 ms**

Simulated mean latency at 110% offered load

# **9,021.80 ms**

Measured 24-slot throughput

# **2,239.78/s**

Measured fraction of ideal slot capacity

# **93.32%**

The discrete-event simulation demonstrated nonlinear queueing growth and throughput saturation.

The asynchronous service-slot experiment demonstrated how increasing bounded service capacity can improve batch completion throughput when independent work is available.

Neither experiment measures the performance of an actual banking infrastructure deployment.

## **20.5. Recommended books**

| Book                                                | Author                                           | Relevant topics                              |
| --------------------------------------------------- | ------------------------------------------------ | -------------------------------------------- |
| Systems Performance                                 | Brendan Gregg                                    | USE Method, CPU, memory, storage, networking |
| Performance Modeling and Design of Computer Systems | Mor Harchol-Balter                               | Queueing theory and capacity models          |
| Guerrilla Capacity Planning                         | Neil J. Gunther                                  | Operational analysis and scalability         |
| Operating Systems: Three Easy Pieces                | Remzi and Andrea Arpaci-Dusseau                  | Scheduling, virtual memory and storage       |
| Computer Systems: A Programmer's Perspective        | Bryant and O'Hallaron                            | Hardware and resource fundamentals           |
| Site Reliability Engineering                        | Google SRE contributors                          | Capacity planning and overload protection    |
| Database Internals                                  | Alex Petrov                                      | Storage engines and database internals       |
| Designing Data-Intensive Applications               | Martin Kleppmann and later-edition collaborators | Replication, partitioning and data systems   |
| Release It!                                         | Michael Nygard                                   | Production stability and resource isolation  |

## **20.6. Research papers and technical references**

| Reference                                                                                                                                                                         | Relevant topic                      |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| Denning and Buzen — *The Operational Analysis of Queueing Network Models*                                                                                                         | Operational performance laws        |
| John D. C. Little — *A Proof for the Queuing Formula: L = λW*                                                                                                                     | Resource occupancy                  |
| J. F. C. Kingman — *The Single Server Queue in Heavy Traffic*                                                                                                                     | Queueing variability                |
| Williams, Waterman and Patterson — *Roofline: An Insightful Visual Performance Model*                                                                                             | Memory bandwidth and compute limits |
| [Brendan Gregg — USE Method](https://www.brendangregg.com/usemethod.html?utm_source=chatgpt.com)                                                                                  | Resource bottleneck investigation   |
| [Linux Pressure Stall Information](https://docs.kernel.org/accounting/psi.html?utm_source=chatgpt.com)                                                                            | CPU, memory and I/O pressure        |
| [Linux cgroup v2 documentation](https://docs.kernel.org/admin-guide/cgroup-v2.html?utm_source=chatgpt.com)                                                                        | Resource isolation and quotas       |
| [Google SRE — Handling Overload](https://sre.google/sre-book/handling-overload/?utm_source=chatgpt.com)                                                                           | Overload protection                 |
| [Google SRE — Monitoring Distributed Systems](https://sre.google/sre-book/monitoring-distributed-systems/?utm_source=chatgpt.com)                                                 | Production monitoring               |
| [Microsoft .NET diagnostics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/?utm_source=chatgpt.com)                                                                   | Runtime resource investigation      |
| [SQL Server wait statistics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql?utm_source=chatgpt.com) | Database bottleneck investigation   |
| [PostgreSQL monitoring statistics](https://www.postgresql.org/docs/current/monitoring-stats.html?utm_source=chatgpt.com)                                                          | Database observability              |
| [fio documentation](https://fio.readthedocs.io/en/latest/fio_doc.html?utm_source=chatgpt.com)                                                                                     | Controlled storage benchmarking     |
| [Kubernetes Horizontal Pod Autoscaling](https://kubernetes.io/docs/tasks/run-application/horizontal-pod-autoscale/?utm_source=chatgpt.com)                                        | Autoscaling fundamentals            |

These references are provided for further reading. Their latest revisions were not independently checked during this lesson.

## **20.7. Principal engineering conclusions**

The central conclusions of Lesson 015 are:

- Utilization measures resource consumption; saturation measures resource scarcity and waiting.
- High utilization does not automatically indicate poor performance.
- Low aggregate utilization does not prove that a system has sufficient capacity.
- Operational performance laws connect throughput, service demand, occupancy and resource utilization.
- The limiting resource determines the theoretical throughput ceiling for a fixed workload.
- Workload variability creates nonlinear latency growth near saturation.
- Capacity must be modeled across multiple workload classes and resource dimensions.
- Optimizing one bottleneck can expose another.
- Sustainable capacity must include latency objectives, correctness, resource headroom and failure conditions.
- Autoscaling cannot solve every bottleneck, particularly shared-resource and serialized-business-state constraints.
- Production capacity decisions require controlled measurement rather than theoretical calculations alone.

**Verification and modeling limitations:** the two Python experiments were executed. The C# examples and physical CPU, storage and database laboratories were not executed. Additional banking resource-demand values, infrastructure capacities and utilization targets were selected for educational modeling and require independent validation before production use.

## **20.8. Next lesson**

# **Lesson 016 — Mean, Median, Variance, Standard Deviation and Probability**

We have now established the fundamental resource-performance relationships:

The next lesson will explain why averages are insufficient, how workload variability influences system performance, and how probability and descriptive statistics form the foundation of percentile analysis, queueing theory, reliability engineering and capacity forecasting.

## **20.9. Prompt for Lesson 016**

Start Lesson 016 — Mean, Median, Variance, Standard Deviation and Probability.\
\
Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.\
\
Teach me in full technical detail, including descriptive and inferential statistics, populations and samples, observations, random variables, discrete and continuous variables, arithmetic mean, weighted mean, geometric mean, harmonic mean, median, mode, minimum, maximum, range, variance, population variance, sample variance, Bessel's correction, standard deviation, coefficient of variation, mean absolute deviation, median absolute deviation, skewness, kurtosis, outliers, robust statistics, covariance, correlation, Pearson and Spearman correlation, probability axioms, sample spaces, events, conditional probability, independence, Bayes' theorem, law of total probability, expectation, linearity of expectation, variance of sums, probability mass functions, probability density functions, cumulative distribution functions, Bernoulli, binomial, Poisson, uniform, exponential, normal and lognormal distributions, introductory heavy-tailed distributions, law of large numbers, central limit theorem, sampling error, standard error, introductory confidence intervals, workload variability, latency variability, arrival-rate variability, service-time variability, statistical aggregation, weighted workload metrics, Simpson's paradox, numerical stability, Welford's online variance algorithm and distributed statistical aggregation.\
\
Include detailed mathematical derivations, probability diagrams, distribution plots, interactive statistical and probability calculators, standalone C#/.NET and Python implementations, controlled statistical simulation experiments, enterprise banking scenarios and practical laboratories.\
\
Include a complete banking statistical performance case study consolidating Lessons 011–015, covering request latency samples, workload-weighted averages, CPU-demand variability, transaction processing times, database connection holding times, bursty arrivals, Poisson transaction arrivals, service-time distributions, hot-account contention probability, capacity uncertainty and the limitations of average-based performance engineering. Distinguish actual execution results from theoretical models and illustrative assumptions.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 016&#x20;
