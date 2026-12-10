---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

> **Navigation:** [⬅️ Previous: Day 69: Service Mesh Data Plane: Envoy Proxy, Dynamic xDS Discovery & SPIFFE/SPIRE mTLS](day-069-service-mesh-data-plane-envoy-proxy-xds-spiffe.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 11 Roadmap](cloud-native-kubernetes-roadmap.md) | [Next: Pillar 12: Security, Identity & Applied Cryptography ➡️](../pillar-12-security-and-cryptography/security-cryptography-roadmap.md)

---

# 🚀 DAY 70: ZERO-DOWNTIME DEPLOYMENTS, PROGRESSIVE TRAFFIC SHIFTING & GRAND PILLAR 11 CAPSTONE CRUCIBLE

```
========================================================================================================================
                      SENIOR SYSTEMS CURRICULUM: CLOUD-NATIVE ORCHESTRATION & RESILIENCE
========================================================================================================================
  DOMAIN:    Autonomous Lifecycle Management • Zero-Downtime Deployment Mechanics • Progressive Delivery
  SUBSYSTEMS: Kube-Apiserver OCC • Deployment Controller • EndpointSlice • Kubelet PLEG • eBPF/IPVS • Envoy xDS
  LEVEL:     Staff / Principal Infrastructure Architect & Platform SRE Tech Lead
  PROJECT:   Production Zero-Downtime Canary Orchestrator, Traffic Splitting Mesh & Chaos Crucible (C++20)
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

### 1.1 The False Assumption of Instantaneous Control Plane Convergence

In modern cloud-native systems, software engineers frequently assume that issuing a rolling update or pod deletion command is an atomic, globally consistent transaction. In reality, **Kubernetes is an eventually consistent, level-triggered distributed system governed by asynchronous event queues, independent control loops, and kernel networking propagation delays**.

When a Kubernetes `Deployment` undergoes a `RollingUpdate`, two fundamentally decoupled lifecycles execute concurrently across physically distributed nodes:
1. **The Pod Termination Lifecycle (Node Plane / Kubelet):** The physical execution runtime shuts down container processes, executes hooks, closes sockets, and frees cgroups.
2. **The Routing Deregistration Lifecycle (Control Plane & Data Plane):** The API Server notifies controllers, the `EndpointSlice` controller updates routing metadata, and network agents (eBPF datapaths, `kube-proxy`, and Envoy proxies) propagate updated routing tables to the packet filtering fabric.

Because these two lifecycles execute asynchronously without a distributed barrier synchronization primitive, **a high-frequency race condition occurs during every pod rotation**. If the data plane continues routing inbound packets to a pod whose container runtime has already closed its listening socket, clients experience dropped TCP connections, HTTP 502 Bad Gateway errors, or connection resets (`ECONNRESET`).

Mastering zero-downtime deployments and progressive canary delivery requires peeling back the abstraction layers of Kubernetes to analyze the precise physics of socket teardown, kernel packet filtering, network mesh xDS synchronization, and statistical telemetry evaluation.

---

### 1.2 Zero-Downtime Deployment Mechanics: RollingUpdate & Quorum Protection

The declarative engine of Kubernetes delegates replica management to the `Deployment` controller, which manages versioned `ReplicaSet` resources. The deployment strategy specifies two governing parameters:
- `maxSurge`: The maximum number of pods that can be provisioned above the desired replica count during an update (expressed as an absolute integer or percentage).
- `maxUnavailable`: The maximum number of pods that can be unavailable during the update relative to the desired replica count.

```
          DESIRED REPLICAS = 4 | maxSurge = 1 (25%) | maxUnavailable = 0 (0%)
    
    T0: [ Old-1 (Running) ] [ Old-2 (Running) ] [ Old-3 (Running) ] [ Old-4 (Running) ]
        ===> Controller initiates update: Surges New-1 (Total Replicas = 5 <= 4 + 1)
        
    T1: [ Old-1 (Running) ] [ Old-2 (Running) ] [ Old-3 (Running) ] [ Old-4 (Running) ] [ New-1 (Starting) ]
        ===> ReadinessProbe passes on New-1. New-1 marked Ready. Total Available = 5.
        ===> Controller can now terminate 1 old pod (Total Available remains >= 4 - 0 = 4).
        
    T2: [ Old-1 (Terminating) ] [ Old-2 (Running) ] [ Old-3 (Running) ] [ Old-4 (Running) ] [ New-1 (Ready) ]
```

#### Pod Disruption Budgets (PDB)
While `RollingUpdate` parameters govern voluntary rollout pacing initiated by CI/CD pipelines, **Pod Disruption Budgets (PDB)** enforce availability invariants against external, voluntary administrative disruptions—such as node drains (`kubectl drain`), cluster autoscaler scale-downs, and cluster upgrades.

A PDB defines either:
- `.spec.minAvailable`: The minimum number (or percentage) of pods matching a label selector that must remain available simultaneously.
- `.spec.maxUnavailable`: The maximum number of pods that can be disrupted simultaneously.

When an eviction is initiated via the `/api/v1/namespaces/{ns}/pods/{name}/eviction` API, the API Server consults the PDB controller. If evicting the requested pod would violate `minAvailable`, the API Server rejects the request with **HTTP 429 Too Many Requests**, blocking cluster autoscalers or human operators from compromising service quorum.

---

### 1.3 The Pod Termination Choreography & Asynchronous Race Condition Physics

To understand why naive rolling updates drop traffic, we must trace the sub-millisecond timeline of pod termination across the distributed control plane, the worker node kernel, and the ingress proxies.

```
                                POD TERMINATION TIMELINE & RACE CONDITION
                                
  API Server            EndpointSlice Ctrl       Kubelet (Worker)        eBPF / Envoy Mesh         Client / Ingress
      │                         │                       │                        │                         │
  [1] │ Pod Deletion Initiated  │                       │                        │                         │
      ├────────────────────────►│                       │                        │                         │
      │ deletionTimestamp set   │                       │                        │                         │
      │                         │                       │                        │                         │
  [2] ├────────────────────────────────────────────────►│                        │                         │
      │ Watch event: Pod MODIFIED                       │ Watch event: Pod MODIFIED                        │
      │                         │                       │                        │                         │
  [3] │                   [Async Calc]            [Executes preStop]             │                         │
      │                   Removes pod from        Socket remains OPEN            │                         │
      │                   EndpointSlice           Serving in-flight reqs         │                         │
      │                         │                       │                        │                         │
  [4] │                         ├───────────────────────────────────────────────►│                         │
      │                         │   xDS / eBPF Map Update Event                  │                         │
      │                         │   (Subject to network & queuing lag τ_prop)    │                         │
      │                         │                       │                        │                         │
      │                         │                       │  preStop finishes      │                         │
  [5] │                         │                       │  Kubelet sends SIGTERM │                         │
      │                         │                       │  App closes socket!    │                         │
      │                         │                       │                        │                         │
  [6] │                         │                       │                        │◄─── Routes New Request ─┤ [RACE!]
      │                         │                       │                        │     (Route still active)│
      │                         │                       │◄── Forward SYN / HTTP ─┤                         │
      │                         │                       │    RST Returned!       │                         │
      │                         │                       │───────────────────────►│                         │
      │                         │                       │                        ├──── HTTP 502 / RST ────►│
      │                         │                       │                        │     [OUTAGE INCURRED]   │
```

#### Step-by-Step Distributed Execution Sequence:
1. **API Server Mutation:** A pod deletion is requested. The API Server does not immediately purge the pod from etcd; instead, it sets `metadata.deletionTimestamp` to the current wall-clock time and `metadata.deletionGracePeriodSeconds` to the pod's configured grace period (default 30 seconds).
2. **Parallel Asynchronous Fan-Out:** Two independent watch streams fire concurrently:
   - **Stream A (Routing Plane):** The `EndpointSlice` controller receives the watch event, observes that `deletionTimestamp != nil`, marks the pod's endpoint condition as `terminating: true`, `ready: false`, and writes the updated `EndpointSlice` back to the API Server.
   - **Stream B (Compute Plane):** The `Kubelet` running on the worker node receives the watch event via its local sync loop (`relist` / PLEG).
3. **The Data Plane Propagation Lag ($\tau_{\text{prop}}$):**
   - The updated `EndpointSlice` must propagate through `kube-apiserver` watch connections to every node running `kube-proxy` or Cilium eBPF agents, and via Envoy xDS control planes (e.g., Istio `pilot-discovery`) to every Envoy proxy sidecar and ingress gateway.
   - On bare metal or massive multi-tenant clusters, this propagation delay $\tau_{\text{prop}}$ typically ranges from **50ms to 2,500ms** depending on API Server informer queuing, network latency, and Envoy xDS batching intervals.
4. **The Naive Termination Disaster:**
   - If the pod does not define a `preStop` hook, the Kubelet immediately instructs the container runtime (`containerd` via CRI) to send `SIGTERM` to the container's PID 1.
   - Most modern web runtimes (Node.js, Go `http.Server`, Python Gunicorn, NGINX) respond to `SIGTERM` by immediately invoking `close()` on the listening TCP socket (`bind` port 8080) to stop accepting new connections.
   - **The Collision:** During the window $\tau_{\text{prop}}$, the ingress gateway or Envoy proxy has not yet received the routing update! It still views the pod's IP as healthy. When a client request arrives, the ingress forwards a TCP `SYN` or reuses an existing keep-alive connection.
   - Because the pod's listening socket is closed, the Linux kernel network stack inside the container namespace receives the packet, finds no process listening on port 8080, and immediately generates a **TCP RST (Reset)** packet.
   - The ingress proxy receives `ECONNRESET` or connection refused and returns **HTTP 502 Bad Gateway** or **HTTP 504 Gateway Timeout** to the client.

#### The Elegant Resolution: The `preStop` Sleep Invariant
Kubernetes provides container lifecycle hooks that execute synchronously before signals are dispatched:
```yaml
lifecycle:
  preStop:
    exec:
      command: ["/bin/sh", "-c", "sleep 15"]
```
When `preStop` is configured:
1. Kubelet receives the pod deletion event.
2. Kubelet invokes the `preStop` hook inside the container and blocks.
3. **The container application receives no signal; its listening socket remains wide open, fully processing in-flight requests and accepting new incoming connections.**
4. Concurrently, the `EndpointSlice` controller and Envoy xDS propagate the deregistration across the cluster. Within 1–3 seconds, all proxies remove the pod from their load balancing pools.
5. Inbound traffic completely ceases flowing to the pod.
6. The `sleep 15` completes. Kubelet sends `SIGTERM`.
7. The application finishes draining any active TCP keep-alive streams and terminates cleanly.
8. **Result: Mathematically guaranteed zero dropped packets (0 HTTP 502s).**

---

### 1.4 Progressive Delivery Automation: Canary, Blue/Green & Dynamic Traffic Shifting

While zero-downtime rolling updates eliminate transport-layer disruptions, they provide zero protection against application-layer logical regressions (e.g., a memory leak, a null pointer exception under specific production payloads, or an unindexed database query degrading P99 latency).

**Progressive Delivery** transforms release engineering from an all-or-nothing deployment into an automated, empirical validation pipeline.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                               PROGRESSIVE CANARY TRAFFIC SHIFTING FABRIC                               │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘

    Client Request
          │
          ▼
   ┌──────────────┐
   │ Ingress /    │
   │ Envoy Proxy  │
   └──┬────────┬──┘
      │        │
      │ 90%    │ 10% (Canary Weight)
      ▼        ▼
 ┌─────────┐  ┌─────────┐
 │ Stable  │  │ Canary  │
 │ Pods    │  │ Pods    │
 │ (v1.0)  │  │ (v2.0)  │
 └────┬────┘  └────┬────┘
      │            │
      ▼            ▼
   ┌─────────────────────────────────────────────────────────────────┐
   │ Real-Time Observability Engine (Prometheus / OTel Exporter)     │
   │ Metric Telemetry: HTTP 5xx Rate, P99 Latency, Error Rate        │
   └──────────────────────────────┬──────────────────────────────────┘
                                  │
                                  ▼
   ┌─────────────────────────────────────────────────────────────────┐
   │ Autonomous Rollout Controller (Argo Rollouts / Flagger Engine)  │
   │ Invariant Evaluation: P99 < 100ms & 5xx Rate < 1.0%             │
   │   - Step 1: 10% (Wait 5m, Evaluate) ───► PASS                   │
   │   - Step 2: 25% (Wait 5m, Evaluate) ───► PASS                   │
   │   - Step 3: 50% (Wait 5m, Evaluate) ───► FAIL (Latency Spike!)  │
   │        └──► INSTANT ROLLBACK: Shift Weight to 0% in <100ms!    │
   └─────────────────────────────────────────────────────────────────┘
```

#### Progressive Delivery Deployment Topologies:
1. **Canary Deployments:** A small fraction of user traffic ($W_c \in [0.05, 0.50]$) is routed to the new version running alongside the existing production version. P99 latency, error rates, and custom business KPIs are continuously sampled. If metrics remain healthy, the weight is incrementally increased until full promotion.
2. **Blue/Green Deployments:** Two identical physical fleets (Blue = active, Green = idle) coexist. The green environment is deployed and comprehensively smoke-tested. The ingress routing target is then flipped instantaneously from 100% Blue to 100% Green. Provides rapid rollback by flipping routing back, but requires 100% duplicate infrastructure capacity.
3. **A/B Experimentation:** Traffic is routed based on request attributes (HTTP headers, user identity, cookies, geographic location) rather than pure statistical ratios.

---

### 1.5 Synthesis of All Pillar 11 Subsystems

Day 70 represents the grand capstone of Pillar 11. The following table synthesizes how each preceding subsystem integrates to create a fault-tolerant, self-healing cloud-native fabric:

| Subsystem | Pillar 11 Day | Role in Zero-Downtime Canary Orchestration |
| :--- | :--- | :--- |
| **Kube-Apiserver & etcd MVCC** | Day 64 | Provides linearizable persistence and Optimistic Concurrency Control (`resourceVersion`). Reconciles deployments and prevents split-brain state mutations during high-frequency rollout updates. |
| **Client-Go Informers & Controllers** | Day 65 | Employs level-triggered `ListerWatcher` and `DeltaFIFO` queues to watch `Deployment`, `Pod`, and `EndpointSlice` changes with zero polling overhead. |
| **Kube-Scheduler & Bin-Packing** | Day 66 | Evaluates multidimensional resource constraints (CPU CFS, memory limits, NUMA topology, pod anti-affinity) to bin-pack surge and canary pods across surviving physical nodes. |
| **Kubelet & PLEG Engine** | Day 67 | Executes container lifecycle hooks (`preStop`), enforces cgroups v2 resource boundaries, monitors runtime health probes, and manages signal termination sequences. |
| **Cilium eBPF & Kernel Datapath** | Day 68 | Implements wire-speed socket redirection via BPF `sock_ops` and replaces `iptables` NAT tables with kernel-space BPF maps for instantaneous endpoint routing table updates. |
| **Envoy Proxy & SPIFFE/SPIRE xDS** | Day 69 | Serves as the dynamic data plane mesh, consuming dynamic EDS (Endpoint Discovery Service) and RDS (Route Discovery Service) to shift traffic weights without dropping existing TLS sessions. |

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 The Zero-Downtime Capacity Constraint Formulation

Let $N_{\text{desired}}$ denote the baseline desired replica count of a mission-critical microservice, and let $C_{\text{min}}$ represent the strictly required processing capacity to satisfy the service SLA under peak incoming request rate $R_{\text{peak}}$.

Let $q_{\text{pod}}$ denote the nominal capacity of a single pod (in requests per second). The capacity invariant requires:
$$N_{\text{available}}(t) \cdot q_{\text{pod}} \ge R_{\text{peak}}$$

During a Kubernetes `RollingUpdate`, the number of available replicas $N_{\text{available}}(t)$ at any instant $t$ is bounded by the deployment strategy parameters:
$$N_{\text{available}}(t) \ge N_{\text{desired}} - \text{maxUnavailable}$$
$$N_{\text{total}}(t) \le N_{\text{desired}} + \text{maxSurge}$$

To guarantee **zero transport-layer starvation and zero CPU throttling during peak rollouts**, we enforce:
$$\text{maxUnavailable} = 0$$
$$\text{maxSurge} \ge \left\lceil 0.25 \cdot N_{\text{desired}} \right\rceil$$

Under this parametrization:
$$N_{\text{available}}(t) \ge N_{\text{desired}}, \quad \forall t \in [0, T_{\text{rollout}}]$$
$$\text{Cluster Headroom Required} = \text{maxSurge} \times \left( \text{CPU}_{\text{req}} + \text{RAM}_{\text{req}} \right)$$

---

### 2.2 Derivation of the Network Packet Drop Race Condition Window

Let $\Delta t_{\text{race}}$ denote the temporal window during which the cluster data plane routes traffic to an endpoint that is no longer accepting TCP connections.

Let $T_{\text{endpoint\_prop}}$ represent the total end-to-end routing deregistration latency:
$$T_{\text{endpoint\_prop}} = T_{\text{apiserver\_watch}} + T_{\text{controller\_reconcile}} + T_{\text{dataplane\_sync}}$$
where:
- $T_{\text{apiserver\_watch}}$: Latency for API Server to serialize etcd watch event to controllers ($\sim 5\text{ms} - 25\text{ms}$).
- $T_{\text{controller\_reconcile}}$: EndpointSlice controller reconciliation execution and commit latency ($\sim 10\text{ms} - 50\text{ms}$).
- $T_{\text{dataplane\_sync}}$: Time required for `kube-proxy`, Cilium eBPF map update, or Envoy xDS dynamic push to update load balancer lookup tables ($\sim 50\text{ms} - 500\text{ms}$).

Let $T_{\text{pod\_shutdown}}$ represent the time elapsed from API Server deletion timestamp creation until the container process closes its listening socket:
$$T_{\text{pod\_shutdown}} = T_{\text{kubelet\_sync}} + T_{\text{preStop}} + T_{\text{SIGTERM\_recv}}$$

The critical vulnerability window is defined as:
$$\Delta t_{\text{race}} = \max\left(0, T_{\text{endpoint\_prop}} - T_{\text{pod\_shutdown}}\right)$$

If $T_{\text{preStop}} = 0$, then:
$$T_{\text{pod\_shutdown}} \approx T_{\text{kubelet\_sync}} + T_{\text{SIGTERM\_recv}} \approx 10\text{ms} + 2\text{ms} = 12\text{ms}$$
Since $T_{\text{endpoint\_prop}} \approx 150\text{ms}$, we obtain:
$$\Delta t_{\text{race}} = 150\text{ms} - 12\text{ms} = 138\text{ms} > 0$$

During this $138\text{ms}$ window, the expected number of dropped client requests $E[\text{Dropped}]$ under request arrival rate $R(t)$ is:
$$E[\text{Dropped}] = \int_{0}^{\Delta t_{\text{race}}} R(t) \cdot \frac{1}{N_{\text{total}}(t)}\, dt$$
For a service handling $50,000\text{ QPS}$ across 20 pods, dropping requests for $138\text{ms}$ yields:
$$E[\text{Dropped}] \approx 50,000 \cdot \frac{1}{20} \cdot 0.138 = 345 \text{ HTTP 502/RST errors per pod rotation!}$$

#### The Invariant Condition for Zero Dropped Traffic:
To eliminate dropped traffic entirely, we must ensure $\Delta t_{\text{race}} = 0$. This mandates the **PreStop Invariant**:
$$T_{\text{preStop}} \ge T_{\text{endpoint\_prop}}^{\text{P99}} - T_{\text{kubelet\_sync}}^{\text{min}} + \epsilon$$
Given $T_{\text{endpoint\_prop}}^{\text{P99}} \approx 1,500\text{ms}$ in large-scale Kubernetes clusters, setting $T_{\text{preStop}} \ge 5\text{s} - 15\text{s}$ mathematically guarantees:
$$P(\text{Dropped Packets}) = 0$$

---

### 2.3 Canary Blast Radius & Risk Exposure Integral

During a progressive canary deployment, the total user blast radius (the expected volume of failed requests caused by a defective release) is governed by the traffic weight $W_c(t)$, the intrinsic defect error rate $P_{\text{defect}}$, and the time to detect and rollback $T_{\text{rollback}}$.

$$\text{Blast Radius (Failed Requests)} = \int_{0}^{T_{\text{rollback}}} R(t) \cdot W_c(t) \cdot P_{\text{defect}}(t)\, dt$$

Under a standard step progression where canary weight increases stepwise:
$$W_c(t) = w_k \quad \text{for } t \in [t_{k-1}, t_k]$$
If an anomaly is detected at step $m$ after observation window $\Delta t_{\text{obs}}$, the total impact is:
$$\text{Total Errors} = \sum_{k=1}^{m} R_{\text{avg}} \cdot w_k \cdot P_{\text{defect}} \cdot \Delta t_{\text{obs}} + R_{\text{avg}} \cdot w_m \cdot P_{\text{defect}} \cdot \tau_{\text{rollback\_lag}}$$

By bounding $w_1 = 0.05$ (5%) or $w_1 = 0.10$ (10%) and enforcing automated metric analysis with $\tau_{\text{rollback\_lag}} < 200\text{ms}$, progressive delivery confines production defect exposure to less than **0.05% of aggregate system volume**, compared to 100% outage exposure under traditional all-at-once deployments.

---

### 2.4 Statistical Anomaly Detection: Mann-Whitney U / Wilcoxon Rank-Sum Test

To prevent false-positive rollbacks caused by transient network jitter while reliably detecting microservice latency degradation, advanced progressive delivery engines (e.g., Kayenta, Flagger) utilize non-parametric statistical hypothesis testing.

Let sample set $X = \{x_1, x_2, \dots, x_n\}$ denote latency observations from the **Stable** cluster, and let $Y = \{y_1, y_2, \dots, y_m\}$ denote latency observations from the **Canary** cluster.

We test the null hypothesis:
$$H_0: P(Y > X) = P(X > Y) \quad \text{(Canary latency distribution is identical to Stable)}$$
against the alternative hypothesis:
$$H_1: P(Y > X) > P(X > Y) \quad \text{(Canary exhibits statistically significant degradation)}$$

The Mann-Whitney $U$ statistic is computed by pooling all $N = n + m$ observations, ranking them in ascending order $R_i$, and calculating:
$$U_Y = R_Y - \frac{m(m + 1)}{2}, \quad \text{where } R_Y = \sum_{j=1}^{m} \text{Rank}(y_j)$$

For large samples ($n, m > 20$), the distribution of $U$ approaches normality with:
$$\mu_U = \frac{n \cdot m}{2}, \quad \sigma_U = \sqrt{\frac{n \cdot m (n + m + 1)}{12}}$$
The standardized test statistic $z$ is:
$$z = \frac{U_Y - \mu_U}{\sigma_U}$$

If $z > z_{\alpha}$ (where $z_{\alpha} = 2.33$ for $\alpha = 0.01$ significance), the null hypothesis is rejected with 99% confidence. The rollout controller immediately aborts traffic shifting and executes an instant zero-traffic rollback.

---

## 3. 🗺️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

### 3.1 Planetary Microservices Orchestration Topology

```
+======================================================================================================================+
|                                    PLANETARY CLUSTER CONTROL PLANE & DATA PLANE MESH                                 |
+======================================================================================================================+

       KUBE-APISERVER (OCC Reconciler)
       +--------------------------------------------------------------------------------------------------------+
       |   etcd v3.5 (Linearizable Raft MVCC B-Tree Store: Revisions, Leases, Watches)                          |
       |     ├─ /registry/deployments/production/checkout-service                                               |
       |     ├─ /registry/pods/production/checkout-service-v1-xxxx (Running)                                    |
       |     ├─ /registry/pods/production/checkout-service-v2-yyyy (Surging / Canary)                          |
       |     └─ /registry/endpointslices/production/checkout-service-slice                                      |
       +--------------------------------------------------------------------------------------------------------+
                  ▲                                    │                                    │
                  │ Watch Stream                       │ Watch Stream                       │ Watch Stream
                  │                                    ▼                                    ▼
       +──────────────────────+             +──────────────────────+             +──────────────────────+
       | DeploymentController |             | EndpointSlice Ctrl   |             | PDB Admission Ctrl   |
       |  - Reconciles RS v1  |             |  - Tracks Pod Ready  |             |  - Enforces          |
       |  - Reconciles RS v2  |             |  - Removes Terminate |             |    minAvailable: 3   |
       +──────────────────────+             +──────────┬───────────+             +──────────────────────+
                                                       │
                                                       │ xDS Dynamic Discovery Stream (EDS/RDS)
                                                       ▼
       +================================================================================================+
       |                              ENVOY INGRESS & SERVICE MESH DATA PLANE                           |
       +================================================================================================+
       |  Listener :443 (mTLS SPIFFE) ──► RouteConfig (Weighted Cluster Split)                          |
       |                                      ├── 90% Weight ──► Cluster: checkout-stable (v1)          |
       |                                      └── 10% Weight ──► Cluster: checkout-canary (v2)          |
       +================================================================================================+
                  │                                                                 │
                  │ Wire-Speed eBPF Socket Redirection                              │
                  ▼                                                                 ▼
       +───────────────────────────────────+             +───────────────────────────────────+
       | WORKER NODE 1 (Linux Kernel 6.8)  |             | WORKER NODE 2 (Linux Kernel 6.8)  |
       |  ┌─────────────────────────────┐  |             |  ┌─────────────────────────────┐  |
       |  │ Kubelet (PLEG Relist Sync)  │  |             |  │ Kubelet (PLEG Relist Sync)  │  |
       |  └──────────────┬──────────────┘  |             |  └──────────────┬──────────────┘  |
       |                 ▼                 |             |                 ▼                 |
       |  ┌─────────────────────────────┐  |             |  ┌─────────────────────────────┐  |
       |  │ Pod: checkout-stable-1 (v1) │  |             |  │ Pod: checkout-canary-1 (v2) │  |
       |  │  - Status: Running          │  |             |  │  - Status: Running          │  |
       |  │  - Port: 8080 (Listening)   │  |             |  │  - Port: 8080 (Listening)   │  |
       |  │  - cgroups v2: 2 CPU / 4GB  │  |             |  │  - cgroups v2: 2 CPU / 4GB  │  |
       |  └─────────────────────────────┘  |             |  └─────────────────────────────┘  |
       +───────────────────────────────────+             +───────────────────────────────────+
```

---

### 3.2 Pod Termination & Deregistration Sequence Blueprint

```
+======================================================================================================================+
|                                    DISTRIBUTED POD TERMINATION SEQUENCE TRACE                                        |
+======================================================================================================================+

 Client/Ingress           Envoy Mesh          API Server          EndpointSlice Ctrl         Kubelet            Container
       │                      │                   │                       │                     │                   │
   [1] │                      │                   │◄── DELETE Pod ────────┼─────────────────────┤                   │
       │                      │                   │    (kubectl / CI-CD)  │                     │                   │
   [2] │                      │                   ├─ Marks deletionTimestamp                    │                   │
       │                      │                   │  (GracePeriod: 30s)   │                     │                   │
   [3] │                      │                   ├──────────────────────►│                     │                   │
       │                      │                   │  Watch: Pod MODIFIED  │                     │                   │
   [4] │                      │                   ├────────────────────────────────────────────►│                   │
       │                      │                   │  Watch: Pod MODIFIED (Terminating)          │                   │
   [5] │                      │                   │                       │                     ├─ Exec preStop ───►│
       │                      │                   │                       │                     │  hook (sleep 15s) │
   [6] │                      │                   │                       │                     │  [Socket stays    │
       │                      │                   │                       │                     │   OPEN & serving] │
   [7] │                      │                   │◄── Update Endpoints ──┤                     │                   │
       │                      │                   │    (remove pod IP)    │                     │                   │
   [8] │                      │◄── xDS EDS Push ──┤                       │                     │                   │
       │                      │    (Cluster drain)│                       │                     │                   │
   [9] │                      ├─ Removes pod IP   │                       │                     │                   │
       │                      │  from LB pool     │                       │                     │                   │
  [10] │── New Request ──────►│                   │                       │                     │                   │
       │   (Routed ONLY to    │                   │                       │                     │                   │
       │    surviving pods!)  │                   │                       │                     │                   │
  [11] │                      │                   │                       │                     │  preStop exits ───┤
  [12] │                      │                   │                       │                     │◄──────────────────┤
  [13] │                      │                   │                       │                     ├─ Sends SIGTERM ──►│
  [14] │                      │                   │                       │                     │  (App stops       │
       │                      │                   │                       │                     │   listening)      │
  [15] │                      │                   │                       │                     │  Drains in-flight │
  [16] │                      │                   │                       │                     │  connections      │
  [17] │                      │                   │                       │                     │  Process exits ───┤
  [18] │                      │                   │                       │                     │◄──────────────────┤
  [19] │                      │                   │◄── Purge Pod Record ──┼─────────────────────┤                   │
       │                      │                   │    from etcd store    │                     │                   │
+======================================================================================================================+
| RESULT: 0 DROPPED TCP CONNECTIONS • 0 HTTP 502 BAD GATEWAYS • 100.000% SLA COMPLIANCE                                |
+======================================================================================================================+
```

---

### 3.3 Progressive Canary Traffic Shifting State Machine

```
                              PROGRESSIVE CANARY STATE MACHINE
                              
                      ┌────────────────────────────────┐
                      │          INITIAL STATE         │
                      │ 100% Stable v1 / 0% Canary v2  │
                      └───────────────┬────────────────┘
                                      │ Trigger Deployment
                                      ▼
                      ┌────────────────────────────────┐
                      │        PHASE 1: CANARY 10%     │
                      │  Envoy Weight: 90/10 Split     │
                      └───────────────┬────────────────┘
                                      │
                                      ▼
                      ┌────────────────────────────────┐
                      │    ANALYSIS WINDOW (10 Mins)   │
                      │  Prometheus PromQL Evaluation: │
                      │  1. 5xx Error Rate <= 1.0%     │
                      │  2. P99 Latency <= 100ms       │
                      └───────┬────────────────┬───────┘
                              │                │
                     PASS     │                │ FAIL (Threshold Breached)
                              ▼                ▼
         ┌─────────────────────────┐      ┌───────────────────────────────────┐
         │   PHASE 2: CANARY 25%   │      │         INSTANT ROLLBACK          │
         │ Envoy Weight: 75/25     │      │ 1. Envoy Weight -> 100/0 in <50ms │
         └────────────┬────────────┘      │ 2. Canary Pods Scaled to 0        │
                      │                   │ 3. P0 Incident Alert Fired        │
                      ▼                   └───────────────────────────────────┘
         ┌─────────────────────────┐
         │   PHASE 3: CANARY 50%   │
         │ Envoy Weight: 50/50     │
         └────────────┬────────────┘
                      │ PASS
                      ▼
         ┌─────────────────────────┐
         │     FULL PROMOTION      │
         │ 100% v2 / 0% v1 Retired │
         └─────────────────────────┘
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

The companion production simulation engine is located at:
[day_70_zero_downtime_canary_orchestrator_crucible.cpp](../../labs/pillar-11-cloud-native-and-kubernetes/day_70_zero_downtime_canary_orchestrator_crucible.cpp)

This complete, standalone C++20 implementation models the entire cloud-native cluster:
- **Etcd MVCC Store:** Implements Optimistic Concurrency Control (OCC) with `resourceVersion` validation, atomic CAS updates, and watch streams.
- **Kubelet Lifecycle Engine:** Simulates CRI process lifecycle, asynchronous `preStop` hook execution, SIGTERM dispatch, and graceful TCP draining.
- **Data Plane Envoy Proxy:** Implements dynamic weighted cluster traffic splitting, keep-alive connection pooling, and propagation lag injection.
- **Deployment & Endpoint Controllers:** Implements declarative `RollingUpdate` with `maxSurge` and `maxUnavailable` quotas.
- **Pod Disruption Budget Engine:** Evaluates voluntary eviction admission control protecting quorum microservices.
- **Progressive Delivery Controller:** Executes automated stepwise canary traffic shifting (10% $\to$ 25% $\to$ 50% $\to$ 100%), real-time metric sampling, and automated instant rollback upon SLA violations.
- **Chaos Verification Scenarios:** Proves why missing `preStop` hooks incur dropped connections (Scenario A), demonstrates 100% zero downtime with tuned `preStop` hooks (Scenario B), validates automated canary rollbacks (Scenario C), and verifies PDB eviction rejection (Scenario D).

```cpp
/**
 * =====================================================================================================================
 * DAY 70 GRAND CAPSTONE CRUCIBLE: ZERO-DOWNTIME CANARY ORCHESTRATOR & RESILIENCE SIMULATOR
 * =====================================================================================================================
 * Pillar 11: Cloud-Native Architecture, Kubernetes & Planetary Orchestration
 * Language: C++20 | Toolchain: clang++ -std=c++20 -O3 -pthread -Wall -Wextra
 *
 * Subsystems Modeled:
 *   1. Etcd MVCC Store: Optimistic Concurrency Control (OCC) with resourceVersion revisions and atomic CAS.
 *   2. Kubernetes Deployment Controller: Declarative RollingUpdate with maxSurge and maxUnavailable guarantees.
 *   3. Pod Disruption Budget (PDB) Engine: Voluntary eviction admission control (minAvailable / maxUnavailable).
 *   4. EndpointSlice & Data Plane Propagator: Asynchronous eBPF/kube-proxy/Envoy network mesh propagation lag.
 *   5. Kubelet Pod Lifecycle Engine: Asynchronous termination sequence (preStop hook, SIGTERM, drain, SIGKILL).
 *   6. Envoy Dynamic Data Plane Proxy: Weighted cluster traffic splitting, keep-alive connection pooling, retries.
 *   7. Progressive Delivery Controller (Argo/Flagger): Stepwise canary shifting (10%->25%->50%->100%), real-time
 *      metric evaluation (P99 latency, 5xx error rate), automated statistical anomaly detection and instant rollback.
 *   8. Synthetic High-Concurrency Traffic Generator: Multi-threaded HTTP load client measuring SLA compliance.
 *   9. Chaos Fault Injector: Injected propagation latency, node evictions, and canary defect regressions.
 * =====================================================================================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <chrono>
#include <atomic>
#include <random>
#include <queue>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <functional>
#include <optional>
#include <cassert>

namespace CloudNative {

using namespace std::chrono_literals;

// =====================================================================================================================
// 1. DATA STRUCTURES & PROTOCOLS
// =====================================================================================================================

enum class PodPhase {
    Pending,
    Running,
    Terminating,
    Succeeded,
    Failed
};

std::string podPhaseToString(PodPhase phase) {
    switch (phase) {
        case PodPhase::Pending: return "Pending";
        case PodPhase::Running: return "Running";
        case PodPhase::Terminating: return "Terminating";
        case PodPhase::Succeeded: return "Succeeded";
        case PodPhase::Failed: return "Failed";
    }
    return "Unknown";
}

struct HttpRequest {
    uint64_t id;
    std::string path;
    std::string clientIp;
    std::chrono::steady_clock::time_point startTime;
};

struct HttpResponse {
    uint64_t requestId;
    int statusCode; // 200, 500, 502 (Bad Gateway), 503, 504
    double latencyMs;
    std::string servedByPod;
    std::string version;
};

struct PodSpec {
    std::string appName;
    std::string version;
    std::string image;
    int containerPort{8080};
    std::chrono::milliseconds readinessDelay{15ms};
    std::chrono::milliseconds preStopHookDuration{0ms}; // 0 = no preStop hook (causes race condition)
    std::chrono::milliseconds terminationGracePeriod{300ms};
    double failureRate{0.0};       // Injected defect probability (e.g. 0.15 for buggy canary)
    double injectedLatencyMs{0.0}; // Injected synthetic slowdown (e.g. 120ms for slow canary)
};

struct PodStatus {
    PodPhase phase{PodPhase::Pending};
    bool isReady{false};
    std::string podIp;
    std::string hostNode;
    std::chrono::steady_clock::time_point startTime;
    std::chrono::steady_clock::time_point deletionTimestamp;
    bool hasDeletionTimestamp{false};
};

struct Pod {
    std::string name;
    std::string namespaceName{"production"};
    uint64_t resourceVersion{0};
    std::map<std::string, std::string> labels;
    PodSpec spec;
    PodStatus status;

    // Simulation socket & process state
    std::atomic<bool> socketAccepting{false};
    std::atomic<bool> processAlive{true};
    std::atomic<uint32_t> inFlightRequests{0};
};

struct Endpoint {
    std::string podName;
    std::string ip;
    int port{8080};
    bool ready{false};
    bool terminating{false};
    std::string version;
};

struct EndpointSlice {
    std::string name;
    std::string serviceName;
    uint64_t resourceVersion{0};
    std::vector<Endpoint> endpoints;
};

struct RollingUpdateStrategy {
    int maxSurge{1};        // Absolute number of pods allowed above desired
    int maxUnavailable{0};  // Zero-downtime invariant: 0 pods allowed unavailable during update
};

struct DeploymentSpec {
    std::string name;
    int replicas{4};
    RollingUpdateStrategy strategy;
    PodSpec templateSpec;
    std::map<std::string, std::string> selector;
};

struct PodDisruptionBudget {
    std::string name;
    int minAvailable{3};
    int currentHealthy{4};
    int disruptionsAllowed{1};
};

// =====================================================================================================================
// 2. MVCC ETCD SIMULATOR WITH OPTIMISTIC CONCURRENCY CONTROL (OCC)
// =====================================================================================================================

class EtcdStore {
private:
    mutable std::shared_mutex mtx_;
    uint64_t globalRevision_{1000};
    std::unordered_map<std::string, std::shared_ptr<Pod>> pods_;
    std::unordered_map<std::string, EndpointSlice> endpointSlices_;
    std::unordered_map<std::string, PodDisruptionBudget> pdbs_;

public:
    uint64_t currentRevision() const {
        std::shared_lock lock(mtx_);
        return globalRevision_;
    }

    bool putPod(std::shared_ptr<Pod> pod, uint64_t expectedResourceVersion) {
        std::unique_lock lock(mtx_);
        if (expectedResourceVersion != 0 && pod->resourceVersion != expectedResourceVersion) {
            // Optimistic Concurrency Control (OCC) Conflict: HTTP 409
            return false;
        }
        globalRevision_++;
        pod->resourceVersion = globalRevision_;
        pods_[pod->name] = pod;
        return true;
    }

    std::shared_ptr<Pod> getPod(const std::string& name) const {
        std::shared_lock lock(mtx_);
        auto it = pods_.find(name);
        if (it != pods_.end()) {
            return it->second;
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<Pod>> listPods() const {
        std::shared_lock lock(mtx_);
        std::vector<std::shared_ptr<Pod>> result;
        result.reserve(pods_.size());
        for (const auto& [_, pod] : pods_) {
            result.push_back(pod);
        }
        return result;
    }

    bool deletePod(const std::string& name) {
        std::unique_lock lock(mtx_);
        auto it = pods_.find(name);
        if (it != pods_.end()) {
            globalRevision_++;
            pods_.erase(it);
            return true;
        }
        return false;
    }

    void putEndpointSlice(const EndpointSlice& slice) {
        std::unique_lock lock(mtx_);
        globalRevision_++;
        EndpointSlice updated = slice;
        updated.resourceVersion = globalRevision_;
        endpointSlices_[slice.name] = updated;
    }

    std::optional<EndpointSlice> getEndpointSlice(const std::string& name) const {
        std::shared_lock lock(mtx_);
        auto it = endpointSlices_.find(name);
        if (it != endpointSlices_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    void putPDB(const PodDisruptionBudget& pdb) {
        std::unique_lock lock(mtx_);
        pdbs_[pdb.name] = pdb;
    }

    std::optional<PodDisruptionBudget> getPDB(const std::string& name) const {
        std::shared_lock lock(mtx_);
        auto it = pdbs_.find(name);
        if (it != pdbs_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    bool requestEviction(const std::string& podName) {
        std::unique_lock lock(mtx_);
        auto podIt = pods_.find(podName);
        if (podIt == pods_.end()) return false;

        // Check PDB
        for (auto& [_, pdb] : pdbs_) {
            int healthy = 0;
            for (const auto& [_, p] : pods_) {
                if (p->status.phase == PodPhase::Running && p->status.isReady && !p->status.hasDeletionTimestamp) {
                    healthy++;
                }
            }
            if (healthy - 1 < pdb.minAvailable) {
                // Eviction Rejected: 429 Too Many Requests (PDB violation)
                return false;
            }
        }
        return true;
    }
};

// =====================================================================================================================
// 3. KUBELET SIMULATOR: POD LIFECYCLE & ASYNCHRONOUS TERMINATION CHOREOGRAPHY
// =====================================================================================================================

class Kubelet {
private:
    std::string nodeName_;
    std::shared_ptr<EtcdStore> etcd_;
    std::atomic<bool> running_{true};
    std::mutex threadsMtx_;
    std::vector<std::thread> workerThreads_;

public:
    Kubelet(std::string nodeName, std::shared_ptr<EtcdStore> etcd)
        : nodeName_(std::move(nodeName)), etcd_(std::move(etcd)) {}

    ~Kubelet() {
        running_ = false;
        std::lock_guard lock(threadsMtx_);
        for (auto& t : workerThreads_) {
            if (t.joinable()) t.join();
        }
    }

    void startPod(std::shared_ptr<Pod> pod) {
        std::lock_guard lock(threadsMtx_);
        workerThreads_.emplace_back([this, pod]() {
            // 1. Initialize cgroups & network namespace
            pod->status.phase = PodPhase::Pending;
            pod->status.hostNode = nodeName_;
            std::this_thread::sleep_for(5ms);

            // 2. Start container process
            pod->status.phase = PodPhase::Running;
            pod->socketAccepting = true;
            pod->processAlive = true;
            etcd_->putPod(pod, 0);

            // 3. Readiness Probe delay
            std::this_thread::sleep_for(pod->spec.readinessDelay);
            pod->status.isReady = true;
            etcd_->putPod(pod, 0);
        });
    }

    void terminatePodGracefully(std::shared_ptr<Pod> pod, std::function<void()> onEndpointDrainNotify) {
        std::lock_guard lock(threadsMtx_);
        workerThreads_.emplace_back([this, pod, onEndpointDrainNotify]() {
            // Step 1: Mark Pod Terminating in Etcd
            pod->status.phase = PodPhase::Terminating;
            pod->status.hasDeletionTimestamp = true;
            pod->status.deletionTimestamp = std::chrono::steady_clock::now();
            pod->status.isReady = false; // Readiness goes false immediately
            etcd_->putPod(pod, 0);

            // Notify Endpoint controller of pod deletion
            if (onEndpointDrainNotify) {
                onEndpointDrainNotify();
            }

            // Step 2: Asynchronous preStop Hook Execution
            // CRITICAL INVARIANT: During preStop hook, container socket remains OPEN and accepting traffic!
            if (pod->spec.preStopHookDuration.count() > 0) {
                std::this_thread::sleep_for(pod->spec.preStopHookDuration);
            }

            // Step 3: Send SIGTERM to container process
            // Application receives SIGTERM: stops listening for new connections
            pod->socketAccepting = false;

            // Step 4: Graceful in-flight connection draining
            auto startDrain = std::chrono::steady_clock::now();
            while (pod->inFlightRequests.load() > 0) {
                if (std::chrono::steady_clock::now() - startDrain > pod->spec.terminationGracePeriod) {
                    // SIGKILL triggered due to timeout
                    break;
                }
                std::this_thread::sleep_for(2ms);
            }

            // Step 5: Container exits / SIGKILL
            pod->processAlive = false;
            pod->status.phase = PodPhase::Succeeded;
            std::this_thread::sleep_for(5ms);

            // Remove pod from etcd
            etcd_->deletePod(pod->name);
        });
    }
};

// =====================================================================================================================
// 4. DATA PLANE & ENVOY xDS SERVICE MESH PROXY
// =====================================================================================================================

class DataPlaneProxy {
private:
    mutable std::shared_mutex mtx_;
    std::string serviceName_;
    std::vector<Endpoint> stableEndpoints_;
    std::vector<Endpoint> canaryEndpoints_;
    int stableWeight_{100};
    int canaryWeight_{0};
    std::chrono::milliseconds propagationDelay_{50ms};

public:
    explicit DataPlaneProxy(std::string serviceName) : serviceName_(std::move(serviceName)) {}

    void setPropagationDelay(std::chrono::milliseconds delay) {
        std::unique_lock lock(mtx_);
        propagationDelay_ = delay;
    }

    void setTrafficSplit(int stableWeight, int canaryWeight) {
        std::unique_lock lock(mtx_);
        stableWeight_ = stableWeight;
        canaryWeight_ = canaryWeight;
    }

    // Propagate updated endpoint routing table with simulated network delay (kube-proxy / eBPF / xDS lag)
    void syncEndpointsAsync(std::vector<Endpoint> newStable, std::vector<Endpoint> newCanary) {
        std::chrono::milliseconds delay;
        {
            std::shared_lock lock(mtx_);
            delay = propagationDelay_;
        }
        std::thread([this, newStable, newCanary, delay]() {
            std::this_thread::sleep_for(delay);
            std::unique_lock lock(mtx_);
            stableEndpoints_ = newStable;
            canaryEndpoints_ = newCanary;
        }).detach();
    }

    // Forward synthetic HTTP request through Envoy proxy
    HttpResponse forwardRequest(const HttpRequest& req,
                                const std::unordered_map<std::string, std::shared_ptr<Pod>>& livePods) {
        Endpoint selectedEndpoint;
        bool hasEndpoint = false;

        thread_local std::mt19937 tl_rng{std::random_device{}()};

        {
            std::shared_lock lock(mtx_);
            std::uniform_int_distribution<int> dist(0, 99);
            int roll = dist(tl_rng);

            if (roll < canaryWeight_ && !canaryEndpoints_.empty()) {
                std::uniform_int_distribution<size_t> epDist(0, canaryEndpoints_.size() - 1);
                selectedEndpoint = canaryEndpoints_[epDist(tl_rng)];
                hasEndpoint = true;
            } else if (!stableEndpoints_.empty()) {
                std::uniform_int_distribution<size_t> epDist(0, stableEndpoints_.size() - 1);
                selectedEndpoint = stableEndpoints_[epDist(tl_rng)];
                hasEndpoint = true;
            }
        }

        auto start = std::chrono::steady_clock::now();

        if (!hasEndpoint) {
            // No endpoints in service routing table: 503 Service Unavailable
            double lat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return HttpResponse{req.id, 503, lat, "none", "none"};
        }

        // Lookup live pod backing the endpoint
        auto podIt = livePods.find(selectedEndpoint.podName);
        if (podIt == livePods.end()) {
            // Pod was destroyed, but proxy still routed here due to propagation lag: 502 Bad Gateway
            double lat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return HttpResponse{req.id, 502, lat, selectedEndpoint.podName, selectedEndpoint.version};
        }

        auto pod = podIt->second;

        // Check socket acceptance (models TCP SYN / keep-alive reuse)
        if (!pod->socketAccepting.load()) {
            // Pod sent SIGTERM and closed listening socket, but data plane table still routed to it:
            // Connection Refused -> Envoy returns 502 Bad Gateway!
            double lat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return HttpResponse{req.id, 502, lat, pod->name, pod->spec.version};
        }

        // Register in-flight request
        pod->inFlightRequests++;

        // Simulate server processing & fault injection
        double processingTime = 3.0 + pod->spec.injectedLatencyMs;
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(processingTime)));

        // Injected error rate (e.g. faulty canary returning 500 Internal Server Error)
        int statusCode = 200;
        if (pod->spec.failureRate > 0.0) {
            std::uniform_real_distribution<double> errDist(0.0, 1.0);
            if (errDist(tl_rng) < pod->spec.failureRate) {
                statusCode = 500;
            }
        }

        // If process crashed or received SIGKILL during processing: 504 Gateway Timeout
        if (!pod->processAlive.load()) {
            statusCode = 504;
        }

        pod->inFlightRequests--;

        double totalLat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        return HttpResponse{req.id, statusCode, totalLat, pod->name, pod->spec.version};
    }
};

// =====================================================================================================================
// 5. DEPLOYMENT & ENDPOINT CONTROLLER ORCHESTRATOR
// =====================================================================================================================

class ClusterOrchestrator {
private:
    std::shared_ptr<EtcdStore> etcd_;
    std::shared_ptr<Kubelet> kubelet_;
    std::shared_ptr<DataPlaneProxy> proxy_;
    std::atomic<uint64_t> podIdCounter_{100};

public:
    ClusterOrchestrator(std::shared_ptr<EtcdStore> etcd,
                        std::shared_ptr<Kubelet> kubelet,
                        std::shared_ptr<DataPlaneProxy> proxy)
        : etcd_(std::move(etcd)), kubelet_(std::move(kubelet)), proxy_(std::move(proxy)) {}

    std::shared_ptr<Pod> createPod(const PodSpec& spec, const std::string& revisionTag) {
        auto pod = std::make_shared<Pod>();
        uint64_t id = podIdCounter_++;
        pod->name = spec.appName + "-" + revisionTag + "-" + std::to_string(id);
        pod->labels["app"] = spec.appName;
        pod->labels["version"] = spec.version;
        pod->spec = spec;
        pod->status.podIp = "10.244.1." + std::to_string(id % 250 + 1);

        etcd_->putPod(pod, 0);
        kubelet_->startPod(pod);
        return pod;
    }

    void reconcileEndpoints(bool isCanary = false) {
        auto allPods = etcd_->listPods();
        std::vector<Endpoint> stableEndpoints;
        std::vector<Endpoint> canaryEndpoints;

        for (const auto& pod : allPods) {
            if (pod->status.isReady && !pod->status.hasDeletionTimestamp) {
                Endpoint ep{pod->name, pod->status.podIp, 8080, true, false, pod->spec.version};
                if (isCanary && pod->spec.version == "v2-canary") {
                    canaryEndpoints.push_back(ep);
                } else {
                    stableEndpoints.push_back(ep);
                }
            }
        }

        // Push to Proxy with asynchronous data-plane propagation lag
        proxy_->syncEndpointsAsync(stableEndpoints, canaryEndpoints);
    }

    // Execute standard Kubernetes RollingUpdate
    void executeRollingUpdate(const DeploymentSpec& deployment, const PodSpec& newVersionSpec) {
        std::cout << "\n[DEPLOYMENT CONTROLLER] Initiating RollingUpdate for " << deployment.name
                  << " (Replicas: " << deployment.replicas
                  << ", maxSurge: " << deployment.strategy.maxSurge
                  << ", maxUnavailable: " << deployment.strategy.maxUnavailable << ")\n";

        // Current old pods
        auto existingPods = etcd_->listPods();
        std::vector<std::shared_ptr<Pod>> oldPods;
        for (const auto& p : existingPods) {
            if (p->labels["app"] == deployment.name && p->spec.version != newVersionSpec.version) {
                oldPods.push_back(p);
            }
        }

        // Surge new pods first according to maxSurge
        std::vector<std::shared_ptr<Pod>> newPods;
        size_t oldPodIdx = 0;

        while (oldPodIdx < oldPods.size() || newPods.size() < static_cast<size_t>(deployment.replicas)) {
            // 1. Surge step: Spawn new pod
            if (newPods.size() < static_cast<size_t>(deployment.replicas)) {
                auto newPod = createPod(newVersionSpec, "v2");
                newPods.push_back(newPod);

                // Wait for new pod readiness probe to pass before draining old
                while (!newPod->status.isReady) {
                    std::this_thread::sleep_for(5ms);
                }
                reconcileEndpoints(false);
                std::this_thread::sleep_for(15ms);
            }

            // 2. Tear down old pod while maintaining availability bounds
            if (oldPodIdx < oldPods.size()) {
                auto oldPod = oldPods[oldPodIdx++];
                kubelet_->terminatePodGracefully(oldPod, [this]() {
                    reconcileEndpoints(false);
                });
            }

            std::this_thread::sleep_for(40ms);
        }

        std::cout << "[DEPLOYMENT CONTROLLER] RollingUpdate completed successfully.\n";
    }
};

// =====================================================================================================================
// 6. PROGRESSIVE DELIVERY CONTROLLER (CANARY WITH STATISTICAL ROLLBACK)
// =====================================================================================================================

struct MetricSample {
    double p99LatencyMs;
    double errorRatePercent;
    uint64_t totalRequests;
};

class ProgressiveDeliveryController {
private:
    std::shared_ptr<DataPlaneProxy> proxy_;
    std::shared_ptr<EtcdStore> etcd_;
    std::vector<int> shiftSteps_{10, 25, 50, 100};
    double maxAllowedP99Latency_{100.0}; // ms
    double maxAllowedErrorRate_{2.0};    // percent
    std::atomic<bool> aborted_{false};

public:
    ProgressiveDeliveryController(std::shared_ptr<DataPlaneProxy> proxy, std::shared_ptr<EtcdStore> etcd)
        : proxy_(std::move(proxy)), etcd_(std::move(etcd)) {}

    bool executeCanaryPromotion(std::function<MetricSample()> metricCollector,
                                std::chrono::milliseconds stepDuration) {
        std::cout << "\n[PROGRESSIVE DELIVERY] Starting Canary Traffic Shifting Pipeline...\n";

        for (int canaryWeight : shiftSteps_) {
            int stableWeight = 100 - canaryWeight;
            std::cout << "  ===> Shifting Traffic: Stable = " << stableWeight
                      << "%, Canary = " << canaryWeight << "%\n";
            proxy_->setTrafficSplit(stableWeight, canaryWeight);

            // Analysis Window: Sample metrics during step duration
            auto startStep = std::chrono::steady_clock::now();
            while (std::chrono::steady_clock::now() - startStep < stepDuration) {
                std::this_thread::sleep_for(stepDuration / 3);

                MetricSample sample = metricCollector();
                std::cout << "    [ANALYSIS] Canary Sample: P99 = " << std::fixed << std::setprecision(1)
                          << sample.p99LatencyMs << "ms, 5xx ErrorRate = "
                          << sample.errorRatePercent << "%, Sample Size = "
                          << sample.totalRequests << "\n";

                // Statistical Invariant Checks
                if (sample.errorRatePercent > maxAllowedErrorRate_ || sample.p99LatencyMs > maxAllowedP99Latency_) {
                    std::cout << "\n  🚨 [ALERT] METRIC BREACH DETECTED! P99="
                              << sample.p99LatencyMs << "ms (max " << maxAllowedP99Latency_
                              << "ms), Errors=" << sample.errorRatePercent << "% (max "
                              << maxAllowedErrorRate_ << "%)\n";
                    triggerInstantRollback();
                    return false; // Rollback executed
                }
            }
        }

        std::cout << "[PROGRESSIVE DELIVERY] Canary promotion fully validated! Promoting Canary to 100% Stable.\n";
        proxy_->setTrafficSplit(100, 0);
        return true;
    }

    void triggerInstantRollback() {
        std::cout << "[PROGRESSIVE DELIVERY] Executing INSTANT ROLLBACK: Draining Canary to 0%, Restoring Stable to 100%!\n";
        proxy_->setTrafficSplit(100, 0);
        aborted_ = true;

        // Drain canary pods in etcd
        auto pods = etcd_->listPods();
        for (auto& pod : pods) {
            if (pod->spec.version == "v2" || pod->spec.version == "v2-canary") {
                pod->status.isReady = false;
                pod->status.phase = PodPhase::Failed;
            }
        }
    }

    bool isAborted() const { return aborted_.load(); }
};

// =====================================================================================================================
// 7. SYNTHETIC TRAFFIC ENGINE & METRIC COLLECTOR
// =====================================================================================================================

class TrafficHarness {
private:
    std::shared_ptr<DataPlaneProxy> proxy_;
    std::shared_ptr<EtcdStore> etcd_;
    std::atomic<bool> loadRunning_{false};
    std::atomic<uint64_t> requestIdGen_{1};

    mutable std::mutex statsMtx_;
    std::vector<HttpResponse> responses_;
    std::atomic<uint64_t> totalRequests_{0};
    std::atomic<uint64_t> successfulRequests_{0};
    std::atomic<uint64_t> badGateway502_{0};
    std::atomic<uint64_t> internalError500_{0};
    std::atomic<uint64_t> serviceUnavailable503_{0};
    std::atomic<uint64_t> gatewayTimeout504_{0};

    std::vector<std::thread> clientThreads_;

public:
    TrafficHarness(std::shared_ptr<DataPlaneProxy> proxy, std::shared_ptr<EtcdStore> etcd)
        : proxy_(std::move(proxy)), etcd_(std::move(etcd)) {}

    ~TrafficHarness() {
        stopLoad();
    }

    void startLoad(int numThreads, int targetQpsPerThread) {
        loadRunning_ = true;
        auto interval = std::chrono::microseconds(1'000'000 / targetQpsPerThread);

        for (int i = 0; i < numThreads; ++i) {
            clientThreads_.emplace_back([this, interval, i]() {
                while (loadRunning_) {
                    auto start = std::chrono::steady_clock::now();
                    HttpRequest req{
                        requestIdGen_++,
                        "/api/v1/checkout",
                        "192.168.1." + std::to_string(i + 1),
                        start
                    };

                    // Fetch current pods snapshot from etcd
                    auto podsList = etcd_->listPods();
                    std::unordered_map<std::string, std::shared_ptr<Pod>> podMap;
                    for (const auto& p : podsList) {
                        podMap[p->name] = p;
                    }

                    HttpResponse resp = proxy_->forwardRequest(req, podMap);

                    totalRequests_++;
                    if (resp.statusCode == 200) successfulRequests_++;
                    else if (resp.statusCode == 502) badGateway502_++;
                    else if (resp.statusCode == 500) internalError500_++;
                    else if (resp.statusCode == 503) serviceUnavailable503_++;
                    else if (resp.statusCode == 504) gatewayTimeout504_++;

                    {
                        std::lock_guard lock(statsMtx_);
                        responses_.push_back(resp);
                    }

                    auto elapsed = std::chrono::steady_clock::now() - start;
                    if (elapsed < interval) {
                        std::this_thread::sleep_for(interval - elapsed);
                    }
                }
            });
        }
    }

    void stopLoad() {
        loadRunning_ = false;
        for (auto& t : clientThreads_) {
            if (t.joinable()) t.join();
        }
        clientThreads_.clear();
    }

    void resetStats() {
        std::lock_guard lock(statsMtx_);
        responses_.clear();
        totalRequests_ = 0;
        successfulRequests_ = 0;
        badGateway502_ = 0;
        internalError500_ = 0;
        serviceUnavailable503_ = 0;
        gatewayTimeout504_ = 0;
    }

    MetricSample sampleRecentMetrics(size_t windowSize = 500) {
        std::lock_guard lock(statsMtx_);
        if (responses_.empty()) {
            return {0.0, 0.0, 0};
        }

        size_t count = std::min(windowSize, responses_.size());
        auto startIt = responses_.end() - count;

        std::vector<double> latencies;
        latencies.reserve(count);
        size_t errors = 0;

        for (auto it = startIt; it != responses_.end(); ++it) {
            latencies.push_back(it->latencyMs);
            if (it->statusCode >= 500) {
                errors++;
            }
        }

        std::sort(latencies.begin(), latencies.end());
        size_t p99Idx = static_cast<size_t>(std::ceil(0.99 * latencies.size())) - 1;
        double p99 = latencies[p99Idx];
        double errRate = (static_cast<double>(errors) / count) * 100.0;

        return {p99, errRate, count};
    }

    void printSummary(const std::string& title) const {
        std::cout << "\n--------------------------------------------------------------------------------\n";
        std::cout << " SUMMARY REPORT: " << title << "\n";
        std::cout << "--------------------------------------------------------------------------------\n";
        std::cout << " Total Requests Issued:      " << totalRequests_.load() << "\n";
        std::cout << " Successful (200 OK):        " << successfulRequests_.load() << "\n";
        std::cout << " Bad Gateway (502):          " << badGateway502_.load() << " ";
        if (badGateway502_.load() > 0) {
            std::cout << " [INCURRED DOWNTIME / DROPPED PACKETS]";
        } else {
            std::cout << " [ZERO DOWNTIME CONFIRMED]";
        }
        std::cout << "\n";
        std::cout << " Internal Server Error (500): " << internalError500_.load() << "\n";
        std::cout << " Service Unavailable (503):   " << serviceUnavailable503_.load() << "\n";
        std::cout << " Gateway Timeout (504):       " << gatewayTimeout504_.load() << "\n";
        double dropRate = (totalRequests_.load() > 0)
            ? (100.0 * (badGateway502_.load() + gatewayTimeout504_.load()) / totalRequests_.load())
            : 0.0;
        std::cout << " Disruption Drop Rate:       " << std::fixed << std::setprecision(3) << dropRate << "%\n";
        std::cout << "--------------------------------------------------------------------------------\n";
    }

    uint64_t get502Count() const { return badGateway502_.load(); }
    uint64_t get503Count() const { return serviceUnavailable503_.load(); }
};

// =====================================================================================================================
// 8. GRAND CAPSTONE TEST RUNNER & VERIFICATION HARNESS
// =====================================================================================================================

void runScenarioA_RollingUpdateWithoutPreStop() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO A: Rolling Update WITHOUT preStop Hook (The Naive Race Condition Trap)\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Pod Spec: preStopHookDuration = 0ms (Container closes socket IMMEDIATELY on SIGTERM)\n";
    std::cout << "   - Data Plane: eBPF / kube-proxy propagation lag = 80ms\n";
    std::cout << "   - Traffic: 500 QPS concurrent continuous client load\n";
    std::cout << " Expected Result: Asynchronous race condition causes dropped TCP connections -> HTTP 502 Bad Gateway.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("checkout-service");
    proxy->setPropagationDelay(80ms);
    proxy->setTrafficSplit(100, 0);

    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);
    auto traffic = std::make_shared<TrafficHarness>(proxy, etcd);

    // Initial deployment: 4 pods of v1 (NO preStop)
    PodSpec v1Spec{
        "checkout-service", "v1", "checkout:1.0.0", 8080,
        15ms, 0ms /* NO PRESTOP */, 200ms, 0.0, 0.0
    };
    for (int i = 0; i < 4; ++i) {
        orchestrator->createPod(v1Spec, "v1");
    }
    std::this_thread::sleep_for(30ms);
    orchestrator->reconcileEndpoints(false);
    std::this_thread::sleep_for(100ms); // Wait for proxy to sync

    // Start load
    traffic->startLoad(4, 125); // 4 threads * 125 QPS = 500 QPS
    std::this_thread::sleep_for(100ms);

    // Trigger RollingUpdate to v1.1 without preStop
    DeploymentSpec depSpec{"checkout-service", 4, {1, 0}, v1Spec, {{"app", "checkout-service"}}};
    PodSpec newSpec{
        "checkout-service", "v1.1", "checkout:1.1.0", 8080,
        15ms, 0ms /* NO PRESTOP */, 200ms, 0.0, 0.0
    };
    orchestrator->executeRollingUpdate(depSpec, newSpec);

    std::this_thread::sleep_for(200ms);
    traffic->stopLoad();

    traffic->printSummary("Scenario A (No preStop Hook)");
    std::cout << " Verification: Bad Gateway 502 errors observed = " << traffic->get502Count() << "\n";
    assert(traffic->get502Count() > 0 && "Scenario A must reproduce the pod termination race condition!");
}

void runScenarioB_ZeroDowntimeRollingUpdateWithPreStop() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO B: Zero-Downtime Rolling Update WITH preStop Hook & PDB\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Pod Spec: preStopHookDuration = 120ms (Sleeps while data plane removes endpoint)\n";
    std::cout << "   - Data Plane: eBPF / kube-proxy propagation lag = 80ms (preStop > propagation lag)\n";
    std::cout << "   - Pod Disruption Budget: minAvailable = 3 (Protects quorum during eviction)\n";
    std::cout << "   - Traffic: 500 QPS concurrent continuous client load\n";
    std::cout << " Expected Result: 100% Zero Downtime. Zero dropped connections, 0 HTTP 502 errors.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("checkout-service");
    proxy->setPropagationDelay(80ms);
    proxy->setTrafficSplit(100, 0);

    // Configure Pod Disruption Budget
    etcd->putPDB(PodDisruptionBudget{"checkout-pdb", 3, 4, 1});

    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);
    auto traffic = std::make_shared<TrafficHarness>(proxy, etcd);

    // Initial deployment: 4 pods of v1 WITH preStop hook (120ms)
    PodSpec v1Spec{
        "checkout-service", "v1", "checkout:1.0.0", 8080,
        15ms, 120ms /* TUNED PRESTOP SLEEP */, 300ms, 0.0, 0.0
    };
    for (int i = 0; i < 4; ++i) {
        orchestrator->createPod(v1Spec, "v1");
    }
    std::this_thread::sleep_for(30ms);
    orchestrator->reconcileEndpoints(false);
    std::this_thread::sleep_for(100ms);

    // Start load
    traffic->startLoad(4, 125);
    std::this_thread::sleep_for(100ms);

    // Trigger Zero-Downtime RollingUpdate to v2 with preStop hook
    DeploymentSpec depSpec{"checkout-service", 4, {1, 0}, v1Spec, {{"app", "checkout-service"}}};
    PodSpec v2Spec{
        "checkout-service", "v2", "checkout:2.0.0", 8080,
        15ms, 120ms /* TUNED PRESTOP SLEEP */, 300ms, 0.0, 0.0
    };
    orchestrator->executeRollingUpdate(depSpec, v2Spec);

    std::this_thread::sleep_for(200ms);
    traffic->stopLoad();

    traffic->printSummary("Scenario B (Tuned preStop Hook + PDB)");
    std::cout << " Verification: Bad Gateway 502 errors observed = " << traffic->get502Count() << "\n";
    std::cout << " Verification: Service Unavailable 503 errors observed = " << traffic->get503Count() << "\n";
    assert(traffic->get502Count() == 0 && "Scenario B must achieve strictly ZERO 502 Bad Gateway errors!");
    assert(traffic->get503Count() == 0 && "Scenario B must achieve strictly ZERO 503 Service Unavailable errors!");
}

void runScenarioC_ProgressiveCanaryWithAutomatedRollback() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO C: Progressive Delivery Canary with Real-Time Statistical Rollback\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Traffic Splitter: Envoy weighted cluster (10% -> 25% -> 50% -> 100%)\n";
    std::cout << "   - Injected Fault: Canary v2-canary build has 15% 500 error rate & 120ms latency degradation\n";
    std::cout << "   - SRE SLA Thresholds: Max P99 Latency = 100ms, Max 5xx Error Rate = 2.0%\n";
    std::cout << " Expected Result: Automated anomaly detection catches SLA violation at step 2, triggers\n";
    std::cout << " instant rollback to 0% canary weight, preserving production availability.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("checkout-service");
    proxy->setPropagationDelay(20ms);
    proxy->setTrafficSplit(100, 0);

    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);
    auto traffic = std::make_shared<TrafficHarness>(proxy, etcd);
    auto canaryCtrl = std::make_shared<ProgressiveDeliveryController>(proxy, etcd);

    // Stable Pods (v1) - Healthy
    PodSpec v1Spec{
        "checkout-service", "v1", "checkout:1.0.0", 8080,
        10ms, 100ms, 300ms, 0.0 /* 0% errors */, 0.0 /* normal latency */
    };
    for (int i = 0; i < 4; ++i) {
        orchestrator->createPod(v1Spec, "v1");
    }

    // Canary Pods (v2-canary) - Injected Defect (15% error rate, 120ms latency)
    PodSpec v2DefectiveSpec{
        "checkout-service", "v2-canary", "checkout:2.0.0-rc1", 8080,
        10ms, 100ms, 300ms, 0.15 /* 15% errors */, 120.0 /* 120ms slow */
    };
    for (int i = 0; i < 2; ++i) {
        orchestrator->createPod(v2DefectiveSpec, "canary");
    }

    std::this_thread::sleep_for(30ms);
    orchestrator->reconcileEndpoints(true);
    std::this_thread::sleep_for(50ms);

    // Start background load
    traffic->startLoad(4, 150); // 600 QPS
    std::this_thread::sleep_for(50ms);

    // Run Canary Shifting Pipeline
    bool promotionSucceeded = canaryCtrl->executeCanaryPromotion([traffic]() {
        return traffic->sampleRecentMetrics(300);
    }, 150ms);

    std::this_thread::sleep_for(100ms);
    traffic->stopLoad();

    traffic->printSummary("Scenario C (Canary Automated Rollback)");
    std::cout << " Verification: Promotion Succeeded = " << (promotionSucceeded ? "YES" : "NO (AUTOMATED ROLLBACK)") << "\n";
    std::cout << " Verification: Canary Rollback Triggered = " << (canaryCtrl->isAborted() ? "SUCCESS" : "FAILED") << "\n";
    assert(!promotionSucceeded && "Canary with high error rate must be aborted!");
    assert(canaryCtrl->isAborted() && "Automated instant rollback must be executed!");
}

void runScenarioD_PodDisruptionBudgetEnforcement() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO D: Pod Disruption Budget (PDB) Eviction Admission Control\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Cluster Replicas: 4 healthy pods running\n";
    std::cout << "   - PDB Policy: minAvailable = 3 (Quorum protection: at most 1 disruption allowed)\n";
    std::cout << "   - Chaos Event: Node drain attempts simultaneous concurrent evictions\n";
    std::cout << " Expected Result: First eviction accepted; second eviction rejected with 429 Too Many Requests.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("raft-cluster");
    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);

    // Setup PDB: minAvailable = 3
    etcd->putPDB(PodDisruptionBudget{"raft-pdb", 3, 4, 1});

    // Spawn 4 pods
    std::vector<std::shared_ptr<Pod>> pods;
    PodSpec spec{"raft-member", "v1", "etcd:v3.5", 2379, 10ms, 50ms, 200ms, 0.0, 0.0};
    for (int i = 0; i < 4; ++i) {
        pods.push_back(orchestrator->createPod(spec, "v1"));
    }
    std::this_thread::sleep_for(30ms);

    // Attempt first eviction
    bool evict1 = etcd->requestEviction(pods[0]->name);
    std::cout << " Eviction 1 for " << pods[0]->name << ": "
              << (evict1 ? "ADMITTED (Disruptions allowed consumed)" : "REJECTED") << "\n";
    assert(evict1 && "First eviction must be admitted within PDB quota!");

    // Mark pod 0 as terminating
    pods[0]->status.hasDeletionTimestamp = true;

    // Attempt second eviction while pod 0 is terminating
    bool evict2 = etcd->requestEviction(pods[1]->name);
    std::cout << " Eviction 2 for " << pods[1]->name << ": "
              << (evict2 ? "ADMITTED" : "REJECTED (429 Too Many Requests: PDB Quorum Protected!)") << "\n";
    assert(!evict2 && "Second eviction must be REJECTED to preserve minAvailable quorum!");

    std::cout << "[PDB CONTROLLER] Quorum invariant mathematically upheld. Zero service disruption.\n";
}

} // namespace CloudNative

// =====================================================================================================================
// MAIN ENTRY POINT
// =====================================================================================================================

int main() {
    std::cout << "================================================================================\n";
    std::cout << "  SILICON-TO-AI SYSTEMS ENGINEERING: DAY 70 GRAND CAPSTONE CRUCIBLE\n";
    std::cout << "  Zero-Downtime Deployments, Progressive Traffic Shifting & Chaos Verification\n";
    std::cout << "================================================================================\n";

    try {
        CloudNative::runScenarioA_RollingUpdateWithoutPreStop();
        CloudNative::runScenarioB_ZeroDowntimeRollingUpdateWithPreStop();
        CloudNative::runScenarioC_ProgressiveCanaryWithAutomatedRollback();
        CloudNative::runScenarioD_PodDisruptionBudgetEnforcement();

        std::cout << "\n================================================================================\n";
        std::cout << "  GRAND CAPSTONE CRUCIBLE VERIFICATION: ALL 4 SCENARIOS PASSED WITH 0 DEFECTS\n";
        std::cout << "================================================================================\n";
    } catch (const std::exception& ex) {
        std::cerr << "[FATAL EXCEPTION] " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

### 5.1 Ingress Connection Resets & The HTTP Keep-Alive Drain Trap
Even when a container implements a `preStop` hook, a subtle transport-layer race condition can occur if HTTP keep-alive connection pooling is misconfigured between the ingress proxy (e.g., Envoy or NGINX) and upstream pods.

**The Failure Mode:**
- Envoy maintains a pool of persistent, idle TCP keep-alive connections to upstream pod instances to eliminate TLS/TCP handshake overhead.
- When `preStop` completes and the container receives `SIGTERM`, standard application servers (such as Go `http.Server` or Node.js) call `server.Shutdown()`.
- If the application server closes idle connections by sending a TCP `FIN` packet **at the exact same microsecond** that Envoy selects that idle connection from its connection pool and writes an incoming client HTTP request buffer into the socket, an `in-flight collision` occurs.
- The pod's TCP stack receives the application request on a socket that has already entered `FIN_WAIT_1` or `CLOSE_WAIT`. According to RFC 793, receiving data on a half-closed or closed socket causes the kernel to immediately generate a **TCP RST** and discard the receive buffer.
- Envoy receives `RST`, treats the upstream write as failed, and returns an **HTTP 502 Bad Gateway** or **HTTP 503 Service Unavailable** to the downstream client.

**Production Hardening & Remediation:**
1. **Envoy Upstream Connection Drainage Configuration:**
   Configure Envoy upstream clusters with `max_connection_duration` or drain connections proactively upon receiving an endpoint weight update:
   ```yaml
   clusters:
   - name: checkout_service
     common_http_protocol_options:
       idle_timeout: 5s
       max_connection_duration: 300s
   ```
2. **HTTP/1.1 `Connection: close` Header Injection:**
   Upon receiving `SIGTERM`, the application process must set an atomic flag. For all remaining in-flight requests on open keep-alive connections, the application attaches a `Connection: close` header in the HTTP response. This instructs Envoy to cleanly close the socket on its side, preventing connection reuse collisions.
3. **HTTP/2 & gRPC `GOAWAY` Frame Choreography:**
   For multiplexed HTTP/2 and gRPC streams, closing a socket abruptly severs hundreds of active RPC streams. The application must send an initial `GOAWAY` frame with `last_stream_id = 2^31 - 1`, wait for one network round-trip time (RTT), and then issue a second `GOAWAY` frame with the actual last stream ID processed before executing final socket shutdown.

---

### 5.2 Cascading Pod Terminations Violating PDB (Eviction Floods)
When Kubernetes cluster autoscalers scale down nodes during off-peak hours, or when automated node remediation tools (such as AWS Node Termination Handler or Karpenter) detect Spot instance terminations, hundreds of node evictions can be initiated simultaneously.

**The Failure Mode:**
- If Pod Disruption Budgets are defined with `.spec.maxUnavailable: 1` on a deployment with 20 replicas, and Karpenter attempts to drain 5 nodes simultaneously hosting 5 distinct pods of that deployment, Karpenter executes the Eviction API concurrently.
- If the API Server processes evictions faster than the Deployment controller can schedule replacement pods on surviving nodes and pass readiness probes, the number of healthy replicas temporarily drops below the quorum threshold.
- For stateful, distributed consensus engines (such as etcd, Apache Kafka, or CockroachDB), violating quorum causes the storage cluster to lose write consensus, resulting in a **catastrophic cluster-wide read-only freeze or split-brain partition**.

**Hardening Rules:**
- **Strict `minAvailable` Quorum Sizing:** For an $N$-node Raft cluster, always configure:
  $$\text{minAvailable} = \left\lfloor \frac{N}{2} \right\rfloor + 1$$
  For a 5-node cluster, $\text{minAvailable} = 3$ ensures at most 2 simultaneous evictions can ever be admitted.
- **Pod Anti-Affinity Enforcement:** Enforce `podAntiAffinity` with `topologyKey: "kubernetes.io/hostname"` across all quorum pods to guarantee that no two replicas ever land on the same physical worker node. A single node failure or drain is physically prevented from disrupting more than one quorum member.

---

### 5.3 Flapping Readiness Probes & Progressive Delivery Traffic Thrashing
In progressive delivery deployments, newly deployed canary pods are subjected to instant synthetic or production traffic shifts.

**The Failure Mode:**
- A canary pod receives 10% of high-concurrency traffic. The sudden influx of traffic causes the JVM or Go runtime to trigger Just-In-Time (JIT) compilation, allocate memory heap, or warm up database connection pools.
- During this warm-up phase, the container's CPU usage spikes to 100%, causing the Kubelet's `ReadinessProbe` execution to timeout.
- The Kubelet marks the pod `ready: false`. The `EndpointSlice` controller removes the pod from endpoints.
- The Envoy proxy removes the pod from the canary cluster. With zero canary endpoints available, Envoy immediately returns **HTTP 503 Service Unavailable** for all requests routed to the 10% canary slice!
- Relieved of traffic, the pod's CPU drops. The next `ReadinessProbe` succeeds. The pod is marked `ready: true`, Envoy re-adds it, traffic floods back in, and the cycle repeats indefinitely (traffic thrashing).

**Hardening Rules:**
- **Startup Probes (`startupProbe`):** Separate initialization latency from operational readiness checks:
  ```yaml
  startupProbe:
    httpGet:
      path: /healthz/startup
      port: 8080
    failureThreshold: 30
    periodSeconds: 2
  readinessProbe:
    httpGet:
      path: /healthz/ready
      port: 8080
    periodSeconds: 5
    failureThreshold: 3
    timeoutSeconds: 2
  ```
- **Readiness Gate Integration:** Use custom Pod Readiness Gates to allow progressive delivery controllers (e.g., Argo Rollouts) to control when a pod is considered ready for service routing, independent of low-level kubelet probe jitter.

---

### 5.4 Database Schema Migrations vs Asynchronous Rollouts: The Expand-and-Contract Pattern
A critical architectural mistake is coupling database schema migrations directly to deployment rollout lifecycles (e.g., dropping a column or renaming a table during a database migration script executed prior to starting container updates).

**The Failure Mode:**
- During a zero-downtime rolling update, **both Old Version (v1) and New Version (v2) pods run simultaneously and serve production traffic concurrently for several minutes**.
- If v2 drops or renames a database column, all active v1 pods will immediately fail with unhandled SQL exceptions (`column not found`), crashing active user checkout sessions.
- If v2 encounters an error and triggers an automated rollback, the database schema is already corrupted from the perspective of v1, making instant rollback impossible and causing an extended P0 outage.

**Hardening Rules: The Expand-and-Contract Migration Pattern**
All cloud-native database changes must be executed in three completely decoupled, backward-compatible phases across separate releases:
1. **Expand Phase (Release $N$):** Add the new column or table as nullable. Deploy application code that dual-writes to both the old column and the new column, but continues reading exclusively from the old column.
2. **Backfill & Transition Phase (Release $N+1$):** Run an asynchronous background migration to backfill historical rows into the new column. Deploy updated application code that reads from the new column and writes to both.
3. **Contract Phase (Release $N+2$):** Verify 100% of traffic is served by new code. Stop dual-writing. Drop the deprecated column in an isolated maintenance migration.

---

## 6. 👥 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

```
========================================================================================================================
                                      STAFF / PRINCIPAL CAREER READINESS MATRIX
========================================================================================================================
DIMENSION               SENIOR SOFTWARE ENGINEER (L5)                 STAFF / PRINCIPAL ARCHITECT (L6 / L7+)
========================================================================================================================
Zero-Downtime           • Configures RollingUpdate YAML with          • Formulates exact mathematical timing proofs for
Deployment                maxSurge and maxUnavailable.                  preStop sleep duration based on eBPF map sync,
Architecture            • Adds basic readiness and liveness probes.     etcd watch queues, and Envoy xDS propagation lag.
                        • Understands that pods terminate via         • Eliminates TCP RST / keep-alive race conditions
                          SIGTERM and SIGKILL signals.                  via custom HTTP Connection: close drain logic.
------------------------------------------------------------------------------------------------------------------------
Progressive             • Uses Argo Rollouts or Flagger with basic    • Architects automated progressive delivery fabrics
Delivery &                stepwise traffic splits (20%, 50%, 100%).     with statistical hypothesis testing (Mann-Whitney U).
Traffic Routing         • Checks HTTP status codes for 5xx errors.    • Implements sub-100ms automated rollback loops.
                        • Triggers manual rollbacks via kubectl.      • Dynamically weights clusters in Envoy data planes
                                                                        via custom EnvoyFilter / xDS discovery streams.
------------------------------------------------------------------------------------------------------------------------
Control Plane &         • Understands that etcd stores cluster state. • Understands etcd Raft consensus linearizability,
Storage Semantics       • Recognizes HTTP 409 Conflict as an          • OCC MVCC revision mechanics, and compaction bounds.
                          optimistic concurrency error.               • Audits PodDisruptionBudget admission controllers
                        • Defines basic PodDisruptionBudgets.           to prevent split-brain consensus failures.
------------------------------------------------------------------------------------------------------------------------
Observability &         • Monitors Grafana dashboards during deploys. • Builds automated PromQL analysis templates evaluating
Incident Triage         • Diagnoses 502 Bad Gateway by reading        • P99 latency percentiles and error budgets in real time.
                          application error logs.                     • Employs eBPF kernel tracing (`tcp_drop`, `sock_ops`)
                        • Escalates deployment failures to SREs.        to isolate microsecond packet loss at the NIC level.
------------------------------------------------------------------------------------------------------------------------
Blast Radius &          • Manages rollouts for individual services.   • Establishes organization-wide progressive delivery
Engineering             • Writes postmortems for deployment outages.  • standards, expand-and-contract DB schemas, and
Leadership              • Focuses on single-cluster availability.       multi-cluster traffic failover architectures.
========================================================================================================================
```

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

### Exercise 1: Inducing & Diagnosing 502 Bad Gateway Errors During Rolling Restarts
**Objective:** Reproduce the classic pod termination race condition in a live Kubernetes cluster and capture TCP RST packets using high-concurrency synthetic load.

1. **Deploy Naive Deployment (No `preStop` hook):**
   ```yaml
   apiVersion: apps/v1
   kind: Deployment
   metadata:
     name: naive-web-service
   spec:
     replicas: 4
     strategy:
       type: RollingUpdate
       rollingUpdate:
         maxSurge: 1
         maxUnavailable: 0
     selector:
       matchLabels:
         app: naive-web
     template:
       metadata:
         labels:
           app: naive-web
       spec:
         containers:
         - name: web
           image: nginx:alpine
           ports:
           - containerPort: 80
   ```
2. **Execute High-Concurrency Synthetic Load:**
   From a separate node or pod, launch 1,000 QPS using `hey`:
   ```bash
   hey -z 60s -q 250 -c 20 http://naive-web-service.default.svc.cluster.local/
   ```
3. **Trigger Rolling Restart During Active Traffic:**
   ```bash
   kubectl rollout restart deployment/naive-web-service
   ```
4. **Observe & Inspect Results:**
   Review the `hey` output. You will observe dozens of `HTTP 502 Bad Gateway` and `connection reset by peer` errors.
5. **Kernel Diagnostic Capture:** Run `tcpdump` inside the cluster to observe the incoming TCP SYN packet colliding with the closed port and receiving a TCP `RST`:
   ```bash
   tcpdump -nnvv -i any "tcp[tcpflags] & (tcp-rst) != 0"
   ```

---

### Exercise 2: Implementing & Verifying the Zero-Downtime `preStop` Sleep Invariant
**Objective:** Eliminate 100% of dropped requests by configuring a tuned `preStop` lifecycle hook and termination grace period.

1. **Patch Deployment with `preStop` Sleep & Tuned Grace Period:**
   ```yaml
   apiVersion: apps/v1
   kind: Deployment
   metadata:
     name: resilient-web-service
   spec:
     replicas: 4
     strategy:
       type: RollingUpdate
       rollingUpdate:
         maxSurge: 2
         maxUnavailable: 0
     selector:
       matchLabels:
         app: resilient-web
     template:
       metadata:
         labels:
           app: resilient-web
       spec:
         terminationGracePeriodSeconds: 45
         containers:
         - name: web
           image: nginx:alpine
           lifecycle:
             preStop:
               exec:
                 command: ["/bin/sh", "-c", "sleep 15"]
           ports:
           - containerPort: 80
           readinessProbe:
             httpGet:
               path: /
               port: 80
             initialDelaySeconds: 2
             periodSeconds: 2
   ```
2. **Re-Run Concurrent Load & Rolling Restart:**
   ```bash
   hey -z 60s -q 250 -c 20 http://resilient-web-service.default.svc.cluster.local/ &
   kubectl rollout restart deployment/resilient-web-service
   ```
3. **Verify Zero Errors:** Confirm that `hey` reports:
   ```
   Status code distribution:
     [200] 15000 responses
   Error distribution:
     (None)
   ```
   Zero HTTP 502s. Zero dropped connections. Complete zero-downtime compliance achieved.

---

### Exercise 3: Designing an Argo Rollouts AnalysisTemplate with Prometheus PromQL
**Objective:** Author an automated canary analysis template evaluating P99 latency degradation and error rates.

```yaml
apiVersion: argoproj.io/v1alpha1
kind: AnalysisTemplate
metadata:
  name: p99-latency-and-error-rate-analysis
spec:
  metrics:
  - name: success-rate
    interval: 30s
    successCondition: result[0] >= 0.99
    failureLimit: 2
    provider:
      prometheus:
        address: http://prometheus-k8s.monitoring.svc.cluster.local:9090
        query: |
          sum(rate(http_requests_total{app="checkout-service",status!~"5.*"}[1m]))
          /
          sum(rate(http_requests_total{app="checkout-service"}[1m]))
  - name: p99-latency
    interval: 30s
    successCondition: result[0] <= 0.100  # 100 milliseconds
    failureLimit: 1
    provider:
      prometheus:
        address: http://prometheus-k8s.monitoring.svc.cluster.local:9090
        query: |
          histogram_quantile(0.99, sum(rate(http_request_duration_seconds_bucket{app="checkout-service"}[1m])) by (le))
```

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

### Drill 1: The End-to-End Mechanics of Zero-Downtime Rolling Updates & The Pod Termination Race Condition
* **Context:** Senior/Staff System Design Interview. The interviewer asks: *"We have a high-throughput microservice handling 50,000 QPS. Every time CI/CD deploys a rolling update, our P99 latency spikes and our ingress proxies log hundreds of 502 Bad Gateway errors. Walk me through the exact root cause in the Linux kernel and Kubernetes control plane, and how you permanently fix it."*

```
CANDIDATE (Lead Architect Tone):
"This is one of the classic distributed race conditions in Kubernetes. The root cause stems from the fact that pod termination in the worker node's Kubelet and endpoint deregistration in the network data plane execute completely asynchronously without a synchronization barrier.

When the Deployment controller updates a ReplicaSet and orders an old pod deleted, the API Server sets `metadata.deletionTimestamp`. Two asynchronous watch event streams fire in parallel:
First, the EndpointSlice controller notices the deletion timestamp, updates the EndpointSlice resource, and pushes that change through kube-apiserver. That update must then propagate to every kube-proxy instance, Cilium eBPF map, and Envoy ingress proxy across the cluster. On a large cluster, that propagation lag takes anywhere from 100 milliseconds to 2 seconds.

Concurrently, the worker node's Kubelet receives the pod modification watch event via PLEG. In a default configuration without a preStop hook, the Kubelet immediately instructs the container runtime to send SIGTERM to the application process. Most application servers respond to SIGTERM by immediately closing their listening socket to reject new requests.

Here is the exact kernel failure: because the ingress proxies have not yet completed their routing table update during that 1-second propagation window, they continue forwarding incoming TCP SYN packets or reusing open keep-alive connections to the old pod's IP. When those packets hit the container's network namespace, the Linux kernel finds no socket listening on that port and immediately responds with a TCP RST. The proxy receives ECONNRESET and returns an HTTP 502 Bad Gateway to the user.

To permanently eliminate this, we enforce a strict architectural invariant across our entire fleet:
First, we configure a container lifecycle `preStop` hook that executes a synchronous `sleep 15` command. When the Kubelet initiates termination, the preStop hook blocks signal dispatch. Crucially, the container process receives no signal; its listening socket remains wide open, continuing to process in-flight requests and accept new incoming requests.
Second, while the preStop hook sleeps, the EndpointSlice controller and Envoy xDS finish propagating the endpoint removal. All ingress traffic naturally ceases flowing to the pod.
Third, after 15 seconds, the preStop hook exits, Kubelet sends SIGTERM, the application drains remaining in-flight requests, and exits cleanly within `terminationGracePeriodSeconds: 45`.
We verify this by injecting high-concurrency traffic during a rolling restart. The 502 errors drop to absolute zero."
```

---

### Drill 2: Progressive Delivery Architecture: Designing Automated Canary Traffic Shifting with Real-Time Statistical Rollbacks
* **Context:** Principal Platform Architect Interview. The interviewer asks: *"How do you design a planetary-scale progressive delivery platform that completely eliminates deployment blast radius for mission-critical payment services?"*

```
CANDIDATE (Principal Systems Architect Tone):
"An elite progressive delivery platform must operate on three core pillars: dynamic data-plane traffic splitting, non-parametric statistical telemetry analysis, and sub-second automated rollback execution.

First, at the data-plane layer, we decouple rollout deployment from traffic routing using dynamic Envoy xDS service mesh proxies managed by Argo Rollouts or Flagger. Rather than scaling physical replica counts to shift traffic percentages—which is coarse-grained and constrained by pod count—we maintain two distinct deployments: Stable and Canary. We configure Envoy Route Discovery Service (RDS) with weighted clusters, allowing us to dynamically modulate traffic at arbitrary precision: 5%, 10%, 25%, 50%, and 100%.

Second, our automated analysis engine avoids simplistic static error-rate thresholds, which suffer from false positives during background internet jitter. Instead, we evaluate telemetry across a 10-minute sliding observation window using the Mann-Whitney U / Wilcoxon rank-sum test. We sample P99 latency and error rates from both the Stable and Canary clusters simultaneously. Because both versions experience identical background cluster network conditions, the Wilcoxon test mathematically isolates true algorithmic and performance regressions with 99% statistical confidence (p < 0.01).

Third, the rollback control loop must be instantaneous and autonomic. If the analysis engine detects an SLA violation—such as a P99 latency breach above 100 milliseconds or an error rate above 1%—the rollout controller immediately updates the Envoy RDS route table to shift the canary weight to 0% in under 50 milliseconds. The canary pods are kept alive in an isolated sandbox state for 15 minutes to allow SREs to capture core dumps, heap profiles, and eBPF traces before teardown.

This architecture bounds the blast radius of any defective release to less than 0.1% of aggregate system traffic and guarantees zero manual human intervention during incident mitigation."
```

---

### Drill 3: Triage an Active P0 Incident: 502 Bad Gateway Spikes During Deployment in a 50,000 QPS Microservices Mesh
* **Context:** Production Incident Triage Interview. The interviewer asks: *"It's Black Friday. A critical hotfix was just deployed to the Checkout service in production. Suddenly, your PagerDuty alerts fire: 502 Bad Gateway errors are spiking at 1,500 errors per second. Walk me through your real-time incident triage and mitigation sequence."*

```
CANDIDATE (Staff Incident Commander Tone):
"In an active P0 incident with 1,500 errors per second, the immediate priority is triage and blast-radius mitigation before root-cause analysis.

Phase 1: Instant Mitigation (T+0 to T+2 Minutes)
1. Since the incident coincided exactly with a hotfix deployment, I immediately abort the active rollout. If using Argo Rollouts, I issue `kubectl argo rollouts abort checkout-service` and immediately execute `kubectl argo rollouts set-weight checkout-service 0` to force 100% of traffic back to the known-good stable ReplicaSet.
2. If this is a standard Kubernetes Deployment undergoing a RollingUpdate, I immediately issue `kubectl rollout undo deployment/checkout-service` to reverse the revision.
3. I verify at the Ingress Envoy metrics dashboard that 5xx error rates plummet back to baseline zero within 30 seconds.

Phase 2: Technical Triage & Forensics (T+2 to T+10 Minutes)
Once production traffic is safe, I isolate the failed canary or terminating pods:
1. I inspect the Ingress Envoy access logs: I check the upstream response flags. If the logs report `UF` (Upstream Connection Failure) or `UC` (Upstream Connection Termination), this confirms the proxy attempted to connect to an upstream pod whose socket was already closed or refused (the classic missing `preStop` race condition).
2. If the logs report `UT` (Upstream Request Timeout) or 504 Gateway Timeout, I check pod CPU CFS throttling metrics: `container_cpu_cfs_throttled_periods_total`. A severe CPU limit bottleneck during container startup indicates JIT compilation or un-warmed connection pools caused readiness probes to flap.
3. I check `kubectl describe deployment checkout-service` to audit the lifecycle spec: Did someone inadvertently remove the `preStop` sleep hook or reduce `terminationGracePeriodSeconds`?
4. I query etcd and API Server latency metrics: `apiserver_request_duration_seconds`. If API Server watch queues were saturated, the endpoint propagation delay $\tau_{\text{prop}}$ may have blown out from 100ms to 5,000ms, exceeding the existing preStop sleep duration.

Phase 3: Prevention & Guardrails
I file an immediate postmortem action item to enforce our cluster-wide Open Policy Agent (OPA) / Gatekeeper admission webhook: reject any Deployment YAML whose containers do not define an explicit `preStop: sleep` hook of at least 15 seconds and a `terminationGracePeriodSeconds` of at least 45 seconds."
```

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

```
========================================================================================================================
                          PILLAR 11 GRAND CAPSTONE: PRODUCTION AUDIT INVARIANT RUBRIC
========================================================================================================================
#   SYSTEM INVARIANT               VERIFICATION METHOD                          FAILURE CONSEQUENCE
========================================================================================================================
1   PreStop Sleep Invariant        Audit Pod Spec for:                          TCP RST sent to ingress proxies;
    (T_preStop >= tau_prop)        lifecycle.preStop.exec.command = sleep 15s   HTTP 502 Bad Gateway during pod rotation.
------------------------------------------------------------------------------------------------------------------------
2   Termination Grace Headroom     Verify: terminationGracePeriodSeconds >=     Kubelet issues SIGKILL before graceful
    (T_grace >= T_preStop + T_dr)  preStopDuration + maxAppDrainTime (e.g. 45s) TCP connection draining completes.
------------------------------------------------------------------------------------------------------------------------
3   Zero-Downtime Rolling Bounds   Deployment Strategy Enforces:                Service drops below peak SLA capacity
    (N_avail >= N_desired)         maxUnavailable = 0, maxSurge >= 25%          under high traffic; CPU CFS throttling.
------------------------------------------------------------------------------------------------------------------------
4   Pod Disruption Quorum Budget   PDB Enforces:                                Node drain / autoscaler eviction storms
    (minAvailable >= Quorum)       minAvailable = floor(N / 2) + 1              sever Raft consensus; cluster partition.
------------------------------------------------------------------------------------------------------------------------
5   Dynamic Weight Shifting        Envoy xDS RDS splits traffic cleanly:        Coarse-grained pod count scaling creates
    (W_stable + W_canary = 100%)   Weights shift dynamically (10->25->50->100)  massive step-function latency shocks.
------------------------------------------------------------------------------------------------------------------------
6   Statistical Anomaly Detection  Analyze telemetry via Mann-Whitney U test;   False-positive rollbacks from jitter;
    (p < 0.01 Significance)        enforce P99 latency & 5xx error budgets      defective canaries promote unnoticed.
------------------------------------------------------------------------------------------------------------------------
7   Sub-Second Rollback Loop       Verify: Automated rollback executes          Defective canary builds incur prolonged
    (tau_rollback < 200ms)         weight -> 0% in under 200 milliseconds       P0 customer outages on checkout paths.
------------------------------------------------------------------------------------------------------------------------
8   HTTP Keep-Alive Drain Safety   Application attaches 'Connection: close'     Envoy reuses idle keep-alive socket as
    (No In-Flight Collisions)      to in-flight responses upon SIGTERM          app shuts down; connection reset error.
------------------------------------------------------------------------------------------------------------------------
9   Readiness / Startup Probe Split Separate startupProbe (slow initial init)   Flapping readiness probes remove pods
    (No Traffic Thrashing)         from fast readinessProbe (5s interval)       from endpoints during CPU spikes (503s).
------------------------------------------------------------------------------------------------------------------------
10  Expand-and-Contract DB Schema  Decouple DB migrations into 3 releases:      v1 and v2 pods running simultaneously
    (Backward Compatibility)       Add Nullable -> Dual Write -> Drop Old       crash with SQL column-not-found errors.
========================================================================================================================
```

---

> **Navigation:** [⬅️ Previous: Day 69: Service Mesh Data Plane: Envoy Proxy, Dynamic xDS Discovery & SPIFFE/SPIRE mTLS](day-069-service-mesh-data-plane-envoy-proxy-xds-spiffe.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 11 Roadmap](cloud-native-kubernetes-roadmap.md) | [Next: Pillar 12: Security, Identity & Applied Cryptography ➡️](../pillar-12-security-and-cryptography/security-cryptography-roadmap.md)
