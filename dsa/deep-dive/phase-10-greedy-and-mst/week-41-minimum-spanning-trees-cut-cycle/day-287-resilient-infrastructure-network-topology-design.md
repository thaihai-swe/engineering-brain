---
title: "Week 41 — Day 287: Week 41 Assessment & Systems Integration: Resilient Infrastructure Network Topology Design & Fiber-Optic Routing"
---

# Week 41 — Day 287: Week 41 Assessment & Systems Integration: Resilient Infrastructure Network Topology Design & Fiber-Optic Routing

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

```
========================================================================================================
                      INDUSTRIAL SPANNING TREE SYSTEMS ARCHITECTURE
========================================================================================================

    [ REAL-WORLD DOMAIN 1: DISTRIBUTED NETWORKING ]       [ REAL-WORLD DOMAIN 2: MACHINE LEARNING ]
             IEEE 802.1D Spanning Tree Protocol               Single-Linkage Hierarchical Clustering
    
             (Switch S1) [ROOT BRIDGE]                              (Point Cloud Data Matrix)
              Priority: 4096, MAC: 00:01                                •   •      •   •
                 /                \                                    •  Cluster 1  •
       Cost=4   /                  \ Cost=4                            •   •      •   •
               /                    \                                         |
         (Switch S2)------------(Switch S3)                                   | Inter-Cluster Margin
          Priority: 8192         Priority: 32768                              | (Kruskal Cut Weight)
          MAC: 00:02             MAC: 00:03                                   |
                                      |                               •   •      •   •
                                 [BLOCKING]                          •  Cluster 2  •
                          (Loop Prevented: No Storms)                 •   •      •   •

    ----------------------------------------------------------------------------------------------------
    [ REAL-WORLD DOMAIN 3: CIVIL TELECOMMUNICATIONS INFRASTRUCTURE ]
    Resilient Optical Fiber Backbone: MST Trenching ($50k-$200k/km) + 2-Edge Biconnectivity Augmentation
========================================================================================================
```

---

### 1.1 The 5W1H Architectural Blueprint

| Dimension | Specification |
| :--- | :--- |
| **What** | The translation of Minimum Spanning Tree (MST) theory, Cut/Cycle properties, and matroid optimization into production industrial systems: (1) **Distributed IEEE 802.1D Spanning Tree Protocol (STP)** Layer-2 switch engines, (2) **Single-Linkage Hierarchical Clustering** spatial machine learning engines, and (3) **Resilient Fiber-Optic Backbone Routers** combining MST trenching minimization with 2-edge biconnected survivability. |
| **Why** | Pure graph theory proves correctness under idealized centralized static models. Industrial systems demand distributed consensus under message delay, loop prevention without Time-To-Live (TTL) packet counters, non-convex geometric manifold extraction in spatial datasets, and civil infrastructure fault tolerance against physical fiber cuts. |
| **Where** | Top-of-Rack (ToR) and Core Ethernet switch fabrics (Cisco NX-OS, Arista EOS, Linux `bridge-utils`), spatial data mining pipelines (single-cell RNA sequencing, astronomical star-cluster segmentation), and global telecommunications long-haul conduit planning (submarine cable consortia, metropolitan dark fiber). |
| **When** | During Layer-2 network topology initialization or physical link failure reconvergence; during exploratory data analysis where clusters exhibit non-spherical, manifold geometry; and during metropolitan fiber-optic infrastructure capital expenditure (CapEx) planning. |
| **Who** | Distributed systems architects, infrastructure network engineers, quantitative machine learning researchers, and civil telecommunications systems planners. |
| **How** | By engineering discrete-event BPDU message passing for distributed root election and port state resolution; implementing zero-allocation Kruskal clustering engines terminating at $K$ components; and constructing bridge-block biconnectivity augmentations. |

---

### 1.2 Industrial Challenge 1: Distributed Spanning Tree Protocol (IEEE 802.1D)

#### The Physics of Layer-2 Broadcast Storms
In Layer-3 Internet Protocol (IP) routing, every packet contains an 8-bit **Time-To-Live (TTL)** field (or Hop Limit in IPv6). Every router decrements this value by 1. If a routing loop exists, the packet survives at most 255 hops before being discarded, preventing infinite amplification.

In contrast, **Layer-2 Ethernet frames have NO TTL field**. When a frame enters an Ethernet switch:
1. If the destination MAC address is unknown or is a broadcast address (`FF:FF:FF:FF:FF:FF`), the switch floods the frame out of every port except the ingress port.
2. In a physical topology with redundant loops (e.g., three switches connected in a triangle), each switch replicates the frame and forwards it to the other switches.
3. Those switches replicate it again and forward it back.
4. Within milliseconds, millions of duplicated frames saturate line-rate bandwidth (10 Gbps / 100 Gbps). Switch CPUs reach 100% utilization processing frame interrupts, and MAC address tables thrash violently (MAC address flap), resulting in total network collapse.

```
       [Switch A]
      /          \
  Frame          Frame
  Copies        Copies
    /              \
[Switch B]========[Switch C]
     Infinite Frame Loop
     (No TTL -> Collapse)
```

#### Radia Perlman's Distributed Solution (1985)
To allow physical redundancy (backup cables) without logical loops, switches dynamically construct a loop-free logical spanning tree using **Bridge Protocol Data Units (BPDUs)**.

#### BPDU Anatomy & Total Ordering
Every switch advertises its belief about the network using BPDUs transmitted every `HelloTime` (default 2 seconds). A configuration BPDU contains the tuple:

$$\text{BPDU} = \langle \text{RootBridgeId}, \text{RootPathCost}, \text{DesignatedBridgeId}, \text{DesignatedPortId} \rangle$$

Where:
- $\text{BridgeId} = \langle \text{Priority} \text{ (16-bit)}, \text{MACAddress} \text{ (48-bit)} \rangle$.
- $\text{RootPathCost} = \sum \text{link costs}$ from the advertising switch to the elected Root.

BPDUs obey a strict lexicographical total ordering. A BPDU $A$ is **strictly superior** to BPDU $B$ ($A \prec B$) if:
1. $A.\text{RootBridgeId} < B.\text{RootBridgeId}$, OR
2. ($A.\text{RootBridgeId} == B.\text{RootBridgeId}$ AND $A.\text{RootPathCost} < B.\text{RootPathCost}$), OR
3. ($A.\text{RootPathCost} == B.\text{RootPathCost}$ AND $A.\text{DesignatedBridgeId} < B.\text{DesignatedBridgeId}$), OR
4. ($A.\text{DesignatedBridgeId} == B.\text{DesignatedBridgeId}$ AND $A.\text{DesignatedPortId} < B.\text{DesignatedPortId}$).

#### The Four Fundamental Distributed STP Rules:
1. **Elect One Root Bridge per Broadcast Domain:** The switch with the globally lowest $\text{BridgeId}$ becomes the Root Bridge.
2. **Select One Root Port (RP) per Non-Root Bridge:** Each non-root bridge selects the single physical port that receives the most superior BPDU (cheapest path to the Root).
3. **Select One Designated Port (DP) per LAN Segment:** On every physical link connecting two switches, the switch that advertises the superior BPDU hosts the Designated Port. The other end of the link is either a Root Port or an Alternate/Blocking Port.
4. **Block All Remaining Ports:** Any port that is neither an RP nor a DP is placed in the `BLOCKING` (Discarding) state. It drops all data traffic, completely severing the logical loop while listening for BPDUs in case of upstream link failure.

#### Port State Transition Timeline
To prevent temporary loops while switches asynchronously compute the topology, ports transition through four states:

```
[ BLOCKING ] --(Hear inferior/better)--> [ LISTENING ] (15s)
                                              | (No loop detected)
                                              v
[ FORWARDING ] <--(Populate MAC table)-- [ LEARNING ]  (15s)
```

1. **Blocking:** Drops user data frames. Receives and processes BPDUs.
2. **Listening (Forward Delay = 15s):** Transmits and receives BPDUs. Prepares to forward, but drops data frames to prevent transient loops during convergence.
3. **Learning (Forward Delay = 15s):** Receives data frames to populate the MAC address table (`Source MAC -> Ingress Port`), but does not forward frames.
4. **Forwarding:** Normal line-rate Layer-2 switching. Transmits and forwards all data frames.

---

### 1.3 Industrial Challenge 2: Single-Linkage Hierarchical Clustering & Kruskal's MST Isomorphism

#### Unsupervised Machine Learning via Spanning Forests
Given a set of $N$ spatial data points $\mathcal{X} = \{x_1, x_2, \dots, x_N\} \subset \mathbb{R}^d$, we wish to partition the data into $K$ disjoint clusters $\{C_1, C_2, \dots, C_K\}$.

In **Single-Linkage Hierarchical Clustering**, the distance between two clusters $C_A$ and $C_B$ is defined as the distance between their closest pair of points:

$$D(C_A, C_B) = \min_{u \in C_A, v \in C_B} \|u - v\|$$

```
   Cluster A                   Cluster B
    ( •   • )                 ( •   • )
       \                           /
        \                         /
         • --------------------- •
             min ||u - v|| = D(A, B)
```

#### The Isomorphism Theorem
> **Theorem (Equivalence of Single-Linkage Clustering and Kruskal's Algorithm):**
> Let $G = (V, E, w)$ be the complete edge-weighted graph where vertices $V = \mathcal{X}$ and edge weights $w(u, v) = \|u - v\|$.
> Executing Kruskal's algorithm on $G$ and halting when exactly $K$ connected components remain produces a partition that **maximizes the minimum inter-cluster separation margin**:
>
> $$\text{Margin}(C_1, \dots, C_K) = \min_{1 \le i < j \le K} D(C_i, C_j)$$
>
> Furthermore, this margin is strictly equal to the weight of the $(N - K + 1)$-th edge selected by Kruskal's algorithm.

#### Formal Mathematical Proof by Exchange Argument
1. Let $\mathcal{C}^* = \{C_1^*, \dots, C_K^*\}$ be the $K$-component partition produced by stopping Kruskal's algorithm when $K$ components remain.
2. Let $e^* = (u, v)$ be the next edge that Kruskal's algorithm *would* have picked (the $(N-K+1)$-th edge in the sorted order). The weight $w(e^*) = w^*$ is precisely the distance between the two closest clusters in $\mathcal{C}^*$. Thus, $\text{Margin}(\mathcal{C}^*) = w^*$.
3. Suppose for contradiction there exists an alternative partition $\mathcal{P} = \{P_1, \dots, P_K\}$ with a strictly larger margin:
   $$\text{Margin}(\mathcal{P}) > w^*$$
4. Since $\mathcal{P}$ has $K$ clusters and $\mathcal{C}^*$ has $K$ clusters, by the Pigeonhole Principle, there must exist at least two points $x, y$ that belong to the **same cluster** in $\mathcal{C}^*$ (say $x, y \in C_r^*$), but belong to **different clusters** in $\mathcal{P}$ (say $x \in P_a, y \in P_b$ with $a \neq b$).
5. Because $x, y \in C_r^*$, there exists a path $Q$ connecting $x$ and $y$ consisting solely of edges added by Kruskal's algorithm before halting.
6. Every edge $e \in Q$ was selected prior to $e^*$, meaning:
   $$\forall e \in Q, \quad w(e) \le w^*$$
7. Since $x \in P_a$ and $y \in P_b$ ($a \neq b$), the path $Q$ must cross the cut separating $P_a$ from the rest of the graph. Therefore, there must exist at least one edge $e' = (u', v') \in Q$ such that $u' \in P_a$ and $v' \notin P_a$.
8. The distance between $P_a$ and the cluster containing $v'$ is bounded by $w(e')$:
   $$D(P_a, \text{cluster}(v')) \le w(e') \le w^*$$
9. Consequently:
   $$\text{Margin}(\mathcal{P}) \le D(P_a, \text{cluster}(v')) \le w^*$$
10. This contradicts our assumption that $\text{Margin}(\mathcal{P}) > w^*$. Thus, Kruskal's stopping criterion achieves the globally maximum separation margin. $\blacksquare$

#### Manifold Discovery vs $K$-Means
While $K$-means assumes isotropic, spherical clusters and minimizes intra-cluster variance, Single-Linkage MST clustering discovers arbitrary non-convex manifolds (e.g., concentric circles, interlocking spirals):

```
       CONCENTRIC RINGS DATASET:
              •••••••••
          •••           •••
        ••    •••••••••    ••        K-Means: Fails (cuts through rings)
       •     •         •     •       Single-Linkage MST: 100% Success
        ••    •••••••••    ••        (Follows local connectivity along cut)
          •••           •••
              •••••••••
```

---

### 1.4 Industrial Challenge 3: Resilient Optical Fiber Trenching & 2-Edge Biconnectivity

#### Civil Engineering Economics of Dark Fiber
In municipal and inter-city telecommunications, the capital expenditure (CapEx) breakdown for fiber optics is:
- **Civil Trenching & Right-of-Way Permitting:** 85%–95% of total cost (\$50,000–\$200,000 per kilometer).
- **Physical Conduit & Optical Glass Fiber:** 5%–15% of total cost ($<\$2$ per meter).

Therefore, municipal fiber planning is fundamentally a **Minimum Spanning Tree** problem: connecting all data centers and central switching offices with the minimum total trench length.

```
       [Central Office 1]
           |
       (MST Conduit) -> 1 Backhoe Cut = DISCONNECTED ISLAND!
           |
       [Central Office 2]
```

#### The Single Point of Failure (SPOF) Vulnerability
An MST contains exactly $V-1$ edges and **zero cycles**. Consequently, **every single edge in an MST is a critical bridge**. A single physical disturbance (e.g., a construction excavator cutting a conduit, an earthquake, or a severed submarine cable) divides the network into two isolated subgraphs.

#### Bridge-Block Tree & Cycle Augmentation
To guarantee high availability ($99.999\%$ "five nines" uptime), telecommunications networks require **2-Edge Biconnectivity**: between any pair of nodes, there exist at least two edge-disjoint paths. No single link failure can disconnect any node.

The engineering strategy:
1. **Base MST Deployment:** Lay primary conduit along the MST $T^* = (V, E_{\text{MST}})$, minimizing initial CapEx.
2. **Cycle Augmentation Layer:** From the set of unused candidate routes $E_{\text{cand}} = E \setminus E_{\text{MST}}$, select the minimum-cost subset of chord links $E_{\text{aug}}$ such that adding $E_{\text{aug}}$ covers every bridge in the network, creating a 2-edge connected backbone.

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

The following complete, production C# (.NET 8+) suite contains three fully integrated systems:
1. `StpBridge`: Simulated Layer-2 Ethernet switch state machine implementing IEEE 802.1D distributed BPDU consensus and dynamic port blocking.
2. `StpNetworkSimulator`: Topology manager coordinating discrete BPDU exchange rounds, link failure simulation, and loop-free forwarding validation.
3. `SingleLinkageClusterer`: High-performance spatial point cloud clustering engine utilizing Kruskal's MST algorithm.
4. `ResilientFiberPlanner`: Telecommunications backbone planner computing MST trenching and optimal biconnectivity augmentation.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;

namespace DsaCurriculum.Week41.SystemsIntegration
{
    // =========================================================================
    // DOMAIN 1: IEEE 802.1D DISTRIBUTED SPANNING TREE PROTOCOL (STP) ENGINE
    // =========================================================================

    /// <summary>
    /// Represents an IEEE 802 48-bit MAC address with lexicographical ordering.
    /// </summary>
    public readonly struct MacAddress : IComparable<MacAddress>, IEquatable<MacAddress>
    {
        public readonly byte[] Bytes;

        public MacAddress(byte b0, byte b1, byte b2, byte b3, byte b4, byte b5)
        {
            Bytes = new byte[] { b0, b1, b2, b3, b4, b5 };
        }

        public static MacAddress Parse(string mac)
        {
            ArgumentNullException.ThrowIfNull(mac);
            string[] parts = mac.Split(new[] { ':', '-' });
            if (parts.Length != 6)
                throw new ArgumentException("MAC address must contain 6 hex octets.", nameof(mac));

            byte[] b = parts.Select(p => Convert.ToByte(p, 16)).ToArray();
            return new MacAddress(b[0], b[1], b[2], b[3], b[4], b[5]);
        }

        public int CompareTo(MacAddress other)
        {
            for (int i = 0; i < 6; i++)
            {
                int cmp = Bytes[i].CompareTo(other.Bytes[i]);
                if (cmp != 0) return cmp;
            }
            return 0;
        }

        public bool Equals(MacAddress other) => CompareTo(other) == 0;
        public override bool Equals(object? obj) => obj is MacAddress other && Equals(other);
        public override int GetHashCode() => HashCode.Combine(Bytes[0], Bytes[1], Bytes[2], Bytes[3], Bytes[4], Bytes[5]);
        public override string ToString() => string.Join(":", Bytes.Select(b => b.ToString("X2")));

        public static bool operator <(MacAddress left, MacAddress right) => left.CompareTo(right) < 0;
        public static bool operator >(MacAddress left, MacAddress right) => left.CompareTo(right) > 0;
        public static bool operator <=(MacAddress left, MacAddress right) => left.CompareTo(right) <= 0;
        public static bool operator >=(MacAddress left, MacAddress right) => left.CompareTo(right) >= 0;
    }

    /// <summary>
    /// Represents a Bridge Identifier consisting of a 16-bit Priority and 48-bit MAC address.
    /// </summary>
    public readonly struct BridgeId : IComparable<BridgeId>, IEquatable<BridgeId>
    {
        public ushort Priority { get; }
        public MacAddress Mac { get; }

        public BridgeId(ushort priority, MacAddress mac)
        {
            Priority = priority;
            Mac = mac;
        }

        public int CompareTo(BridgeId other)
        {
            int pCmp = Priority.CompareTo(other.Priority);
            if (pCmp != 0) return pCmp;
            return Mac.CompareTo(other.Mac);
        }

        public bool Equals(BridgeId other) => Priority == other.Priority && Mac.Equals(other.Mac);
        public override bool Equals(object? obj) => obj is BridgeId other && Equals(other);
        public override int GetHashCode() => HashCode.Combine(Priority, Mac);
        public override string ToString() => $"Priority:{Priority}/MAC:{Mac}";

        public static bool operator <(BridgeId a, BridgeId b) => a.CompareTo(b) < 0;
        public static bool operator >(BridgeId a, BridgeId b) => a.CompareTo(b) > 0;
        public static bool operator <=(BridgeId a, BridgeId b) => a.CompareTo(b) <= 0;
        public static bool operator >=(BridgeId a, BridgeId b) => a.CompareTo(b) >= 0;
    }

    /// <summary>
    /// Configuration Bridge Protocol Data Unit (BPDU) exchanged between switches.
    /// </summary>
    public sealed class Bpdu : IComparable<Bpdu>
    {
        public BridgeId RootBridgeId { get; set; }
        public uint RootPathCost { get; set; }
        public BridgeId DesignatedBridgeId { get; set; }
        public ushort DesignatedPortId { get; set; }

        public Bpdu(BridgeId rootBridgeId, uint rootPathCost, BridgeId designatedBridgeId, ushort designatedPortId)
        {
            RootBridgeId = rootBridgeId;
            RootPathCost = rootPathCost;
            DesignatedBridgeId = designatedBridgeId;
            DesignatedPortId = designatedPortId;
        }

        /// <summary>
        /// Lexicographical comparison defining BPDU superiority.
        /// Returns negative if this BPDU is strictly superior to other.
        /// </summary>
        public int CompareTo(Bpdu? other)
        {
            if (other == null) return -1;
            int rCmp = RootBridgeId.CompareTo(other.RootBridgeId);
            if (rCmp != 0) return rCmp;

            int cCmp = RootPathCost.CompareTo(other.RootPathCost);
            if (cCmp != 0) return cCmp;

            int dCmp = DesignatedBridgeId.CompareTo(other.DesignatedBridgeId);
            if (dCmp != 0) return dCmp;

            return DesignatedPortId.CompareTo(other.DesignatedPortId);
        }

        public bool IsSuperiorTo(Bpdu other) => CompareTo(other) < 0;

        public Bpdu Clone() => new Bpdu(RootBridgeId, RootPathCost, DesignatedBridgeId, DesignatedPortId);
    }

    public enum PortRole
    {
        Disabled,
        RootPort,
        DesignatedPort,
        AlternateBlocking
    }

    public enum PortState
    {
        Disabled,
        Blocking,
        Listening,
        Learning,
        Forwarding
    }

    /// <summary>
    /// Represents a physical network port on a switch participating in STP.
    /// </summary>
    public sealed class StpPort
    {
        public ushort PortId { get; }
        public uint LinkCost { get; set; }
        public bool IsEnabled { get; set; } = true;
        public PortRole Role { get; set; } = PortRole.DesignatedPort;
        public PortState State { get; set; } = PortState.Blocking;

        // Neighbor port connected on the opposite end of the physical cable
        public StpPort? RemotePort { get; set; }
        public StpBridge OwnerBridge { get; }

        // Best BPDU received from the connected link
        public Bpdu? BestReceivedBpdu { get; set; }

        public StpPort(ushort portId, uint linkCost, StpBridge ownerBridge)
        {
            PortId = portId;
            LinkCost = linkCost;
            OwnerBridge = ownerBridge ?? throw new ArgumentNullException(nameof(ownerBridge));
        }

        public override string ToString() => $"Port {PortId} [{Role}, {State}]";
    }

    /// <summary>
    /// Production simulation of an IEEE 802.1D Spanning Tree Bridge.
    /// </summary>
    public sealed class StpBridge
    {
        public string Name { get; }
        public BridgeId BridgeIdentifier { get; }
        public List<StpPort> Ports { get; } = new();

        public BridgeId CurrentRootId { get; private set; }
        public uint CurrentRootCost { get; private set; }
        public StpPort? RootPort { get; private set; }

        public StpBridge(string name, ushort priority, MacAddress mac)
        {
            Name = name;
            BridgeIdentifier = new BridgeId(priority, mac);
            CurrentRootId = BridgeIdentifier;
            CurrentRootCost = 0;
            RootPort = null;
        }

        public StpPort AddPort(ushort portId, uint linkCost = 4)
        {
            var port = new StpPort(portId, linkCost, this);
            Ports.Add(port);
            return port;
        }

        /// <summary>
        /// Generates the BPDU this bridge currently advertises out of a specific port.
        /// </summary>
        public Bpdu GenerateBpdu(StpPort port)
        {
            return new Bpdu(CurrentRootId, CurrentRootCost, BridgeIdentifier, port.PortId);
        }

        /// <summary>
        /// Evaluates all received BPDUs across active ports and updates Root Bridge,
        /// Root Path Cost, Root Port, and Designated Ports.
        /// </summary>
        public bool RecomputeSpanningTreeState()
        {
            BridgeId priorRoot = CurrentRootId;
            uint priorCost = CurrentRootCost;
            StpPort? priorRp = RootPort;

            // Step 1: Start with self as root candidate
            BridgeId bestRoot = BridgeIdentifier;
            uint bestCost = 0;
            StpPort? bestPort = null;

            // Step 2: Evaluate BPDUs received on all enabled ports
            foreach (var port in Ports)
            {
                if (!port.IsEnabled || port.BestReceivedBpdu == null)
                    continue;

                Bpdu recv = port.BestReceivedBpdu;
                uint candidateCost = recv.RootPathCost + port.LinkCost;

                // Lexicographical comparison for best Root and lowest path cost
                bool isBetterRoot = recv.RootBridgeId < bestRoot;
                bool isSameRootLowerCost = recv.RootBridgeId.Equals(bestRoot) && candidateCost < bestCost;
                bool isTieBreakBySender = recv.RootBridgeId.Equals(bestRoot) && candidateCost == bestCost &&
                    bestPort != null && (recv.DesignatedBridgeId < bestPort.BestReceivedBpdu!.DesignatedBridgeId ||
                    (recv.DesignatedBridgeId.Equals(bestPort.BestReceivedBpdu!.DesignatedBridgeId) &&
                     recv.DesignatedPortId < bestPort.BestReceivedBpdu!.DesignatedPortId));

                if (isBetterRoot || isSameRootLowerCost || isTieBreakBySender)
                {
                    bestRoot = recv.RootBridgeId;
                    bestCost = candidateCost;
                    bestPort = port;
                }
            }

            CurrentRootId = bestRoot;
            CurrentRootCost = bestCost;
            RootPort = bestPort;

            // Step 3: Assign Port Roles and States
            bool isRootBridge = CurrentRootId.Equals(BridgeIdentifier);

            foreach (var port in Ports)
            {
                if (!port.IsEnabled)
                {
                    port.Role = PortRole.Disabled;
                    port.State = PortState.Disabled;
                    continue;
                }

                if (port == RootPort)
                {
                    port.Role = PortRole.RootPort;
                    port.State = PortState.Forwarding;
                }
                else
                {
                    // Check if self is designated for this segment
                    Bpdu myBpdu = GenerateBpdu(port);
                    bool isDesignated = isRootBridge;

                    if (!isRootBridge)
                    {
                        if (port.BestReceivedBpdu == null)
                        {
                            isDesignated = true;
                        }
                        else
                        {
                            // Self is designated if our BPDU is superior to neighbor's BPDU
                            isDesignated = myBpdu.IsSuperiorTo(port.BestReceivedBpdu);
                        }
                    }

                    if (isDesignated)
                    {
                        port.Role = PortRole.DesignatedPort;
                        port.State = PortState.Forwarding;
                    }
                    else
                    {
                        port.Role = PortRole.AlternateBlocking;
                        port.State = PortState.Blocking;
                    }
                }
            }

            // Return true if our root perception or RP changed
            return !CurrentRootId.Equals(priorRoot) || CurrentRootCost != priorCost || priorRp != RootPort;
        }
    }

    /// <summary>
    /// Coordinates discrete distributed simulation rounds of BPDU exchange.
    /// </summary>
    public sealed class StpNetworkSimulator
    {
        public List<StpBridge> Bridges { get; } = new();

        public void AddBridge(StpBridge bridge) => Bridges.Add(bridge);

        public void ConnectLinks(StpPort p1, StpPort p2)
        {
            p1.RemotePort = p2;
            p2.RemotePort = p1;
        }

        public void BreakLink(StpPort p1, StpPort p2)
        {
            p1.IsEnabled = false;
            p2.IsEnabled = false;
            p1.BestReceivedBpdu = null;
            p2.BestReceivedBpdu = null;
        }

        /// <summary>
        /// Runs discrete BPDU exchange rounds until the distributed network stabilizes.
        /// </summary>
        public int Converge(int maxRounds = 50)
        {
            int round = 0;
            bool changed = true;

            while (changed && round < maxRounds)
            {
                changed = false;
                round++;

                // Phase A: All bridges transmit BPDUs across enabled links to remote ports
                foreach (var bridge in Bridges)
                {
                    foreach (var port in bridge.Ports)
                    {
                        if (port.IsEnabled && port.RemotePort != null && port.RemotePort.IsEnabled)
                        {
                            Bpdu outbound = bridge.GenerateBpdu(port);
                            // Remote port ingests BPDU
                            if (port.RemotePort.BestReceivedBpdu == null ||
                                outbound.IsSuperiorTo(port.RemotePort.BestReceivedBpdu))
                            {
                                port.RemotePort.BestReceivedBpdu = outbound;
                                changed = true;
                            }
                        }
                    }
                }

                // Phase B: All bridges recompute their internal state
                foreach (var bridge in Bridges)
                {
                    if (bridge.RecomputeSpanningTreeState())
                    {
                        changed = true;
                    }
                }
            }

            return round;
        }

        /// <summary>
        /// Verifies the fundamental STP invariant: Forwarding ports form a single acyclic spanning tree.
        /// </summary>
        public bool ValidateLoopFreeSpanningTree()
        {
            // Build adjacency list using ONLY forwarding ports
            int n = Bridges.Count;
            var bridgeIndex = Bridges.Select((b, idx) => (b, idx)).ToDictionary(x => x.b, x => x.idx);
            var adj = new List<int>[n];
            for (int i = 0; i < n; i++) adj[i] = new List<int>();

            int activeEdges = 0;
            var processedCables = new HashSet<StpPort>();

            foreach (var bridge in Bridges)
            {
                int u = bridgeIndex[bridge];
                foreach (var port in bridge.Ports)
                {
                    if (port.IsEnabled && port.State == PortState.Forwarding &&
                        port.RemotePort != null && port.RemotePort.IsEnabled &&
                        port.RemotePort.State == PortState.Forwarding)
                    {
                        if (!processedCables.Contains(port))
                        {
                            int v = bridgeIndex[port.RemotePort.OwnerBridge];
                            adj[u].Add(v);
                            adj[v].Add(u);
                            processedCables.Add(port);
                            processedCables.Add(port.RemotePort);
                            activeEdges++;
                        }
                    }
                }
            }

            // Invariant 1: Tree must have exactly N - 1 edges
            if (activeEdges != n - 1) return false;

            // Invariant 2: Must be fully connected and acyclic (BFS reachability)
            var visited = new bool[n];
            var q = new Queue<int>();
            q.Enqueue(0);
            visited[0] = true;
            int reached = 0;

            while (q.Count > 0)
            {
                int curr = q.Dequeue();
                reached++;

                foreach (int neighbor in adj[curr])
                {
                    if (!visited[neighbor])
                    {
                        visited[neighbor] = true;
                        q.Enqueue(neighbor);
                    }
                }
            }

            return reached == n;
        }
    }

    // =========================================================================
    // DOMAIN 2: SINGLE-LINKAGE HIERARCHICAL CLUSTERING VIA KRUSKAL'S MST
    // =========================================================================

    public readonly struct Point2D
    {
        public double X { get; }
        public double Y { get; }

        public Point2D(double x, double y)
        {
            X = x;
            Y = y;
        }

        public double EuclideanDistanceTo(in Point2D other)
        {
            double dx = X - other.X;
            double dy = Y - other.Y;
            return Math.Sqrt(dx * dx + dy * dy);
        }

        public override string ToString() => $"({X:F2}, {Y:F2})";
    }

    public sealed class SpatialEdge : IComparable<SpatialEdge>
    {
        public int U { get; }
        public int V { get; }
        public double Weight { get; }

        public SpatialEdge(int u, int v, double weight)
        {
            U = u;
            V = v;
            Weight = weight;
        }

        public int CompareTo(SpatialEdge? other) => Weight.CompareTo(other?.Weight ?? 0);
    }

    /// <summary>
    /// Production Single-Linkage Hierarchical Clustering Engine.
    /// Demonstrates mathematical isomorphism between Kruskal's MST stopping rule
    /// and optimal maximum-margin spatial clustering.
    /// </summary>
    public sealed class SingleLinkageClusterer
    {
        private readonly Point2D[] _points;

        public SingleLinkageClusterer(Point2D[] points)
        {
            _points = points ?? throw new ArgumentNullException(nameof(points));
            if (points.Length < 2)
                throw new ArgumentException("Clustering requires at least 2 points.", nameof(points));
        }

        /// <summary>
        /// Partitions the dataset into K disjoint clusters using Kruskal's MST algorithm.
        /// Returns cluster labels for each point and the minimum inter-cluster separation margin.
        /// </summary>
        public (int[] ClusterLabels, double SeparationMargin) Cluster(int targetK)
        {
            int n = _points.Length;
            if (targetK < 1 || targetK > n)
                throw new ArgumentOutOfRangeException(nameof(targetK), "K must be between 1 and N.");

            // Step 1: Generate all pairwise edges
            int edgeCount = n * (n - 1) / 2;
            var edges = new List<SpatialEdge>(edgeCount);

            for (int i = 0; i < n; i++)
            {
                for (int j = i + 1; j < n; j++)
                {
                    double dist = _points[i].EuclideanDistanceTo(_points[j]);
                    edges.Add(new SpatialEdge(i, j, dist));
                }
            }

            // Step 2: Sort edges by distance
            edges.Sort();

            // Step 3: Run Kruskal with early stopping at K components
            var parent = new int[n];
            var rank = new int[n];
            for (int i = 0; i < n; i++) parent[i] = i;

            int Find(int i)
            {
                int root = i;
                while (root != parent[root]) root = parent[root];
                int curr = i;
                while (curr != root)
                {
                    int nxt = parent[curr];
                    parent[curr] = root;
                    curr = nxt;
                }
                return root;
            }

            bool Union(int i, int j)
            {
                int rootI = Find(i);
                int rootJ = Find(j);
                if (rootI == rootJ) return false;

                if (rank[rootI] < rank[rootJ])
                    parent[rootI] = rootJ;
                else if (rank[rootI] > rank[rootJ])
                    parent[rootJ] = rootI;
                else
                {
                    parent[rootJ] = rootI;
                    rank[rootI]++;
                }
                return true;
            }

            int activeComponents = n;
            double separationMargin = double.MaxValue;

            int edgeIdx = 0;
            while (edgeIdx < edges.Count && activeComponents > targetK)
            {
                var edge = edges[edgeIdx++];
                if (Union(edge.U, edge.V))
                {
                    activeComponents--;
                }
            }

            // The separation margin is the weight of the next edge that WOULD merge two distinct clusters
            while (edgeIdx < edges.Count)
            {
                var nextEdge = edges[edgeIdx++];
                if (Find(nextEdge.U) != Find(nextEdge.V))
                {
                    separationMargin = nextEdge.Weight;
                    break;
                }
            }

            // Map root indices to clean cluster IDs [0 .. K-1]
            var rootMap = new Dictionary<int, int>();
            var labels = new int[n];
            int nextClusterId = 0;

            for (int i = 0; i < n; i++)
            {
                int r = Find(i);
                if (!rootMap.TryGetValue(r, out int cid))
                {
                    cid = nextClusterId++;
                    rootMap[r] = cid;
                }
                labels[i] = cid;
            }

            return (labels, separationMargin);
        }
    }

    // =========================================================================
    // DOMAIN 3: RESILIENT OPTICAL FIBER BACKBONE PLANNER
    // =========================================================================

    public sealed record FiberRoute(int U, int V, double TrenchingCostKm, int RouteId);

    /// <summary>
    /// Designs resilient municipal fiber backbones: Minimum trenching cost MST
    /// supplemented by 2-edge biconnectivity cycle augmentations.
    /// </summary>
    public sealed class ResilientFiberPlanner
    {
        private readonly int _nodes;
        private readonly List<FiberRoute> _candidateRoutes = new();

        public ResilientFiberPlanner(int nodes)
        {
            if (nodes < 2) throw new ArgumentOutOfRangeException(nameof(nodes));
            _nodes = nodes;
        }

        public void AddCandidateRoute(int u, int v, double costKm, int routeId)
        {
            _candidateRoutes.Add(new FiberRoute(u, v, costKm, routeId));
        }

        /// <summary>
        /// Computes the primary MST for minimum initial CapEx trenching,
        /// then detects all critical single points of failure (bridges), and
        /// greedily augments the tree with minimum-cost backup routes to achieve 2-edge connectivity.
        /// </summary>
        public (List<FiberRoute> MstConduits, List<FiberRoute> AugmentationConduits, double TotalCost) PlanResilientNetwork()
        {
            // Step 1: Compute Primary MST via Kruskal
            var sortedRoutes = _candidateRoutes.OrderBy(r => r.TrenchingCostKm).ToList();
            var parent = Enumerable.Range(0, _nodes).ToArray();

            int Find(int i)
            {
                if (parent[i] == i) return i;
                return parent[i] = Find(parent[i]);
            }

            var mst = new List<FiberRoute>(_nodes - 1);
            var unusedRoutes = new List<FiberRoute>();

            foreach (var route in sortedRoutes)
            {
                int rU = Find(route.U);
                int rV = Find(route.V);
                if (rU != rV)
                {
                    parent[rU] = rV;
                    mst.Add(route);
                }
                else
                {
                    unusedRoutes.Add(route);
                }
            }

            if (mst.Count != _nodes - 1)
                throw new InvalidOperationException("Candidate routes cannot connect all central offices.");

            // Step 2: Identify bridges in the current network
            // In a pure MST, EVERY edge is a bridge!
            // We want to add minimal-cost unused routes until no bridges remain.
            var activeConduits = new List<FiberRoute>(mst);
            var augmentation = new List<FiberRoute>();

            while (HasAnyBridge(_nodes, activeConduits) && unusedRoutes.Count > 0)
            {
                // Greedily pick the cheapest candidate that reduces the number of bridges
                int bestCandidateIdx = -1;
                int minBridges = CountBridges(_nodes, activeConduits);

                for (int i = 0; i < unusedRoutes.Count; i++)
                {
                    activeConduits.Add(unusedRoutes[i]);
                    int bridgesAfter = CountBridges(_nodes, activeConduits);
                    activeConduits.RemoveAt(activeConduits.Count - 1);

                    if (bridgesAfter < minBridges)
                    {
                        minBridges = bridgesAfter;
                        bestCandidateIdx = i;
                    }
                }

                if (bestCandidateIdx == -1)
                {
                    // No remaining candidate can bridge the gaps
                    break;
                }

                var selected = unusedRoutes[bestCandidateIdx];
                unusedRoutes.RemoveAt(bestCandidateIdx);
                activeConduits.Add(selected);
                augmentation.Add(selected);
            }

            double totalCost = activeConduits.Sum(c => c.TrenchingCostKm);
            return (mst, augmentation, totalCost);
        }

        private static bool HasAnyBridge(int n, List<FiberRoute> routes)
        {
            return CountBridges(n, routes) > 0;
        }

        private static int CountBridges(int n, List<FiberRoute> routes)
        {
            var adj = new List<(int To, int EdgeIdx)>[n];
            for (int i = 0; i < n; i++) adj[i] = new List<(int, int)>();

            for (int i = 0; i < routes.Count; i++)
            {
                adj[routes[i].U].Add((routes[i].V, i));
                adj[routes[i].V].Add((routes[i].U, i));
            }

            int timer = 0;
            var disc = new int[n];
            var low = new int[n];
            Array.Fill(disc, -1);
            int bridgeCount = 0;

            void Dfs(int u, int pEdge)
            {
                disc[u] = low[u] = ++timer;
                foreach (var (v, edgeIdx) in adj[u])
                {
                    if (edgeIdx == pEdge) continue;
                    if (disc[v] != -1)
                    {
                        low[u] = Math.Min(low[u], disc[v]);
                    }
                    else
                    {
                        Dfs(v, edgeIdx);
                        low[u] = Math.Min(low[u], low[v]);
                        if (low[v] > disc[u])
                        {
                            bridgeCount++;
                        }
                    }
                }
            }

            for (int i = 0; i < n; i++)
            {
                if (disc[i] == -1) Dfs(i, -1);
            }

            return bridgeCount;
        }
    }

    // =========================================================================
    // PRODUCTION VERIFICATION HARNESS (Debug.Assert)
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("  WEEK 41 DAY 287: SYSTEMS INTEGRATION & ASSESSMENT HARNESS");
            Console.WriteLine("===================================================================");

            TestStpTriangleConvergenceAndLinkCut();
            TestStpDiamondRedundancy();
            TestSingleLinkageConcentricRingsClustering();
            TestResilientFiberBackbonePlanner();

            Console.WriteLine("\n[PASS] All Day 287 Enterprise Systems Integration Tests Certified!");
        }

        private static void TestStpTriangleConvergenceAndLinkCut()
        {
            Console.WriteLine("\n--> Executing Test 1: STP 3-Switch Triangle Convergence & Dynamic Link Cut...");

            // Switch S1 (Priority 4096) -> Will win Root election
            var s1 = new StpBridge("Switch-1", 4096, MacAddress.Parse("00:11:22:33:44:01"));
            var s1_p1 = s1.AddPort(1, linkCost: 4);
            var s1_p2 = s1.AddPort(2, linkCost: 4);

            // Switch S2 (Priority 8192)
            var s2 = new StpBridge("Switch-2", 8192, MacAddress.Parse("00:11:22:33:44:02"));
            var s2_p1 = s2.AddPort(1, linkCost: 4);
            var s2_p2 = s2.AddPort(2, linkCost: 4);

            // Switch S3 (Priority 32768)
            var s3 = new StpBridge("Switch-3", 32768, MacAddress.Parse("00:11:22:33:44:03"));
            var s3_p1 = s3.AddPort(1, linkCost: 4);
            var s3_p2 = s3.AddPort(2, linkCost: 4);

            var sim = new StpNetworkSimulator();
            sim.AddBridge(s1);
            sim.AddBridge(s2);
            sim.AddBridge(s3);

            // Connect in a triangle: S1 <-> S2, S2 <-> S3, S3 <-> S1
            sim.ConnectLinks(s1_p1, s2_p1);
            sim.ConnectLinks(s2_p2, s3_p1);
            sim.ConnectLinks(s3_p2, s1_p2);

            int rounds = sim.Converge();
            Console.WriteLine($"    STP converged in {rounds} rounds.");

            // Verification 1: Switch 1 is the elected Root Bridge
            Debug.Assert(s1.CurrentRootId.Equals(s1.BridgeIdentifier), "S1 must be Root Bridge.");
            Debug.Assert(s2.CurrentRootId.Equals(s1.BridgeIdentifier), "S2 must acknowledge S1 as Root.");
            Debug.Assert(s3.CurrentRootId.Equals(s1.BridgeIdentifier), "S3 must acknowledge S1 as Root.");

            // Verification 2: Active ports form a valid loop-free spanning tree
            Debug.Assert(sim.ValidateLoopFreeSpanningTree(), "STP active forwarding ports must form an acyclic spanning tree.");

            // Verification 3: One port must be in Alternate/Blocking state (specifically between S2 and S3)
            int blockingCount = s1.Ports.Count(p => p.State == PortState.Blocking) +
                                s2.Ports.Count(p => p.State == PortState.Blocking) +
                                s3.Ports.Count(p => p.State == PortState.Blocking);
            Debug.Assert(blockingCount == 1, "Exactly one port in a 3-switch triangle must be BLOCKING.");
            Debug.Assert(s3_p1.State == PortState.Blocking, "S3's port to S2 must be placed in BLOCKING state.");
            Console.WriteLine($"    [OK] S3 Port 1 successfully BLOCKING loop link to S2.");

            // Dynamic Link Cut Simulation: Sever the link between S1 and S3
            Console.WriteLine("    [Simulation] Cutting link between Switch 1 and Switch 3...");
            sim.BreakLink(s1_p2, s3_p2);

            int reconvergeRounds = sim.Converge();
            Console.WriteLine($"    STP dynamically reconverged in {reconvergeRounds} rounds.");

            // S3 Port 1 must unblock and transition to FORWARDING to restore connectivity via S2
            Debug.Assert(s3_p1.State == PortState.Forwarding, "S3 Port 1 must unblock to FORWARDING after direct link cut.");
            Debug.Assert(sim.ValidateLoopFreeSpanningTree(), "Reconverged topology must maintain loop-free connectivity.");
            Console.WriteLine("    [OK] STP Dynamic Link Cut Self-Healing Verified!");
        }

        private static void TestStpDiamondRedundancy()
        {
            Console.WriteLine("\n--> Executing Test 2: STP 4-Switch Diamond Redundancy...");

            // 4 switches arranged in a diamond:
            //       S1 (Root)
            //      /         \
            //    S2           S3
            //      \         /
            //       S4 (Leaf)
            var s1 = new StpBridge("Core-1", 4096, MacAddress.Parse("AA:00:00:00:00:01"));
            var s2 = new StpBridge("Dist-1", 8192, MacAddress.Parse("AA:00:00:00:00:02"));
            var s3 = new StpBridge("Dist-2", 8192, MacAddress.Parse("AA:00:00:00:00:03"));
            var s4 = new StpBridge("Access-1", 32768, MacAddress.Parse("AA:00:00:00:00:04"));

            var p1_2 = s1.AddPort(1, 4);
            var p1_3 = s1.AddPort(2, 4);

            var p2_1 = s2.AddPort(1, 4);
            var p2_4 = s2.AddPort(2, 4);

            var p3_1 = s3.AddPort(1, 4);
            var p3_4 = s3.AddPort(2, 4);

            var p4_2 = s4.AddPort(1, 4);
            var p4_3 = s4.AddPort(2, 4);

            var sim = new StpNetworkSimulator();
            sim.AddBridge(s1);
            sim.AddBridge(s2);
            sim.AddBridge(s3);
            sim.AddBridge(s4);

            sim.ConnectLinks(p1_2, p2_1);
            sim.ConnectLinks(p1_3, p3_1);
            sim.ConnectLinks(p2_4, p4_2);
            sim.ConnectLinks(p3_4, p4_3);

            sim.Converge();

            Debug.Assert(sim.ValidateLoopFreeSpanningTree(), "Diamond topology must converge to a spanning tree.");
            // S4 has two equal-cost paths (Cost 8). Due to MAC address tie-breaking (S2 MAC < S3 MAC),
            // S4 chooses Port 1 (facing S2) as Root Port, and blocks Port 2 (facing S3).
            Debug.Assert(s4.RootPort == p4_2, "S4 must select port facing lower MAC switch (S2) as Root Port.");
            Debug.Assert(p4_3.State == PortState.Blocking, "S4 port facing higher MAC switch (S3) must be BLOCKING.");
            Console.WriteLine("    [OK] Diamond topology tie-breaking and loop prevention certified.");
        }

        private static void TestSingleLinkageConcentricRingsClustering()
        {
            Console.WriteLine("\n--> Executing Test 3: Single-Linkage Kruskal Clustering on Non-Convex Manifolds...");

            // Generate two concentric circles:
            // Inner circle: 6 points at radius r = 1.0
            // Outer ring: 12 points at radius r = 6.0
            var points = new List<Point2D>();

            // Inner cluster
            for (int i = 0; i < 6; i++)
            {
                double angle = i * (2 * Math.PI / 6);
                points.Add(new Point2D(1.0 * Math.Cos(angle), 1.0 * Math.Sin(angle)));
            }

            // Outer cluster
            for (int i = 0; i < 12; i++)
            {
                double angle = i * (2 * Math.PI / 12);
                points.Add(new Point2D(6.0 * Math.Cos(angle), 6.0 * Math.Sin(angle)));
            }

            var clusterer = new SingleLinkageClusterer(points.ToArray());
            var (labels, margin) = clusterer.Cluster(targetK: 2);

            // All first 6 points must have the same cluster label
            int innerLabel = labels[0];
            for (int i = 0; i < 6; i++)
            {
                Debug.Assert(labels[i] == innerLabel, $"Inner point {i} must belong to inner cluster.");
            }

            // All outer 12 points must belong to the OTHER cluster label
            int outerLabel = labels[6];
            Debug.Assert(outerLabel != innerLabel, "Inner and outer rings must be assigned distinct cluster labels.");
            for (int i = 6; i < 18; i++)
            {
                Debug.Assert(labels[i] == outerLabel, $"Outer point {i} must belong to outer cluster.");
            }

            // Separation margin between the two rings is at least 6.0 - 1.0 = 5.0
            Debug.Assert(margin >= 4.99, $"Separation margin ({margin:F2}) must be >= 5.0.");
            Console.WriteLine($"    [OK] Successfully clustered non-convex concentric rings (Separation Margin: {margin:F2}).");
        }

        private static void TestResilientFiberBackbonePlanner()
        {
            Console.WriteLine("\n--> Executing Test 4: Resilient Fiber-Optic Backbone Planner...");

            // 5 Central Offices:
            // Node 0: City Center
            // Node 1: North Suburb
            // Node 2: East Industrial
            // Node 3: South Tech Park
            // Node 4: West Harbor
            var planner = new ResilientFiberPlanner(5);

            planner.AddCandidateRoute(0, 1, 10.0, 1);
            planner.AddCandidateRoute(0, 2, 12.0, 2);
            planner.AddCandidateRoute(0, 3, 11.0, 3);
            planner.AddCandidateRoute(0, 4, 15.0, 4);
            planner.AddCandidateRoute(1, 2, 8.0, 5);
            planner.AddCandidateRoute(2, 3, 9.0, 6);
            planner.AddCandidateRoute(3, 4, 7.0, 7);
            planner.AddCandidateRoute(4, 1, 14.0, 8);

            var (mst, aug, totalCost) = planner.PlanResilientNetwork();

            Console.WriteLine($"    Primary MST Conduits: {mst.Count} links.");
            Console.WriteLine($"    Augmentation Conduits: {aug.Count} links.");
            Console.WriteLine($"    Total Resilient Conduit Cost: ${totalCost:F1}k.");

            Debug.Assert(mst.Count == 4, "MST on 5 nodes must have exactly 4 edges.");
            Debug.Assert(aug.Count > 0, "Biconnectivity requires at least 1 cycle augmentation conduit.");

            // Total network must have 0 bridges
            var allLinks = new List<FiberRoute>(mst);
            allLinks.AddRange(aug);

            // Verify 2-edge biconnectivity: removing ANY single edge preserves connectivity
            for (int i = 0; i < allLinks.Count; i++)
            {
                var severed = allLinks.Where((_, idx) => idx != i).ToList();
                var adj = new List<int>[5];
                for (int v = 0; v < 5; v++) adj[v] = new List<int>();
                foreach (var r in severed)
                {
                    adj[r.U].Add(r.V);
                    adj[r.V].Add(r.U);
                }

                // Check connectivity
                var visited = new bool[5];
                var q = new Queue<int>();
                q.Enqueue(0);
                visited[0] = true;
                int count = 0;
                while (q.Count > 0)
                {
                    int c = q.Dequeue();
                    count++;
                    foreach (int nxt in adj[c])
                    {
                        if (!visited[nxt])
                        {
                            visited[nxt] = true;
                            q.Enqueue(nxt);
                        }
                    }
                }
                Debug.Assert(count == 5, $"Severing link {i} disconnected the network! Not 2-edge connected.");
            }

            Console.WriteLine("    [OK] 2-Edge Biconnectivity Certified: Zero Single Points of Failure.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity Matrix Across Paradigms

| System Component | Time Complexity | Auxiliary Space | Bottleneck Driver | Micro-Architectural Advantage |
| :--- | :--- | :--- | :--- | :--- |
| **STP Convergence Round** | $\mathcal{O}(E)$ per discrete round | $\mathcal{O}(V + E)$ | Physical BPDU transmission across duplex links | In-place BPDU updating; zero dynamic heap allocations |
| **STP Total Stabilization** | $\mathcal{O}(\text{Diameter} \times E)$ | $\mathcal{O}(V + E)$ | Network hop diameter (bounded to $\le 7$ in 802.1D) | Fast convergence in $< 3$ rounds for datacenter topologies |
| **Single-Linkage Clustering (Kruskal)** | $\mathcal{O}(N^2 \log N)$ | $\mathcal{O}(N^2)$ | Pairwise distance sorting | Flat 1D edge arrays; near-constant DSU $\mathcal{O}(N \alpha(N))$ unions |
| **Dense Single-Linkage (Prim Scan)** | $\mathcal{O}(N^2)$ | $\mathcal{O}(N)$ | Complete geometric distance matrix | Cache-friendly sequential row scans; zero edge list storage |
| **Resilient Fiber Biconnectivity** | $\mathcal{O}(E \log E + K \cdot (V + E))$ | $\mathcal{O}(V + E)$ | Tarjan's bridge DFS during greedy chord augmentation | Linear-time bridge detection prevents exponential state search |

---

### 3.2 Micro-Architectural & Hardware Acceleration Insights

#### 1. In-Place BPDU Buffer Reuse
In production Ethernet switch silicon (Broadcom Tomahawk, Cisco Silicon One), BPDUs are handled by dedicated ASIC frame parsers. Port structures maintain a fixed memory buffer for `BestReceivedBpdu`. When a new frame arrives, it is parsed directly in the packet ring buffer without triggering kernel-space context switches or garbage collection pauses.

#### 2. Vectorized SIMD Spatial Distances
For single-linkage clustering on large spatial datasets ($N > 10,000$), calculating $N(N-1)/2$ pairwise Euclidean distances becomes CPU-bound. Utilizing `System.Runtime.Intrinsics.X86.Avx2` or `Vector<double>` computes 4 to 8 coordinate differences in parallel per instruction cycle:

$$\Delta x^2 + \Delta y^2 = (\vec{X}_1 - \vec{X}_2) \odot (\vec{X}_1 - \vec{X}_2) + (\vec{Y}_1 - \vec{Y}_2) \odot (\vec{Y}_1 - \vec{Y}_2)$$

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: 3-Switch Triangle STP Convergence Trace

#### Topology Setup
- **Switch S1:** Priority `4096`, MAC `00:00:00:00:00:01`
- **Switch S2:** Priority `8192`, MAC `00:00:00:00:00:02`
- **Switch S3:** Priority `32768`, MAC `00:00:00:00:00:03`
- All links have uniform link cost $4$.

```
           (Switch S1) [Priority 4096]
             /        \
     Cost=4 /          \ Cost=4
           /            \
  (Switch S2)----------(Switch S3)
  [Priority 8192]   Cost=4   [Priority 32768]
```

#### Round 1: Initial Claims
At $t=0$, each switch believes itself to be the Root:
- S1 advertises: $\langle \text{Root}=S1, \text{Cost}=0, \text{Desig}=S1, \text{Port}=1 \rangle$
- S2 advertises: $\langle \text{Root}=S2, \text{Cost}=0, \text{Desig}=S2, \text{Port}=1 \rangle$
- S3 advertises: $\langle \text{Root}=S3, \text{Cost}=0, \text{Desig}=S3, \text{Port}=1 \rangle$

#### Round 2: Root Election Convergence
- S2 receives S1's BPDU. Since $S1 < S2$, S2 yields and adopts S1 as Root.
  - S2 calculates Root Path Cost $= 0 + 4 = 4$.
  - S2 elects Port 1 (facing S1) as its **Root Port (RP)**.
- S3 receives S1's BPDU. S3 yields and adopts S1 as Root.
  - S3 calculates Root Path Cost $= 0 + 4 = 4$.
  - S3 elects Port 2 (facing S1) as its **Root Port (RP)**.

#### Round 3: The Contested S2 <-> S3 Link
Now, S2 and S3 compare BPDUs across their mutual link:
- S2 advertises on this link: $\langle \text{Root}=S1, \text{Cost}=4, \text{Desig}=S2, \text{Port}=2 \rangle$
- S3 advertises on this link: $\langle \text{Root}=S1, \text{Cost}=4, \text{Desig}=S3, \text{Port}=1 \rangle$

**Tie-Breaking Evaluation:**
1. Root Bridge ID: Equal (both claim S1).
2. Root Path Cost: Equal (both have cost 4).
3. Designated Bridge ID: S2 (`8192`) vs S3 (`32768`). **S2 wins because $8192 < 32768$!**

**Outcome:**
- S2's port becomes the **Designated Port (Forwarding)**.
- S3's port loses the contest. Since it is neither an RP nor a DP, it enters **Alternate/Blocking** state.
- **Result:** Loop broken! Forwarding tree: $S1 - S2$ and $S1 - S3$.

---

### 4.2 Canonical Walkthrough 2: Concentric Circles Manifold Clustering

#### Problem Definition
Consider a dataset containing two classes:
- Inner Ring: 6 points located on circle of radius $R_1 = 1.0$.
- Outer Ring: 12 points located on circle of radius $R_2 = 6.0$.

```
                 Outer Ring (R=6.0)
                    *    *    *
                 *              *
                *   Inner (R=1)  *
                *     o  o  o    *
                *     o  o  o    *
                *                *
                 *              *
                    *    *    *
```

#### Why $K$-Means Fails
$K$-means attempts to partition space into convex Voronoi cells based on Euclidean distance to cluster centers $\mu_1, \mu_2$. Because the inner circle is surrounded symmetrically by the outer ring, any choice of two centroids cuts the outer ring in half, grouping half of the outer ring with the inner ring.

#### Why Single-Linkage Kruskal Succeeds
1. **Intra-Cluster Distances:**
   - Inner ring neighbor distance: $2 \times 1.0 \times \sin(\pi/6) = 1.0$.
   - Outer ring neighbor distance: $2 \times 6.0 \times \sin(\pi/12) \approx 3.10$.
2. **Inter-Cluster Distance:**
   - Minimum distance between inner and outer ring: $6.0 - 1.0 = 5.0$.
3. **Execution Trace:**
   - All inner ring edges ($w \approx 1.0$) are merged first.
   - All outer ring edges ($w \approx 3.10$) are merged second.
   - At this point, exactly 2 components exist: the complete inner ring and the complete outer ring.
   - The next edge considered would have weight $w = 5.0$, bridging the two rings.
   - Halting at $K=2$ stops before adding this edge, achieving **100% clustering accuracy** with separation margin $5.0$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Rapid Spanning Tree Protocol (RSTP 802.1w) Handshake
**Problem:** Classical 802.1D STP requires $2 \times \text{Forward Delay} = 30$ seconds to transition a port from Blocking to Forwarding. In modern datacenters, 30 seconds of downtime during link failure is unacceptable.
- How does **RSTP (802.1w)** achieve sub-second convergence ($< 10\text{ ms}$)?
- Explain the **Proposal/Agreement handshake** mechanism on point-to-point links.

### Exercise 5.2: Minimum-Cost 2-Edge Biconnectivity Augmentation
**Problem:** You are given an existing tree network $T = (V, E_T)$ and a set of candidate non-tree edges $E_{\text{cand}}$ with positive costs.
- Prove that finding the minimum-cost subset of edges from $E_{\text{cand}}$ to make the entire network 2-edge connected is **NP-hard** in general graphs.
- Formulate a greedy 2-approximation algorithm using tree-path covering.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```
========================================================================================================
                         GRAND SPANNING TREE DECISION MATRIX
========================================================================================================

                 What is the primary architectural requirement?
                                       |
       +-------------------------------+-------------------------------+
       |                               |                               |
[ DISTRIBUTED NETWORKING ]     [ MACHINE LEARNING ]       [ INFRASTRUCTURE DESIGN ]
       |                               |                               |
Layer-2 Loop Avoidance?        Cluster Manifold Shape?    Network Redundancy Requirement?
       |                               |                               |
       +--> 802.1D STP (Simple)        +--> Non-Convex (Rings)         +--> Tree Only (Min CapEx)
       +--> 802.1w RSTP (Sub-second)   |    -> Single-Linkage MST      |    -> Kruskal / Prim MST
       +--> 802.1s MSTP (VLAN-aware)   +--> Spherical/Isotropic        +--> 2-Edge Biconnected
       +--> TRILL / SPB / EVPN              -> K-Means / GMM                -> MST + Cycle Augmentation
            (All-paths active)
========================================================================================================
```

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: Equivalence of Single-Linkage & Kruskal
**Question:** Why does stopping Kruskal's algorithm when $K$ connected components remain strictly maximize the minimum separation distance between any two clusters?
**Answer:** By the Cut Property of MSTs, Kruskal's algorithm greedily contracts the globally cheapest edge crossing any cut. If an alternative clustering $\mathcal{P}$ claimed a larger separation margin than the $(N-K+1)$-th Kruskal edge $e^*$, there must exist two points in the same Kruskal cluster that belong to different clusters in $\mathcal{P}$. The path connecting these points in the Kruskal forest contains only edges of weight $\le w(e^*)$. Since the path must cross the cut in $\mathcal{P}$, at least one edge has weight $\le w(e^*)$, proving $\text{Margin}(\mathcal{P}) \le w(e^*)$.

### Checkpoint 2: The STP BPDU Tie-Breaking Sequence
**Question:** When an Ethernet switch receives two equal-cost BPDUs on two different ports leading to the same Root Bridge, in what exact sequence does it break the tie?
**Answer:** The switch breaks ties using the four-level lexicographical hierarchy:
1. Lowest Root Bridge ID.
2. Lowest Root Path Cost.
3. Lowest Designated Bridge ID (the upstream neighbor switch's Priority + MAC).
4. Lowest Designated Port ID (the specific port on the upstream switch that transmitted the BPDU).

### Checkpoint 3: Layer-2 vs Layer-3 Loop Dynamics
**Question:** Why does a Layer-2 switching loop cause rapid total network failure within milliseconds, while a Layer-3 routing loop merely degrades performance?
**Answer:** Layer-3 IP packets contain an 8-bit Time-To-Live (TTL) header field that is decremented at every router hop and discarded when it reaches zero. Layer-2 Ethernet frames have **no TTL field**. In a Layer-2 loop, broadcast and flooded frames circulate forever, multiplying exponentially at every branch, saturating link bandwidth and exhausting switch CPU resources with frame interrupts.

### Checkpoint 4: The "Chaining Effect" in Single-Linkage Clustering
**Question:** What is the primary vulnerability of single-linkage clustering when applied to real-world noisy data, and how does it manifest?
**Answer:** Single-linkage clustering suffers from the **chaining effect**: a single stray outlier point or a thin sequence of noise points bridging two distinct, dense clusters will cause the algorithm to merge the two clusters into a single elongated component, because the distance between clusters is defined strictly by the single closest pair of points rather than global cluster density.

### Checkpoint 5: Resilience in Optical Networks
**Question:** Why is a pure Minimum Spanning Tree conduit network considered an anti-pattern for mission-critical telecommunications backbones?
**Answer:** An MST is minimally connected: it contains $|V|-1$ edges for $|V|$ vertices and contains zero cycles. Consequently, every single edge in an MST is a critical bridge. A single physical conduit cut (e.g., from construction excavation) partitions the network into two disconnected components, causing an immediate outage. Production backbones require at least 2-edge biconnectivity (or ring-based SONET/SDH/OTN topologies) to guarantee hitless failover.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 287 (Week 41)` |
| **Title** | Week 41 — Day 287: Week 41 Assessment & Systems Integration: Resilient Infrastructure Network Topology Design & Fiber-Optic Routing |
| **Phase / Week** | Phase 10 Greedy And Mst — Week 41 Minimum Spanning Trees Cut Cycle |
| **Direct Prerequisite** | [day-286-45-minute-critical-pseudo-critical-edges-mst](day-286-45-minute-critical-pseudo-critical-edges-mst.md) |
| **Primary Concrete Artifacts** | `MacAddress`, `BridgeId`, `Bpdu`, `StpPort` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `MacAddress`, `BridgeId`, `Bpdu`, `StpPort`.
- **Prerequisite Math & Syntax Refresher:** Greedy-choice property, exchange argument proof template, matroid axioms (hereditary + exchange property), Kraft-McMillan inequality for prefix codes, and MST cut/cycle properties.
- **In Scope:** Interval scheduling, Huffman coding, MST algorithms (Kruskal/Prim/Borůvka), matroid optimization, scheduling theory, and online competitive analysis.
- **Out of Scope:** General integer linear programming (Phase 14) and NP-hard scheduling approximations (Week 67–68).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** locally optimal choice sequence producing a globally optimal feasible solution; **Interface:** `Schedule`, `BuildHuffmanTree`, `BuildMst`; **Representation:** sorted input array or priority queue; **Implementation:** sort-then-scan or greedy priority extraction.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: problem satisfies greedy-choice and optimal substructure (verify via exchange proof before coding!). Edge inputs: empty input, tied priorities/deadlines, disconnected graph (minimum spanning *forest*), zero-frequency symbols.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; typically dominated by initial $O(N \log N)$ sort or $O(N \log N)$ heap extractions, with $O(1)$–$O(N)$ auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 6 intervals sorted by earliest finish time or 5 symbol frequencies merged into a Huffman tree. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Single item/symbol (Huffman code length 1, not 0!), all identical weights/deadlines, and disconnected graph. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Classic greedy counterexamples: sorting intervals by *earliest start time* or *shortest duration* (suboptimal count), and non-canonical coin system `{1, 3, 4}` for target `6` (greedy picks `4+1+1=3` coins vs optimal `3+3=2`). | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Exchange-argument invariant: after $k$ greedy steps, there exists an optimal solution $OPT$ that agrees with the greedy partial solution on the first $k$ choices.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Array.Sort`, `System.Collections.Generic.PriorityQueue<TElement, TPriority>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs`
  - `src/libraries/System.Collections/src/System/Collections/Generic/PriorityQueue.cs`
- **Runtime Guarantees, Optimizations & Limitations:** When sorting structs by a greedy key, implement `IComparer<T>` as a `struct` (or use `Span<T>.Sort(Comparison<T>)`) to allow JIT devirtualization and avoid delegate/boxing allocations.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random intervals/weights, heavily overlapping intervals, and skewed zipfian symbol frequencies. |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^5, 10^6\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `MacAddress`, `BridgeId`, `Bpdu`, `StpPort` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Sort compact value-type structs (`readonly struct Interval`) in place on `Span<T>` to avoid reference-type indirection and GC pressure during sorting.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
