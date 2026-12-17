# Guide 04 — Cloud Networking Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.04 of 15 | ADR-CLOUD-004**

**Baseline:** 13 December 2026. **Status:** authored design and selected official reference checks; implementation, execution and approval pending.

## 01 — Core principles and mental models

### 1.1 Scope and inherited contracts

The [master roadmap](enterprise-engineering-master-roadmap.md) requires verification of private connectivity and denied routes. [Guide 01](cloud-architecture-fundamentals-decision-guide.md) selects managed services first subject to compatibility. [Guide 02](cloud-landing-zones-governance-decision-guide.md) establishes environment subscriptions, identity separation and centrally governed connectivity. [Guide 03](cloud-infrastructure-as-code-decision-guide.md) specifies Bicep primary, separately owned Terraform alternative, reviewed changes and protected evidence. Reuse the [Phase 04 integration review](phase-04-security-engineering-integration-review.md): SQL is the single financial authority; authorization is transaction-local; maker and checker differ; durable idempotency, outbox/inbox, independent reconciliation, privacy and writer fencing remain mandatory. D02–D16 remain open as applicable. Network connectivity never confers financial authority.

| Evidence label | Meaning |
|---|---|
| V-DOC | Observed in prior handbook or roadmap |
| V-REF | Limited claim checked against official documentation |
| P | Proposed design, illustrative calculation or experiment |
| U | Unknown or not established |
| E | Executed evidence bound to artifact and environment; none here |
| A | Independent approval; none here |

All topology, thresholds, prices and snippets are P unless otherwise marked. Use synthetic records, dedicated authorized sandbox subscriptions, spend limits, cleanup ownership and approved destinations. No real customer traffic, credentials, financial rails or unauthorized packet captures. This is a teaching design, not a complete deployable repository.

### 1.2 Think in layers, paths and authorities

| OSI layer | Unit / function | Example | Failure symptom |
|---|---|---|---|
| 7 Application | Application message | HTTP, DNS, SQL protocol | HTTP 403, application timeout |
| 6 Presentation | Encoding, protection | TLS record encryption (conceptual mapping) | Certificate or encoding failure |
| 5 Session | Dialogue lifecycle | Session establishment/recovery | Session loss |
| 4 Transport | Segment/datagram | TCP, UDP | Reset, retransmission, timeout |
| 3 Network | IP packet | IPv4, IPv6, ICMP | No route, unreachable |
| 2 Data link | Frame | Ethernet, MAC | Local neighbor unreachable |
| 1 Physical | Signal | Fiber, copper, radio | Link down |

OSI is a reasoning model, not a strict implementation stack. TCP/IP combines application/session/presentation into application; transport maps to TCP/UDP; internet to IP; link to local networking. TLS sits above transport in common TCP applications; QUIC combines transport and cryptographic handshake over UDP. Azure virtual networking presents an IP abstraction rather than unrestricted Ethernet broadcast access. Do not assume a physical switch, VLAN or ARP behavior is exposed unchanged by the cloud fabric.

```mermaid
flowchart TD
  A[HTTP request and identity] --> B[TLS protection]
  B --> C[TCP segment or QUIC over UDP]
  C --> D[IP packet]
  D --> E[Link frame or virtual fabric]
  E --> F[Physical transmission]
```

A path is directional and time-dependent. Identify source principal, source IP, DNS name, resolved IP, route, policy, destination port, TLS identity, target principal and application authorization. A successful TCP connect proves only transport reachability. A valid TLS handshake proves peer identity under the configured trust policy, not customer account entitlement. A response from a proxy may not prove that the backend was reached.

### 1.3 Ethernet, MAC, ARP and IP

Ethernet frames identify local link endpoints by MAC address. Switches learn source MAC-to-port mappings. ARP resolves IPv4 next-hop addresses to link addresses on a local segment; for remote destinations the next hop is normally a router, not the remote host. IPv6 uses Neighbor Discovery over ICMPv6, not ARP. IPv6 addresses are 128 bits, IPv4 32 bits; IPv6 commonly uses /64 link prefixes, but cloud allocation rules and dual-stack support are service-specific. IPv6 routers do not fragment packets; source fragmentation and path MTU discovery apply. Do not disable all ICMPv6: neighbor discovery and packet-too-big signaling are essential. IPv4 ICMP includes unreachable and time-exceeded messages; ping failure can be expected on managed services and does not prove TCP failure. DHCP supplies addresses and network parameters; Azure assigns configured virtual NIC addresses via its platform. Configure static private IP allocation at the cloud resource layer when supported, not by inventing a guest address.

| Address category | Example | Engineering rule |
|---|---|---|
| Private IPv4 | 10.0.0.0/8, 172.16.0.0/12, 192.168.0.0/16 | Coordinate with enterprise IPAM before allocating |
| Loopback | 127.0.0.1, ::1 | Local process/host only |
| Link-local | 169.254.0.0/16, fe80::/10 | Scope-limited; cloud metadata endpoints require special care |
| Documentation | 192.0.2.0/24, 2001:db8::/32 | Teaching examples, not routable deployment choices |
| Public IP | Provider-assigned | Approved ingress/egress only |

### 1.4 Binary subnet calculations

IPv4 address 10.40.5.77 = `00001010.00101000.00000101.01001101`. A /26 mask is `11111111.11111111.11111111.11000000` = 255.255.255.192. Bitwise AND yields 10.40.5.64. Host bits = 6; total addresses = 2^6 = 64. Range 10.40.5.64–127. Conventional IPv4 usable count 62 for this subnet; Azure ordinary IPv4 allocation count 59 because the first four and last addresses are reserved (V-REF R01/R02). Azure reserves network .64, gateway .65, platform DNS mapping .66/.67 and last .127; normal allocations .68–126. Service reservations reduce capacity further. Do not subtract five again if a service formula already includes them.

| Prefix | Mask | Total | Azure ordinary usable |
|---|---|---:|---:|
| /16 | 255.255.0.0 | 65536 | 65531 |
| /20 | 255.255.240.0 | 4096 | 4091 |
| /22 | 255.255.252.0 | 1024 | 1019 |
| /23 | 255.255.254.0 | 512 | 507 |
| /24 | 255.255.255.0 | 256 | 251 |
| /25 | 255.255.255.128 | 128 | 123 |
| /26 | 255.255.255.192 | 64 | 59 |
| /27 | 255.255.255.224 | 32 | 27 |
| /28 | 255.255.255.240 | 16 | 11 |

CIDR aggregation requires alignment and contiguous blocks. 10.40.0.0/24 and 10.40.1.0/24 combine into 10.40.0.0/23; 10.40.1.0/24 and 10.40.2.0/24 do not form a single /23. IPAM reserves region/environment blocks, records owner, purpose, allocation and expiry; validates overlap across on-premises, partners, VNet, pod and service CIDRs. Avoid allocating all RFC1918 space casually. Dual stack requires separate IPv6 design, DNS AAAA validation, ACLs and flow evidence; IPv4 isolation does not imply IPv6 isolation.

### 1.5 Transport and application protocols

```mermaid
sequenceDiagram
  participant C as Client
  participant S as Server
  C->>S: SYN seq x
  S->>C: SYN ACK seq y ack x+1
  C->>S: ACK ack y+1
  C->>S: TLS handshake then application bytes
  S-->>C: ACK and response
  C->>S: FIN
  S-->>C: ACK
  S->>C: FIN
  C-->>S: ACK
```

TCP provides ordered reliable byte streams, not message boundaries. Sequence numbers count bytes; SYN and FIN consume sequence space. ACK indicates reception by transport, not durable business commit. TCP flow control uses receiver-advertised window; congestion control uses congestion window and estimates path capacity. Slow start grows sending window rapidly; congestion avoidance adjusts more conservatively; loss detection and retransmission depend on implementation (e.g., duplicate ACKs, SACK, RTO). CUBIC and BBR are examples, not interchangeable assumptions. Lost packets can block later bytes at TCP stream level. FIN is graceful half-close, RST aborts; TIME_WAIT protects tuple reuse. TCP keepalive is different from HTTP pooling and application deadlines.

UDP sends datagrams without TCP ordering, congestion control or delivery guarantees; applications such as QUIC implement their own reliability/congestion mechanisms. DNS uses UDP and TCP (large responses, truncation and other requirements); encrypted DNS variants include DoT/DoH. QUIC uses UDP, TLS 1.3 and independent streams, reducing cross-stream transport head-of-line blocking; congestion and shared network failures still affect streams. HTTP/2 multiplexes streams over TCP; HTTP/3 uses QUIC. TLS 1.3 protects confidentiality and integrity with certificate validation and key exchange; prohibit bypassing certificate hostname checks. Early data (0-RTT) can be replayed; do not permit non-idempotent financial operations via early data. HTTP/2/3 support depends on each ingress/proxy/backend hop; negotiate and measure separately.

### 1.6 Routing, NAT, MTU and connection lifetime

Routing selects a next hop based on destination prefix and policy. Forwarding moves a packet using the selected forwarding entry. Longest prefix match wins before equal-prefix preference rules. BGP exchanges reachability and attributes between routing domains, not encryption. Route propagation can introduce unintended paths; filter and review prefixes. NAT changes addresses; SNAT changes source, DNAT destination, PAT multiplexes ports. A firewall is an authorization policy engine, whereas NAT is translation; do not confuse private source addresses or NAT with access control.

Example: 10.40.4.10:49152 -> approved external 192.0.2.80:443; SNAT maps to documentation address 198.51.100.5:62001. Return traffic uses connection state to reverse translation. The reverse path must reach the stateful device; asymmetric routing can drop otherwise allowed traffic. Use connection reuse and bounded concurrency. Ephemeral source ports and NAT port capacity are separate constraints; tuple reuse depends on destination/protocol and timeout behavior.

MTU is maximum IP packet size on a link; TCP MSS is maximum payload per segment. At MTU 1500 with IPv4 header 20 and TCP header 20 (no options), MSS = 1460; IPv6 base header 40 gives 1440. Tunnel overhead reduces effective MTU, and TLS overhead reduces application payload further. Path MTU discovery relies on ICMP signals or packetization-layer discovery. IPv4 fragmentation can occur subject to DF; IPv6 routers cannot fragment. Small probes succeeding while large requests stall suggests MTU black hole, but verify retransmissions, policy and application behavior. Avoid changing MSS globally without measured evidence.

### 1.7 DNS is a distributed dependency

A stub resolver asks a recursive resolver, which may query root, TLD and authoritative servers, cache answers by TTL, and return A/AAAA/CNAME records. Negative answers also cache. DNS does not establish target authorization. Split-horizon resolution returns different answers in distinct trust contexts. Conditional forwarding sends selected suffixes to an approved resolver. TTL expiration does not guarantee immediate application reconnection; OS, resolver and client pools may retain addresses or connections. DNS failure tests must cover NXDOMAIN, SERVFAIL, timeout, stale answer and wrong public answer; never rely on hosts-file workarounds for production failover.

## 02 — Architecture and internal mechanisms

### 2.1 Banking connectivity architecture (P)

Retain separate production and nonproduction hubs or independently isolated routing domains as in ADR-CLOUD-002. DR is production-grade but has no active financial writer until fenced promotion. Shared governance is not shared packet forwarding. Use a regional hub-and-spoke topology as default for the initial banking cell; consider Virtual WAN when many sites/regions justify managed transit. Final regions/SKUs require current capacity, regulatory and service compatibility checks.

```mermaid
flowchart LR
  C[Customer internet] --> W[WAF approved public ingress]
  W --> AP[APIM private backend connectivity]
  O[Bank on premises] --> G[Approved ER or VPN gateway]
  subgraph PH[Production connectivity hub]
    G --> F[Azure Firewall]
    D[DNS Private Resolver]
  end
  subgraph P[Production spoke]
    AP --> A[ACA API and BFF]
    A --> Q[(SQL financial authority)]
    A --> R[(Redis derived cache)]
    A --> K[Key Vault]
    Q --> L[Outbox relay]
    L --> S[Service Bus]
    S --> J[ACA or AKS workers]
    J --> Q
  end
  F --> A
  A --> F
  J --> F
  A -. DNS .-> D
  J -. DNS .-> D
  subgraph NH[Independent nonproduction routing domain]
    NF[Firewall and resolver] --> N[Dev test UAT spokes]
    N --> ND[Synthetic private data]
  end
  subgraph DR[Recovery region and production grade hub]
    DF[DR firewall and resolver] --> DA[Standby cell no writer]
  end
  Q -. Approved replication only .-> DA
  A --> T[Approved telemetry collector]
  J --> T
  T --> M[Monitor and Sentinel]
```

This is logical rather than a literal route diagram: each arrow requires service-specific support, source/destination policy, DNS and identity. WAF can be Application Gateway or Front Door subject to feature/tier and origin connectivity; do not assume every APIM tier supports identical VNet injection, private endpoints or outbound integration. Shared monitoring can accept restricted telemetry without granting reverse workload access. Protect audit custody independently of operational monitoring. No dev/test path to live SQL, production Key Vault or settlement bus.

### 2.2 IPAM allocation and subnet plan (P)

Assume organization reserves 10.40.0.0/14 after confirming no collisions with all connected networks. Use 10.40.0.0/16 production primary, 10.41.0.0/16 nonproduction, 10.42.0.0/16 recovery, 10.43.0.0/16 reserved. Production hub 10.40.0.0/22; production workload spoke 10.40.4.0/22. Nonproduction hub 10.41.0.0/22; dev, test, UAT 10.41.4.0/22, 10.41.8.0/22, 10.41.12.0/22; stage uses separate production-grade 10.40.8.0/22 with synthetic data and no production entitlement. DR hub 10.42.0.0/22 and workload 10.42.4.0/22. Sandbox uses independently assigned nonpeered CIDR, not a slice casually reused. Reserve pod/service ranges separately; no overlap with connected network routes.

| Production VNet | Subnet | CIDR | Ordinary usable | Purpose / additional constraints |
|---|---|---|---:|---|
| Hub | AzureFirewallSubnet | 10.40.0.0/26 | 59 | Dedicated firewall subnet |
| Hub | AzureFirewallManagementSubnet | 10.40.0.64/26 | 59 | Where chosen firewall design requires it |
| Hub | GatewaySubnet | 10.40.0.128/26 | 59 | Gateway only; service-specific routing restrictions |
| Hub | Resolver inbound | 10.40.0.192/28 | 11 | Dedicated delegated subnet |
| Hub | Resolver outbound | 10.40.0.208/28 | 11 | Separate dedicated delegated subnet |
| Hub | AzureBastionSubnet | 10.40.1.0/26 | 59 | Optional approved management path |
| Hub | RouteServerSubnet | 10.40.1.64/26 | 59 | Optional BGP NVA integration; not needed by default |
| Spoke | ACA environment | 10.40.4.0/24 | 251 | Dedicated delegated subnet for selected profile |
| Spoke | AKS nodes | 10.40.5.0/24 | 251 | Overlay model; count nodes, surge and load balancer IPs |
| Spoke | SQL MI | 10.40.6.0/25 | 123 | Dedicated MI delegated subnet and network intent policy |
| Spoke | Private endpoints | 10.40.6.128/26 | 59 | Explicit policies and DNS zone groups |
| Spoke | APIM integration | 10.40.6.192/26 | 59 | Tier-specific; reserve but verify minimum size |
| Spoke | Application Gateway | 10.40.7.0/24 | 251 | Dedicated subnet; verify tier and frontend sizing |

An invalid candidate such as `10.40.0.256/26` demonstrates why string concatenation is not IPAM; reject it before deployment. Ordinary usable is not service capacity. Azure CNI Overlay pods use separate CIDR; propose 172.20.0.0/16 for primary, 172.21.0.0/16 for nonprod, 172.22.0.0/16 for DR and distinct nonoverlapping service CIDRs such as 172.28.0.0/20, subject to enterprise IPAM. Allocate per cluster, not blindly share ranges across clusters that may later connect. Confirm regional/provider restrictions, address space limits, and maximum expansion before commit.

### 2.3 VNet, routes, peering and transit

A VNet is a logical IP network boundary; subnet allocation supports policy, delegation and service placement. A subnet is not itself a security boundary: default NSG behavior may permit VNet traffic. VNet peering exchanges private connectivity between nonoverlapping networks, including global peering; peering is not transitive. Gateway transit can share a supported gateway through explicit settings; forwarding through NVA/firewall requires route configuration, allowed forwarded traffic and return-path design. Do not turn on gateway transit or broad forwarding in nonproduction just because a hub exists. Azure Virtual WAN provides managed transit hubs and route tables; isolate route associations/propagation and inspect effective connectivity; do not assume default propagation is safe. Azure Route Server exchanges BGP routes with NVAs, not a packet forwarding appliance. NVA requires IP forwarding, HA, route symmetry and operational ownership.

```mermaid
flowchart TD
  D[Destination IP] --> P[Match available routes]
  P --> L[Longest matching prefix]
  L --> T{Equal prefix candidates}
  T -->|Ordinary case| U[UDR then BGP then system]
  T -->|Service specific exceptions| X[Inspect effective routes]
  U --> H[Selected next hop]
  X --> H
  H --> S[Stateful policy and return path]
```

Azure ordinary equal-prefix precedence is UDR over BGP over system, but special routes and service constraints require effective-route inspection. Example route set for a workload subnet: 10.40.4.0/22 local system; 10.40.0.0/16 UDR to firewall; 10.60.0.0/16 learned BGP; 0.0.0.0/0 UDR firewall. Destination 10.40.5.25 matches /22, /16 and /0; /22 wins. Therefore a broad /16 UDR does not automatically inspect intra-spoke flows. Destination 10.60.1.5 matches BGP /16 and default UDR, so BGP wins. If policy requires inspection of on-prem traffic, install appropriate specific route/propagation policy and validate symmetry. Private endpoint /32 routes may override broad inspection paths; service-specific private endpoint network policies and route constraints matter. Never globally override managed-service required routes without compatibility checks.

| Source | Destination | Proposed route / decision |
|---|---|---|
| Public customer | Approved WAF frontend | Public TLS only |
| WAF/APIM | ACA API | Approved private backend path |
| ACA | SQL MI, Redis, Service Bus, Vault | Private path, target-specific auth |
| Worker | SQL posting procedures | Private path; data-plane least privilege |
| Prod workload | Internet | Forced egress via approved firewall except documented service paths |
| Nonprod | Prod/DR data subnets | No authorized path; explicit policy denies; test |
| On-prem operations | Approved management jump path | ER/VPN, PIM, scoped identity |
| DR | Primary | Only approved replication/control; no financial writer |

### 2.4 Firewall, NSG and egress

NSGs are stateful L3/L4 allow/deny filters; lower numerical priority evaluated first, inbound/outbound evaluated separately, existing flows can persist after rule changes. NSGs can be associated with supported subnets/NICs; both relevant layers must allow traffic. Application security groups group compatible NICs, not arbitrary PaaS endpoints; service tags represent provider-maintained address prefixes, not individual resource identities. Azure Firewall offers centrally managed stateful network and application policy, threat intelligence and SKU-dependent features; application rules target supported protocol/FQDN patterns, network rules target IP/port/protocol and supported FQDN cases with DNS proxy. Rule processing type/order and DNAT behavior matter; review effective policy rather than reading one rule alone. DNS proxy helps firewall and clients use consistent resolution. Premium TLS inspection requires governed trust roots, legal approval, exclusions for incompatible/pinned protocols, key custody and performance testing; not default for all banking flows. DDoS Protection mitigates network-level attacks for supported resources; WAF protects HTTP patterns; neither replaces rate limits, authentication or fraud controls.

NAT Gateway supplies explicit outbound SNAT for associated eligible subnets; it is not a firewall and does not itself authorize inbound traffic. A UDR to firewall can change the egress path; do not assume NAT attached to workload subnet translates traffic routed through another appliance. Model NAT on the actual egress subnet/topology only if supported. Azure Firewall SNAT capacity differs from NAT Gateway. Forced tunneling sends default traffic via central inspection/on-prem path, with management and service constraints. Default outbound access is not a reliable production design: use explicit egress and verify current service-specific requirements.

```mermaid
flowchart LR
  A[Workload socket] --> N[Subnet NSG outbound]
  N --> R[Effective next hop]
  R --> F[Stateful firewall rule]
  F --> S[Approved SNAT path]
  S --> E[External approved endpoint]
  E --> B[Return same stateful path]
  B --> A
```

### 2.5 Ingress and load balancing

Azure Load Balancer distributes L4 TCP/UDP flows, supports public/internal frontends and health probes; it does not terminate TLS as an HTTP proxy. Application Gateway provides regional L7 HTTP routing and optional WAF; TLS termination/re-encryption must validate backend certificates and hostname. Front Door is global HTTP edge delivery and WAF, with supported private origin options depending on tier/origin. Traffic Manager uses DNS responses to direct clients; it is not a packet proxy and DNS caching affects failover. APIM adds API governance, quotas, JWT validation and policies; it is not the financial authorization authority. Preserve real client identity only via trusted proxy forwarding configuration; do not trust arbitrary forwarded headers from internet clients. Health probes should be unauthenticated only on restricted probe paths and reveal no secrets; readiness should not become a shared-dependency outage amplifier. Rate-limit before expensive work and enforce transaction authorization in SQL.

### 2.6 Private Link, service endpoints and DNS

A private endpoint is a network interface with private IP representing a specific service resource/subresource; Private Link Service exposes supported producer services to consumers via private endpoints. Service endpoints instead extend VNet identity to supported public service endpoints and service firewall rules; they do not assign a private service IP. A private endpoint does not automatically disable public service access or grant data permissions. Approval state, target resource/subresource, DNS zone group, public access setting, NSG/UDR policies and identity are separate. Azure private endpoint network policies can be configured to support NSG/route behavior; verify effective routes rather than assume broad UDRs intercept endpoint traffic (V-REF R05/R06).

```mermaid
sequenceDiagram
  participant A as ACA workload
  participant D as Environment resolver
  participant Z as Linked private DNS zone
  participant P as Private endpoint
  participant V as Service resource
  A->>D: Query original service FQDN
  D->>Z: Resolve private alias
  Z-->>D: Private A record
  D-->>A: Private IP
  A->>P: TCP TLS using original hostname
  P->>V: Private Link transport
  A->>V: Authorized data request through private path
  V-->>A: Response or authorization denial
```

Use original service FQDN so TLS/SNI and service routing match. Do not replace with IP or `TrustServerCertificate=true`. Private DNS zone names and required records vary by service, region and cloud; obtain exact names from official tables R07. DNS Private Resolver inbound endpoints serve queries from connected networks; outbound endpoints with forwarding rulesets send selected suffixes to on-prem/other DNS (V-REF R08). Each endpoint uses a dedicated delegated subnet. Forward public service suffixes as documented, not just `privatelink` blindly; resolve CNAME chains in the correct context. Link zones only to approved resolver/VNets. Keep prod/nonprod DNS views separated where same namespace contains distinct endpoints. Avoid conflicting zone groups overwriting records; assign DNS ownership. Avoid loops such as Azure forwarding to on-prem which forwards same suffix back. Do not enable fallback to public resolution for restricted service names without approved policy and negative test.

### 2.7 Hybrid connectivity and regional recovery

ExpressRoute provides private connectivity through provider circuits; it is not automatically encrypted end-to-end. Use TLS or approved encryption even on private circuits. Site-to-site VPN uses IPsec tunnels over internet; point-to-site connects approved individual clients with supported authentication. Active-active VPN gateways/circuits improve redundancy when customer edges and provider paths are independent; measure BGP convergence, route preference, tunnel throughput and failover. ExpressRoute gateway, circuit, provider, peering location and on-prem router are distinct failure domains. Use redundant devices, paths and power, and test shared dependencies. VPN backup needs capacity and policy parity; do not assume failover is transparent. Overlapping on-prem CIDRs require renumbering or explicitly supported translation design; avoid accidental routes to wrong tenant. For DR, deploy independent connectivity/DNS, validate private endpoints and target permissions before traffic switch. Fence old SQL writer using database authority; DNS/route switching alone cannot prevent dual writers. Replication paths must be narrowly approved and monitored, with no generic cross-region admin trust.

### 2.8 Container networking and private services

ACA workload profile environments support selected VNet integration, UDR and explicit egress options; ordinary minimum /27 applies to relevant profile, while flexible profiles have different minimums (V-REF R09/R10). Reserve /24 here for profile and revision growth, verify exact overhead and scale behavior. Internal environment and app-level ingress settings are different; app external ingress within an internal environment is not equivalent to public internet exposure. Verify FQDN, DNS and private endpoint support for chosen environment. ACA revision traffic splitting is not a replacement for network segmentation. AKS CNI Overlay allocates VNet IPs to nodes and pod IPs from a separate CIDR (V-REF R11/R12). External traffic from pods generally uses node addressing/SNAT; verify observed identity and source. Flat models use VNet-addressable pods with different allocation rules and integration trade-offs. Kubernetes Service ClusterIP is internal virtual service address; LoadBalancer provisions supported L4 frontend; NodePort exposes node ports subject to network controls. Ingress controllers/Gateway API implement L7 routing via chosen controller; API objects alone do not enforce traffic. NetworkPolicy requires compatible enforcement engine; default deny both ingress/egress and explicitly allow DNS, required destinations and service ports. Standard policies select pods/namespaces/IP blocks, not arbitrary FQDNs; implementation-specific extensions need verification. Host networking, node traffic and provider control planes need separate protection.

| Dependency | Private network contract | Identity/authorization contract | Operational verification |
|---|---|---|---|
| SQL MI | Dedicated delegated subnet, native VNet endpoint or supported private endpoint | Entra SQL principal, procedure-only financial writes | DNS, connection mode/ports, TLS, denied DML, restore |
| SQL Server VM | Private NIC, controlled SQL port, guest firewall | SQL/Entra supported configuration, least privilege | Guest patch and HA, listener and certificate |
| Azure Managed Redis | Supported private endpoint and DNS | Entra auth where supported; scoped cache access | TLS, token renewal, denied public path, outage fallback |
| Service Bus | Supported private endpoint tier and DNS | Data Sender/Receiver per queue/topic scope | AMQP TLS or WebSockets, token, outbox replay |
| Key Vault | Private endpoint, public access disabled as approved | Specific key/secret operations via RBAC | Key rotation and wrong principal denied |
| ACR | Supported private endpoint tier; registry and data endpoint DNS | Pull-only runtime, separate publishing principal | Digest pull, no anonymous/public dependency |
| Azure Monitor | Approved ingestion/queries; AMPLS/DCE where supported | Scoped ingestion and query identities | Private DNS, collector delivery receipts and redaction |
| APIM | Chosen tier supports required ingress/backend network | Token validation and backend identity | Backend TLS, negative issuer/audience cases |

SQL MI has service-aided subnet configuration and network intent policy (V-REF R13); do not remove mandatory routes or NSG rules. Private endpoint connections require service hostname, not arbitrary IP (R14). MI connection modes may require additional ports; check actual proxy/redirect requirements. Service Bus AMQP typically 5671 for TLS or 443 WebSockets; management and token acquisition may need 443. Exact Redis/ACR/Monitor endpoints are deployment-specific. Private endpoints cover data paths, not every ARM or Entra control-plane operation; approved agents need controlled management egress. Keep workload identities distinct from IaC identities.

## 03 — Capability comparison matrices

| Choice | Advantages | Costs and constraints | Banking default |
|---|---|---|---|
| Hub-spoke | Explicit central policy, understandable small topology | Peering/UDR/DNS operational burden | Initial regional cell |
| Virtual WAN | Managed multi-site transit | Hub fees, routing domain complexity | When branch/region count justifies |
| Flat VNet | Simple provisioning | Excessive blast radius and trust coupling | Reject for prod/nonprod |
| NVA | Custom functions and policy | Guest HA, upgrades, licensing | Only required feature gap |
| Azure Firewall | Managed centralized inspection | Fixed + variable processing, rule constraints | Approved egress/transit |
| NSG | Fine-grained L3/L4 at workload | No HTTP semantics or broad identity awareness | Complement firewall |
| NAT Gateway | Scalable explicit SNAT | No filtering, IP/processing charges | Supported egress design only |

| Ingress | Layer | Geographic scope | Decision |
|---|---|---|---|
| Load Balancer | L4 | Regional normally | Internal TCP/UDP workloads |
| Application Gateway | L7 | Regional | Regional web ingress and WAF |
| Front Door | L7 | Global | Global edge if approved origin and residency |
| Traffic Manager | DNS | Global | DNS failover/steering where suitable |
| APIM | API gateway | Tier-specific | Govern API contracts behind approved ingress |

| Connectivity | Private IP at consumer | Target authorization | Use |
|---|---|---|---|
| Private endpoint | Yes | Required | Preferred private PaaS access |
| Service endpoint | No | Required | Conditional alternative where approved |
| Public endpoint + firewall | No | Required | Exception only for data services |
| VNet peering | VNet addresses | Required | Explicit private VNet paths |
| ExpressRoute | Private routes | Required | Enterprise hybrid with capacity evidence |
| VPN | Private routes over encrypted tunnel | Required | Sandbox/hybrid backup or approved primary |

| Pod networking | Address pressure | Reachability | Trade-off |
|---|---|---|---|
| CNI Overlay | Node subnet only for nodes; separate pod blocks | Pod IPs not normally directly routed from VNet | Efficient IPAM; verify SNAT and controller support |
| CNI Pod Subnet | Separate VNet pod subnet | Flat VNet integration | Larger routable address demand |
| CNI Node Subnet | Nodes and pods share subnet | Flat | Legacy-style pressure; avoid new default without reason |
| ACA managed networking | Service-managed internals | Environment/profile specific | Reduced cluster ownership, less network customization |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Workload connectivity requirement] --> B{Public customer access needed}
  B -->|Yes| C[Approved WAF and API ingress]
  B -->|No| D[Internal frontend only]
  C --> E{Private backend supported by tier}
  D --> E
  E -->|No| F[Choose compatible tier or redesign]
  E -->|Yes| G[Private backend with TLS and identity]
  G --> H{Data service Private Link supported}
  H -->|Yes| I[Private endpoint and correct DNS]
  H -->|No| J[Document exception or alternate service]
  I --> K[Disable unintended public access and test]
  J --> K
```

Select topology using mandatory constraints first: approved residency; no unintended prod/nonprod path; single writer; private data connectivity; authorized management; service compatibility; independent verification. Only then score cost, complexity, capacity, latency and portability. Illustrative scoring weights isolation .30, operations .25, scale .15, cost .15, compatibility .15. Hub-spoke scores 5,4,4,4,5 => 4.45; Virtual WAN 5,3,5,3,4 => 4.05; flat topology fails mandatory isolation regardless of numeric score. Scores are workshop assumptions. Revisit when branch count, global routing, staffing or regulatory restrictions change.

| Decision question | Required evidence | Rejection condition |
|---|---|---|
| Can selected ingress reach backend privately? | SKU-specific documentation and probe | Public bypass remains |
| Can DNS resolve distinct environments? | Probe from each source with expected IP | Wrong environment or public fallback |
| Can firewall scale? | Measured throughput/connection rates and failover | Saturation or uncontrolled egress |
| Is AKS necessary? | Workload requirement and comparison with ACA | Operational burden without benefit |
| Is hybrid connectivity necessary? | Approved dependency and traffic model | Unneeded broad routing trust |
| Can DR restore safe writes? | Fencing and reconciliation test | Old writer still active |

## 05 — Practical implementation examples

### 5.1 Repository and deployment boundaries

```text
infra/
  bicep/modules/network/{vnet,nsg,route-table,peering,firewall,dns,private-endpoint}/
  bicep/roots/{connectivity,application,dr}/
  bicep/parameters/{dev,test,uat,stage,prod,dr}/
  terraform-alternative/network-sandbox/
  policy/{azure,rego}/
  tests/{ipam,route,connectivity,dns,tls,identity}/
  evidence/schemas/network-probe.json
src/Banking.Api/             # C# 14 / .NET 10, inherited application
src/Banking.Workers/         # outbox, settlement simulator
src/Banking.Reconciliation/ # independent financial evidence
.github/workflows/network-preview.yml
pipelines/network-alternative.yml
```

This tree is proposed, not a delivered executable repository. Bicep owns production-intent modules; Terraform owns separate sandbox resources only. Platform connectivity deployer owns hubs, routing, firewall and DNS. Application deployer owns approved spokes and workload endpoints; cross-scope peering, role assignments and DNS changes are separately approved. Use GitHub Actions OIDC primary or Azure DevOps federated service connection alternative, environment-bound credentials, isolated trusted agents for private probes, version-pinned tools and digest-bound approval. PRs from untrusted forks must not run with network access to production or privileged tokens.

### 5.2 IPAM preflight: executable Python standard-library example

```python
from ipaddress import ip_network
from itertools import combinations

parent = ip_network('10.40.4.0/22')
subnets = {
    'aca': '10.40.4.0/24', 'aks': '10.40.5.0/24',
    'sqlmi': '10.40.6.0/25', 'pe': '10.40.6.128/26',
    'apim': '10.40.6.192/26', 'appgw': '10.40.7.0/24',
}
nets = {k: ip_network(v, strict=True) for k, v in subnets.items()}
for name, net in nets.items():
    assert net.subnet_of(parent), name
    print(name, str(net), net.num_addresses - 5)
for (a, x), (b, y) in combinations(nets.items(), 2):
    assert not x.overlaps(y), (a, b)
```

Extend to global registry, all regions, pod/service blocks and partners. The example validates only listed ranges, not organizational allocations or Azure service requirements. A manifest should carry owner, purpose, region, service profile, expected peak IPs, reserve and approved exceptions. Reject invalid prefixes before cloud API calls.

### 5.3 Minimal Bicep isolated VNet/NSG laboratory

Save as `network.bicep` in a dedicated sandbox resource group. It creates no VM, public IP, firewall, managed database or internet-facing workload. API version is illustrative and requires Bicep/ARM validation. The NSG intentionally denies inbound/outbound data flows by default after a narrow peer rule; do not reuse it on delegated service subnets requiring provider flows. Here the allowed peer is within the same lab VNet; never attach to production. No assumption that a route or NSG proves isolation without probe hosts.

```bicep
@description('Dedicated authorized sandbox only')
param location string = resourceGroup().location
param name string = 'netlab-bicep'
param prefix string = '10.90.0.0/24'
param clientPrefix string = '10.90.0.0/26'
param serverPrefix string = '10.90.0.64/26'
resource nsg 'Microsoft.Network/networkSecurityGroups@2024-05-01' = {
  name: '${name}-server-nsg'
  location: location
  properties: {
    securityRules: [
      {
        name: 'allow-lab-client-https'
        properties: {
          priority: 100
          direction: 'Inbound'
          access: 'Allow'
          protocol: 'Tcp'
          sourcePortRange: '*'
          destinationPortRange: '443'
          sourceAddressPrefix: clientPrefix
          destinationAddressPrefix: serverPrefix
        }
      }
      {
        name: 'deny-other-inbound'
        properties: {
          priority: 200
          direction: 'Inbound'
          access: 'Deny'
          protocol: '*'
          sourcePortRange: '*'
          destinationPortRange: '*'
          sourceAddressPrefix: '*'
          destinationAddressPrefix: '*'
        }
      }
      {
        name: 'deny-server-initiated-outbound'
        properties: {
          priority: 200
          direction: 'Outbound'
          access: 'Deny'
          protocol: '*'
          sourcePortRange: '*'
          destinationPortRange: '*'
          sourceAddressPrefix: '*'
          destinationAddressPrefix: '*'
        }
      }
    ]
  }
}
resource vnet 'Microsoft.Network/virtualNetworks@2024-05-01' = {
  name: name
  location: location
  properties: {
    addressSpace: { addressPrefixes: [prefix] }
    subnets: [
      { name: 'client', properties: { addressPrefix: clientPrefix } }
      {
        name: 'server'
        properties: {
          addressPrefix: serverPrefix
          networkSecurityGroup: { id: nsg.id }
        }
      }
    ]
  }
}
output vnetId string = vnet.id
output serverSubnetId string = '${vnet.id}/subnets/server'
```

NSG stateful response traffic is allowed for permitted inbound connections. Client subnet still needs its own egress governance in a complete design. The minimal fixture does not block platform-specific paths or establish a workload. Add probe VMs only under a separate reviewed plan; configure private management, guest firewall, internal HTTPS test service, identity and required platform/bootstrap flows. An outbound deny on server can prevent updates, monitoring, DNS and agent access; use a prebuilt synthetic fixture with approved exceptions rather than weakening rules indiscriminately.

```bash
# Prerequisites: approved dedicated empty sandbox RG, scoped principal, CLI/Bicep.
set -euo pipefail
: "${LAB_SUBSCRIPTION:?approved sandbox subscription required}"
: "${LAB_RG:?dedicated empty lab resource group required}"
test "$(az account show --query id -o tsv)" = "$LAB_SUBSCRIPTION"
az group show -n "$LAB_RG" --subscription "$LAB_SUBSCRIPTION" -o json
az bicep build --file network.bicep
az deployment group validate -g "$LAB_RG" --template-file network.bicep
az deployment group what-if -g "$LAB_RG" --template-file network.bicep
# STOP: inspect scope, changes, IPAM and cost; independent approval before create.
# az deployment group create -g "$LAB_RG" --template-file network.bicep --name netlab-reviewed
# az network vnet show -g "$LAB_RG" -n netlab-bicep
# az network nsg show -g "$LAB_RG" -n netlab-bicep-server-nsg
```

Use approved artifact from same commit; rerun preview if stale. Cleanup through separately reviewed deletion of lab-owned VNet and NSG after removing dependent test resources; never delete shared RG or platform resources. Check inventory and billing afterward. Deployment commands commented intentionally; no cloud actions performed here.

### 5.4 Reusable private endpoint module (illustrative, not universal)

```bicep
param location string = resourceGroup().location
param name string
param subnetId string
param targetResourceId string
param groupId string
param privateDnsZoneId string
resource endpoint 'Microsoft.Network/privateEndpoints@2024-05-01' = {
  name: name
  location: location
  properties: {
    subnet: { id: subnetId }
    privateLinkServiceConnections: [
      {
        name: '${name}-connection'
        properties: {
          privateLinkServiceId: targetResourceId
          groupIds: [groupId]
        }
      }
    ]
  }
}
resource dnsGroup 'Microsoft.Network/privateEndpoints/privateDnsZoneGroups@2024-05-01' = {
  parent: endpoint
  name: 'default'
  properties: {
    privateDnsZoneConfigs: [
      {
        name: 'service-zone'
        properties: { privateDnsZoneId: privateDnsZoneId }
      }
    ]
  }
}
output endpointId string = endpoint.id
```

Some services require multiple subresources/zones/records; extend contract after verification. Target resource public access setting, approval, DNS links and data-plane RBAC are intentionally outside this generic module. Ensure DNS owner authorizes zone-group writes; no broad role to application deployer. Treat private endpoint creation and public disable as staged migration: verify private access before disabling existing approved path, then prove public path denied. Never temporarily expose production to validate a lab.

### 5.5 Route table module contract

```bicep
param location string = resourceGroup().location
param name string
param firewallPrivateIp string
param disableBgpPropagation bool = false
resource routes 'Microsoft.Network/routeTables@2024-05-01' = {
  name: name
  location: location
  properties: {
    disableBgpRoutePropagation: disableBgpPropagation
    routes: [
      {
        name: 'approved-default-egress'
        properties: {
          addressPrefix: '0.0.0.0/0'
          nextHopType: 'VirtualAppliance'
          nextHopIpAddress: firewallPrivateIp
        }
      }
    ]
  }
}
output routeTableId string = routes.id
```

Do not associate this example with GatewaySubnet, firewall management, SQL MI or ACA without checking service constraints. Default route does not catch more specific routes. Platform root owns associations, approved prefix lists and symmetry. Add explicit specific routes only after computing effective routes and reviewing provider-managed paths. Do not configure a nonexistent firewall IP in a live subnet.

### 5.6 Independently owned Terraform alternative

Use separate unpeered sandbox RG/subscription, approved remote Azure Storage backend and identity per ADR-CLOUD-003; state and saved plans may contain sensitive data. Provider range below is illustrative, resolve and commit lock file; no shared state with Bicep.

```hcl
terraform {
  required_version = ">= 1.6, < 2.0"
  required_providers {
    azurerm = {
      source  = "hashicorp/azurerm"
      version = "~> 4.0"
    }
  }
  backend "azurerm" {}
}
variable "subscription_id" { type = string }
variable "resource_group_name" { type = string }
variable "location" { type = string }
provider "azurerm" {
  features {}
  subscription_id = var.subscription_id
}
resource "azurerm_virtual_network" "lab" {
  name                = "netlab-tf"
  location            = var.location
  resource_group_name = var.resource_group_name
  address_space       = ["10.91.0.0/24"]
}
resource "azurerm_subnet" "server" {
  name                 = "server"
  resource_group_name  = var.resource_group_name
  virtual_network_name = azurerm_virtual_network.lab.name
  address_prefixes     = ["10.91.0.0/26"]
}
resource "azurerm_network_security_group" "server" {
  name                = "netlab-tf-server"
  location            = var.location
  resource_group_name = var.resource_group_name
  security_rule {
    name                       = "deny-inbound"
    priority                   = 200
    direction                  = "Inbound"
    access                     = "Deny"
    protocol                   = "*"
    source_port_range          = "*"
    destination_port_range     = "*"
    source_address_prefix      = "*"
    destination_address_prefix = "*"
  }
  security_rule {
    name                       = "deny-outbound"
    priority                   = 200
    direction                  = "Outbound"
    access                     = "Deny"
    protocol                   = "*"
    source_port_range          = "*"
    destination_port_range     = "*"
    source_address_prefix      = "*"
    destination_address_prefix = "*"
  }
}
resource "azurerm_subnet_network_security_group_association" "server" {
  subnet_id                 = azurerm_subnet.server.id
  network_security_group_id = azurerm_network_security_group.server.id
}
```

```bash
# Preconfigured private backend; use federated identity or approved CLI session.
terraform init -backend-config=approved-sandbox.backend.hcl
terraform fmt -check
terraform validate
terraform plan -var-file=approved-sandbox.tfvars -out=review.tfplan
# Inspect restricted saved plan; independent scope/risk approval and freshness check.
# terraform apply review.tfplan
# terraform plan -detailed-exitcode -var-file=approved-sandbox.tfvars
# terraform plan -destroy -var-file=approved-sandbox.tfvars -out=retire.tfplan
# terraform apply retire.tfplan  # separate destruction approval required
```

Backend configuration and state storage bootstrap are inherited from Guide 03, not supplied here. Verify exact identity and target before plan/apply. Provider registration may require separate platform permissions. Do not transfer production resource ownership into this state. Fixture creates no test host; attach a separately approved fixture if needed. No apply or destroy performed.

### 5.7 C# 14 / .NET 10 connectivity diagnostic fixture

Use an ASP.NET Core service with a fixed allowlist of approved dependency hosts in configuration, not user-controlled URL probing (SSRF risk). Keep network diagnostics internal and authenticated. DNS, TCP and TLS must be tested independently; application data authorization requires a real SDK operation with scoped identity. The following console excerpt uses standard .NET APIs; build/test in lab before use. It does not print tokens or customer information.

```csharp
using System.Diagnostics;
using System.Net;
using System.Net.Security;
using System.Net.Sockets;
using System.Security.Authentication;

// Compile-time synthetic allowlist; replace only through reviewed configuration.
var host = "probe.bank-lab.internal";
const int port = 443;
using var deadline = new CancellationTokenSource(TimeSpan.FromSeconds(8));
var ct = deadline.Token;
var sw = Stopwatch.StartNew();
var addresses = await Dns.GetHostAddressesAsync(host, ct);
Console.WriteLine($"dns_ms={sw.Elapsed.TotalMilliseconds:F1} count={addresses.Length}");
// Verify each resolved address against the IPAM manifest before attempting connection.
// A real fixture should test every approved address; never probe unexpected addresses.
var approved = IPAddress.Parse("10.90.0.70");
if (!addresses.Contains(approved) || addresses.Any(a => !a.Equals(approved)))
    throw new InvalidOperationException("Unexpected DNS answer");
using var tcp = new TcpClient(approved.AddressFamily);
sw.Restart();
await tcp.ConnectAsync(approved, port, ct);
Console.WriteLine($"tcp_ms={sw.Elapsed.TotalMilliseconds:F1}");
using var tls = new SslStream(tcp.GetStream(), leaveInnerStreamOpen: false);
sw.Restart();
await tls.AuthenticateAsClientAsync(new SslClientAuthenticationOptions
{
    TargetHost = host,
    EnabledSslProtocols = SslProtocols.None // use OS policy, no validation bypass
}, ct);
Console.WriteLine($"tls_ms={sw.Elapsed.TotalMilliseconds:F1} protocol={tls.SslProtocol}");
```

For HTTP use `IHttpClientFactory` or a long-lived `SocketsHttpHandler`; set bounded connection lifetime based on DNS/failover objectives, bounded MaxConnectionsPerServer, connect timeout and end-to-end cancellation. Avoid retrying non-idempotent payment POSTs without durable idempotency and ambiguous commit reconciliation. EF Core SQL connection pooling is separate from HTTP pooling; use encrypted SQL connection string with `TrustServerCertificate=False`, supported Entra authentication, and scoped database permissions. Reuse Azure SDK clients (Key Vault, Service Bus) and Redis multiplexers rather than creating per request. Add OpenTelemetry `ActivitySource` for dependency probe duration and outcome, without token, full connection string, customer IDs or unbounded labels. Do not implement a generic public TCP probe endpoint.

```csharp
// ASP.NET Core service registration excerpt; not a complete app.
builder.Services.AddHttpClient("settlement-simulator", c =>
{
    c.BaseAddress = new Uri("https://settlement.bank-lab.internal/");
    c.Timeout = TimeSpan.FromSeconds(5);
}).ConfigurePrimaryHttpMessageHandler(() => new SocketsHttpHandler
{
    ConnectTimeout = TimeSpan.FromSeconds(2),
    PooledConnectionLifetime = TimeSpan.FromMinutes(3),
    MaxConnectionsPerServer = 32,
    AllowAutoRedirect = false
});
```

The actual handler limits, timeouts and lifetime are proposed; measure rather than assume. Configure workload identity through approved SDK credential flow; never log access tokens. Validate 401/403 or SDK-specific authorization errors separately from network failures.

### 5.8 Kubernetes network policy example

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: default-deny
  namespace: bank-lab
spec:
  podSelector: {}
  policyTypes: [Ingress, Egress]
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: worker-approved-egress
  namespace: bank-lab
spec:
  podSelector:
    matchLabels:
      app: settlement-worker
  policyTypes: [Egress]
  egress:
    - to:
        - namespaceSelector:
            matchLabels:
              kubernetes.io/metadata.name: kube-system
          podSelector:
            matchLabels:
              k8s-app: kube-dns
      ports:
        - { protocol: UDP, port: 53 }
        - { protocol: TCP, port: 53 }
    - to:
        - ipBlock:
            cidr: 10.90.0.70/32
      ports:
        - { protocol: TCP, port: 443 }
```

Policy is additive; a second broad allow can negate intended restrictions. DNS pod labels, IP translation order and enforcement differ by implementation; verify actual cluster. The sample permits only synthetic endpoint plus DNS; not sufficient for real Entra, broker or SQL connectivity. Add narrowly reviewed identity/token, health and service dependencies, or approved egress proxy. No public LoadBalancer in worker namespace; admission policy separately rejects unapproved exposure. NetworkPolicy is not identity authorization.

### 5.9 Diagnostic commands and evidence

Run only from approved synthetic hosts/containers and against owned lab destinations. Never dump full customer traffic. Protect logs and packet captures with retention and access controls. Examples assume Linux tools installed, Azure CLI with scoped read permissions, and preconfigured resources.

```bash
# Resolve from the actual workload network, not a laptop on another resolver.
dig +noall +answer probe.bank-lab.internal A
dig +noall +answer probe.bank-lab.internal AAAA
getent ahosts probe.bank-lab.internal
# Check only the approved target port; timeout != definitive proof of policy.
nc -vz -w 3 probe.bank-lab.internal 443
openssl s_client -connect probe.bank-lab.internal:443 \
  -servername probe.bank-lab.internal -verify_hostname probe.bank-lab.internal \
  -verify_return_error </dev/null
curl --fail --show-error --silent --max-time 5 \
  -o /dev/null -w 'dns=%{time_namelookup} connect=%{time_connect} tls=%{time_appconnect} total=%{time_total}\n' \
  https://probe.bank-lab.internal/health/ready
# VM NIC effective routes and NSGs; not universal for managed PaaS.
az network nic show-effective-route-table -g "$LAB_RG" -n "$LAB_NIC"
az network nic list-effective-nsg -g "$LAB_RG" -n "$LAB_NIC"
```

Use Azure Network Watcher next hop/IP flow verify/connection troubleshoot for supported VM/NIC scenarios; supported source and protocol vary. For PaaS use actual workload probes, service diagnostics, firewall logs and DNS evidence. IP flow verify answers NSG/security admin rule evaluation, not complete end-to-end connectivity. For negative tests first establish positive control with same destination listener and authorized source; then repeat denied case and capture enforcement evidence. No broad scanning. Packet capture only approved short synthetic traffic, header-only where sufficient; encrypt and restrict access. Example local header summary `tcpdump -i eth0 -nn -s 96 -c 20 'host 10.90.0.70 and tcp port 443'` requires approval and may still expose metadata/payload; prefer flow logs if adequate.

### 5.10 Integrated laboratories

All labs are proposed procedures, not executed results. Use separate synthetic environments and scoped identities; confirm cost and cleanup before creation. Record artifact digest, source/destination, expected result, actual result, evidence URI, timestamp and independent reviewer. Abort on unexpected public exposure, production route, unauthorized access, unexpected spend or financial invariant failure.

| ID | Laboratory and procedure | Expected evidence / cleanup |
|---|---|---|
| L01 | Compute binary /26 and validate with `ipaddress`; include invalid octet and overlapping prefix fixtures | Correct range; invalid fixture rejected; no cloud spend |
| L02 | Draw packet encapsulation; observe synthetic TCP handshake using approved short capture | SYN/SYN-ACK/ACK and close; redact/delete capture per policy |
| L03 | Compare DNS A/AAAA/CNAME, negative cache and TTL using owned test zone | Answers/TTL and resolver identity; remove lab records |
| L04 | Deploy minimal Bicep VNet/NSG after preview and approval | Resource inventory and repeat preview; retire lab resources |
| L05 | Terraform alternative in isolated state and scope | Saved plan, state ownership, reviewed destroy; preserve state evidence |
| L06 | Create approved client/server fixtures and HTTPS listener | Positive 443 connection and valid cert; remove fixtures |
| L07 | Deny other inbound ports and unrelated source with positive control | Firewall/NSG denial correlated to failed probe |
| L08 | Simulate cross-environment source with isolated lab spokes | Required denial even when target listener healthy; no real prod |
| L09 | Verify longest prefix route selection using effective routes | Selected next hop matches manifest; restore previous routes |
| L10 | Test peering nontransitivity using three lab VNets and no forwarding | A-B/B-C permitted as intended, A-C denied; delete peers |
| L11 | Introduce approved firewall path and verify symmetry | Both directions and stateful logs; remove temporary routes |
| L12 | Compare NAT egress source with approved external synthetic endpoint | Observed source and connection metrics; no public inbound |
| L13 | Exercise bounded connection churn and pooling | Measured connection rate and SNAT errors; stop at limit |
| L14 | Create supported private endpoint and zone group | Approved state and private answer; delete endpoint and records |
| L15 | Disable lab public data access after private positive test | External connection denied, private remains healthy |
| L16 | Test wrong workload identity over allowed private path | Target-specific auth denial; no secret output |
| L17 | Resolver inbound/outbound conditional forwarding in lab | Correct views, no loop, NXDOMAIN behavior; remove rules |
| L18 | Test TLS wrong hostname and expired lab certificate | Validation fails, no bypass; retire test cert |
| L19 | Compare HTTP pooled and fresh connection latency | Measured p50/p95/p99 and connection counts; no invented results |
| L20 | Deploy ACA internal environment only if approved cost/profile | Private ingress and egress, revision scale IP use; destroy |
| L21 | Deploy small AKS overlay lab with supported policy engine | Node/pod CIDR evidence, default deny and narrow allow; destroy |
| L22 | Validate SQL MI subnet design statically; optional approved costly deployment | Compatibility and intent-policy review; retire only lab MI |
| L23 | Validate Service Bus, Redis, Vault and ACR paths one at a time | DNS/TLS/auth and public deny; delete disposable resources |
| L24 | Verify approved monitoring ingestion and redaction | Receipt and bounded dimensions; remove test workspace if owned |
| L25 | Exercise hybrid routing using isolated simulator or approved lab VPN | Prefix filters, failover and convergence; remove lab tunnel |
| L26 | Inject controlled DNS outage and recover | Bounded failure, no public fallback; restore resolver |
| L27 | Simulate regional route switch with standby writer fenced | No dual writer, reconciliation evidence; restore lab state |
| L28 | Exercise network drift via approved synthetic rule change | Detection, reviewed reconciliation, no unauthorized auto-fix |
| L29 | Model and measure network cost and capacity | Actual lab metering separated from forecast; reconcile bill |
| L30 | Integrated banking connectivity and deny matrix | All required paths, negative identity tests, financial invariants; retire sandbox |

## 06 — Enterprise scenarios

### 6.1 Customer payment path and transaction authority

Customer authenticates via approved CIAM, reaches WAF/APIM over HTTPS, BFF uses OIDC/token profile, API validates current tenant entitlement. API connects via private SQL endpoint with scoped workload identity. SQL transaction verifies maker/checker and idempotency, posts balanced ledger and durable outbox. Worker reads outbox and publishes Service Bus message; consumer deduplicates; independent reconciliation verifies committed journal against settlement simulator. A network retry after ambiguous commit queries durable idempotency outcome; never post a second transfer because a gateway timed out. Redis may cache read views only. A firewall denial must fail safely, not switch financial authority to Redis or another region.

```mermaid
sequenceDiagram
  participant C as Customer
  participant G as WAF APIM
  participant A as ACA API
  participant Q as SQL authority
  participant B as Service Bus
  participant R as Reconciliation
  C->>G: Authenticated request with idempotency key
  G->>A: Validated private backend request
  A->>Q: Scoped procedure with transaction local authorization
  Q->>Q: Ledger and outbox commit
  Q-->>A: Durable outcome
  A-->>C: Result through gateway
  Q-->>B: Relay publishes durable obligation
  B-->>R: Settlement outcome via worker
  R->>Q: Independent reconciliation read
```

### 6.2 Production-to-nonproduction isolation

A compromised test deployer must not be able to change production routes, link prod DNS zones or grant itself roles. A compromised test runtime must not resolve live service endpoints through test resolver as an authorized private target, nor connect using known IP, nor access through public service endpoint, nor use a production principal. Deny at routing/policy and identity layers. DNS secrecy is not security: known IP test matters. Central logging accepts limited write-only telemetry; test cannot query production data or pivot through collector. Evidence includes ARM denial, actual TCP denial, target auth denial in an explicitly allowed isolated identity-control fixture, and independent policy review.

### 6.3 DNS incident during key rotation

A private DNS zone group update removes an A record; ACA cannot resolve Key Vault. Existing tokens/keys may allow limited operations per policy, but new financial operations requiring unavailable verification fail closed. Alert on dependency error and missing audit receipt; investigate resolver view, zone links, ownership and TTL before reverting. Restore approved configuration rather than use public DNS or hardcoded endpoint IP. Revalidate certificate and key version, run idempotent synthetic requests and reconcile pending obligations. Preserve DNS and audit history.

### 6.4 SNAT saturation and retry storm

A worker creates new HTTP/AMQP client per message, increasing connection churn. Symptoms: elevated connect timeout, firewall/NAT utilization, retry volume, backlog growth; CPU may remain low. Limit connection creation, reuse SDK clients, bound worker concurrency and backoff with jitter. Distinguish local ephemeral port pressure from shared SNAT exhaustion and remote throttling. Never blindly expand public IPs without understanding destination tuple limits or security. Do not retry non-idempotent financial effects without reconciliation.

### 6.5 Regional connectivity failure

Primary hub unavailable; DR has independent hub, resolver, policy and tested service paths. Freeze new financial writes; identify last confirmed committed journal and pending obligations; fence primary writer durably; promote only approved recovery database; verify private DNS, identity and ledger consistency; enable traffic; reconcile settlement and replay outbox idempotently. Route or DNS failover before fencing can create dual writers. Test reverse failback, not only failover. Record observed RTO from business service restoration and RPO from reconciled durable state, not route convergence alone.

### 6.6 Hybrid supplier onboarding

Third-party settlement simulator requires restricted route and mutual authentication. Review supplier risk, data fields, approved geography and exit plan; assign specific prefix and service port, restrict outbound by policy, no transitive access to other banking networks. Evaluate ExpressRoute/VPN, cryptographic identity, availability and cost independently. Ensure supplier outage cannot block local ledger integrity; queue obligations durably and reconcile independent receipts. Remove route, DNS, credentials and retained data appropriately on contract termination.

## 07 — Performance, security and operations

### 7.1 Latency budget and measurement

Latency is elapsed time; bandwidth is nominal capacity; throughput is achieved delivery; goodput excludes retransmitted bytes and protocol overhead; jitter is variation in delay; packet loss is missing packets divided by sent packets over a defined window. Measure from representative workload sources, distinguishing DNS, TCP, TLS, proxy queue, backend execution and response transfer. Cold connection example (P): DNS 8 ms + TCP 18 ms + TLS 18 ms + gateway 6 ms + backend 35 ms + response transfer 5 ms = 90 ms. Warm reused connection example = 46 ms if DNS/TCP/TLS are eliminated for that request. Real timings can overlap and vary. Do not sum independent component p99 values and call it end-to-end p99; derive distributions from request-correlated traces. For cross-region traffic assume RTT 70 ms instead of 18 ms: new TCP+TLS setup adds approximately 104 ms before application processing if each costs one RTT. Test actual TLS resumption and HTTP versions.

Fiber propagation roughly 200,000 km/s implies 1,000 km one-way physical path has at least 5 ms one-way propagation or 10 ms RTT before switching, queuing and route inflation. Do not infer actual RTT from straight-line geography. At 1 Gbit/s, serialization of 1,500 bytes takes 12 microseconds; at 10 Mbit/s it takes 1.2 ms. Queueing increases near saturation; use bounded work admission and monitor p95/p99 rather than only means.

### 7.2 Bandwidth-delay product and throughput

BDP = bottleneck bandwidth in bits/s × RTT in seconds. At 1 Gbit/s and 40 ms, BDP = 40,000,000 bits = 5,000,000 bytes ≈ 4.77 MiB. To fill path, sender needs approximately 5 MB outstanding data, subject to congestion/receive windows and pacing. With effective in-flight window of 256 KiB, theoretical window-limited throughput = 262,144 × 8 / 0.04 = 52.43 Mbit/s, before loss and other limits. For 100 Mbit/s and 20 ms, BDP = 250,000 bytes. Larger buffers do not always help; bufferbloat can increase delay. Compare measured goodput, retransmissions and RTT, and test multiple connections only within authorized load budget.

Payment peak 2,000 requests/s, average request+response application payload 6 KiB: 2,000 × 6,144 × 8 = 98.304 Mbit/s. Add illustrative 30% headroom for protocol/overhead and variability: 127.795 Mbit/s. This does not include SQL traffic, replicated data, cache, telemetry or retransmission; model each direction and each shared link. For 200 Mbit/s effective link and 128 Mbit/s expected load, utilization = 64%. A failover doubling load to 256 Mbit/s exceeds capacity; require tested admission control or larger surviving path.

### 7.3 IP address capacity and scale

Azure ordinary /24 offers 251 usable IPv4 addresses. AKS Overlay example: 60 steady nodes + 12 surge + 10 failure recovery nodes (conservative simultaneous scenario) + 8 internal frontend/other allocations = 90 addresses, 35.86% of ordinary capacity. A /25 offers 123; 90/123 = 73.17%, leaves 33. Actual allocation and platform constraints must be verified. Overlay pod blocks are /24 per node in Azure CNI Overlay IPv4 design; /16 contains 256 /24 blocks, so 82 concurrent nodes consume 82/256 = 32.03% of pod blocks, even if actual pods per node are lower. Flat model example with 82 nodes × (1 node + 30 pod addresses) + 8 = 2,550 addresses, needing at least /20 if a single ordinary subnet allocation model applied (4091 usable); real CNI allocation rules may add more. Do not directly reuse this rough formula for dynamic pod-subnet allocation.

ACA capacity depends on profile, infrastructure reservations, replica/node allocation and revision overlap. Example planning envelope: 100 workload addresses + 30 revision surge + 20 growth reserve + illustrative 14 infrastructure addresses = 164 of 256, leaves 92; the 14 includes ordinary Azure reserved addresses in the documented relevant profile example, not an invariant across all profiles. Validate current selected profile and minimum sizes before deploying. SQL MI subnet sizing depends on service tier, instance count, maintenance and update requirements; ordinary address count is not sufficient proof. The /25 reservation is provisional. Reserve separate private endpoint growth: 18 endpoints × average 2 IPs = 36; /26 ordinary 59, leaves 23, but actual subresource/IP counts differ. For DNS resolver endpoints reserve dedicated subnets; validate minimums and no unrelated workload.

### 7.4 Connection and SNAT capacity

Little's Law: mean concurrent outstanding operations L = arrival rate λ × mean residence time W. At 2,000 requests/s and 0.08 s mean latency, L=160 concurrent requests. Connections are not requests: HTTP/2 can multiplex, SQL pool uses separate connections, retry/queue time changes residence. Example churn: 1,500 new connections/s × 60 s effective occupancy (connection plus assumed reuse cooldown) = 90,000 translation entries. At 80% target utilization, budget 112,500. If modeled effective capacity per public IP to this destination is 50,000, need ceil(112,500/50,000)=3 IP-equivalents. The 50,000 and 60 s are illustrative, NOT Azure limits. NAT Gateway SNAT inventory and reuse behavior depend on public IP/prefix, destination tuple, protocol and cooldown (R15/R16); firewall, load balancer, node SNAT and OS ephemeral ports differ. Verify actual service limits, same-destination restrictions and metrics before capacity decisions. Pooling reducing churn by 90% yields 150/s ×60=9,000 estimated entries; preferred before expanding egress. Long-lived sessions and idle timeouts need separate budgets. Monitor failed connections, NAT allocation errors, connection count, port usage, destination concentration and pool wait. A larger NAT pool cannot fix local ephemeral port exhaustion or provider quotas.

### 7.5 Availability and disaster recovery

For an illustrative independent serial path with ingress 99.99%, network 99.95%, DNS 99.99% and backend 99.9%, composite = .9999 × .9995 × .9999 × .999 = 0.9983008099 ≈ 99.8301%; equivalent 30-day downtime ≈ 73.41 min. Actual contractual SLAs have definitions and conditions, and service failures correlate. Two independent 99% links in parallel with perfect switching yield 1-(.01)^2=99.99%; common 99.9% gateway reduces result to 99.89001%. Redundant paths cannot overcome shared identity, DNS, provider, operator, or power dependencies. Model common-mode risk separately. Proposed synthetic target: RTO ≤30 min for business recovery, RPO ≤5 min subject to financial reconciliation; no loss or duplication of accepted financial effects without explicit reconciliation and business action. RTO includes detection 3 + decision 4 + fence 4 + restore/promote 10 + routing/DNS 3 + validation/reconciliation 6 = 30 min illustrative. Validate actual timestamps. Never claim route switch alone meets RPO.

### 7.6 Network cost engineering (illustrative SGD, not quotes)

| Component | Assumption | Monthly SGD |
|---|---|---:|
| Production firewall base | 1,000/month | 1000 |
| Nonprod firewall base | 600/month | 600 |
| DR connectivity reserve | 500/month | 500 |
| Firewall processing | 2,000 GB × .05 | 100 |
| Private endpoints | 20 × 12/month | 240 |
| Private endpoint data | 1,500 GB × .02 | 30 |
| Peering data | 3,000 billed GB × .02 | 60 |
| Internet egress | 800 GB × .12 | 96 |
| DNS resolver and queries | 220/month | 220 |
| Hybrid gateway/circuit allocation | 650/month | 650 |
| Ingress/WAF/APIM allocation | 850/month | 850 |
| Flow logs and analytics | 300 GB × .70 | 210 |
| **Total** | | **4556** |

At 3 million reconciled transactions/month, network allocation = 4556/3,000,000 = SGD .0015187 per reconciled transaction. Fixed costs dominate at low utilization; at 1.5 million, same assumed cost gives .0030373 per transaction. Actual bills vary by region, SKU, direction, tiers, data processing, public IP, zone/region charges, taxes, currency, commitments, log retention and circuit provider. Do not double-count peering and data transfer incorrectly; define billed GB per meter and reconcile exports. Cost controls include right-sized shared hubs, approved sampling/retention, private endpoint consolidation only when isolation permits, minimizing needless cross-region chatter, and lab teardown. Never optimize cost by removing required isolation or audit. Budgets alert; they are not hard spend caps.

### 7.7 Observability and troubleshooting workflow

VNet flow logs are preferred for new designs; NSG flow logs retire 30 September 2027 (V-REF R17/R18). Flow logs describe observed traffic metadata and decisions within documented coverage; they are not full packet captures, do not prove application authorization, and may have gaps/lag. Network Watcher Connection Monitor provides supported reachability/latency monitoring; effective routes, next hop and IP flow verify support relevant resources; inspect limitations. Azure Monitor metrics and diagnostic logs for Firewall, NAT Gateway, VPN/ER, Application Gateway, APIM and private services complement OTel traces. Separate protected financial audit from network diagnostics. Correlate request ID, trace ID, environment, service, region, dependency and result; avoid customer data and high-cardinality labels. Alert on DNS error rate, TCP connect timeout, TLS validation failure, connection churn, firewall denies, dropped packets, route changes, unhealthy backend, VPN/BGP state and missing telemetry receipts.

| Symptom | First evidence | Distinguish | Safe remediation |
|---|---|---|---|
| NXDOMAIN | Actual resolver query/zone links | Missing record vs wrong view | Restore approved zone configuration |
| Public IP answer | CNAME chain and expected IPAM | Wrong DNS link/fallback | Correct private DNS; keep public deny |
| TCP timeout | Effective route/NSG/firewall/positive control | Route vs policy vs listener | Correct reviewed path, no broad allow |
| TCP reset | Listener/proxy and packet summary | Application reject vs middlebox | Repair service/configuration |
| TLS mismatch | SNI/hostname/trust chain | Wrong endpoint vs expired cert | Correct DNS/certificate, no bypass |
| HTTP 401/403 | Target auth log | Token/role vs network | Correct scoped identity, no privilege inflation |
| SQL timeout | Pool, server waits, connection mode | Network vs DB saturation | Bound concurrency, inspect DB evidence |
| Sudden retry spike | NAT/Firewall metrics, traces | SNAT vs remote throttling | Reuse clients, reduce churn, bounded retries |
| Large requests stall | MTU/RTT/retransmit evidence | Path MTU vs timeout | Correct supported tunnel/MSS policy |
| One-way traffic | Both effective routes | Stateful asymmetry | Align reviewed forward/return path |

```mermaid
flowchart TD
  S[Dependency failure] --> D{Expected DNS answer}
  D -->|No| Z[Resolver and private zone evidence]
  D -->|Yes| R{Expected route and TCP connect}
  R -->|No| F[Effective routes NSG firewall listener]
  R -->|Yes| T{Valid TLS}
  T -->|No| C[Certificate SNI trust and time]
  T -->|Yes| A{Authorized data operation}
  A -->|No| I[Identity and application entitlement]
  A -->|Yes| P[Measure app latency and financial result]
```

### 7.8 Security and regulatory operations

Maintain allowed-path inventory, risk register, policy-as-code, change approval, independent review and incident runbooks. MAS TRM/outsourcing and PDPA applicability require institution-specific legal/compliance assessment; architecture does not prove compliance. Evaluate customer data residency including DNS logs, firewall inspection, monitoring, packet capture, backup and supplier support access. Use time-bound exceptions with compensating controls and independent approval, no waiver of mandatory legal/financial invariants. Privileged access via PIM and approved private management path, no standing broad access. Secure workload identity token acquisition and platform egress without exposing metadata or credentials. For emergency changes record incident ID, minimal scope, expiry, tested rollback and follow-up IaC reconciliation; do not let automatic drift remediation undo legitimate containment. Fault injection only in authorized lab with blast radius, stopping conditions and financial safety; restore controls before closeout.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure mode | Better pattern |
|---|---|---|
| Flat network across environments | Shared compromise and route trust | Separate routing domains and explicit denies |
| Subscription separation as only control | Inherited roles/peering still connect | Verify identity, route, policy and target authorization |
| Private endpoint without DNS | Wrong IP, TLS failures or public fallback | Correct zone group and actual-source probes |
| Private endpoint with public endpoint left open | Bypass | Independently disable and verify public denial |
| DNS secrecy as firewall | Known IP bypass | Explicit route/policy and target auth |
| Default route assumes all inspection | More-specific routes bypass | Effective route and packet-path verification |
| Peering assumes transit | Unreachable or misrouted traffic | Explicit supported transit topology |
| One direction tested | Asymmetric stateful drop | Test both paths and reply traffic |
| NSG default VNet allow assumed safe | Lateral movement | Narrow allow and explicit deny as compatible |
| Firewall replaces app authorization | Authorized network actor abuses resources | Transaction-local entitlement and maker-checker |
| NAT as security control | No policy enforcement | Firewall/NSG and scoped identity |
| Per-request client creation | SNAT/ephemeral exhaustion | Pooled connections and bounded concurrency |
| Retry every timeout | Duplicate financial posting | Durable idempotency and reconciliation |
| Disable TLS validation | Impersonation | Correct certificates/DNS and trust |
| Hardcode private service IP | Breaks failover and TLS | Original service FQDN and approved resolver |
| Flat shared private DNS | Wrong environment records | Explicit DNS views and ownership |
| Overlap IPAM with on-prem/pods | Ambiguous routes | Global allocation and preflight |
| AKS for all services | Operational burden | ACA first when compatible |
| Broad NetworkPolicy allow | Default-deny undermined | Narrow additive policies and negative tests |
| Blindly edit SQL MI required routes | Managed service failure | Respect network intent policy |
| Public management ports | Unnecessary attack surface | Private jump path and PIM |
| Multi-region active-active ledger | Dual writers | Durable fencing and reconciliation |
| Count green dashboards as evidence | Unknown actual enforcement | Independent source-bound probes |
| Deploy full expensive network for syntax | Uncontrolled cost | Minimal labs with cleanup and spend approval |
| Both IaC tools manage same object | Drift and ownership conflicts | Separate scope and state |

## 09 — Testing and validation

### 9.1 Evidence schema and acceptance method

```json
{
  "testId": "TS-008",
  "artifactDigest": "REPLACE_WITH_VERIFIED_DIGEST",
  "environment": "authorized-synthetic-lab",
  "sourcePrincipalId": "REDACTED_REFERENCE",
  "sourceNetwork": "lab-nonprod",
  "destination": "probe.bank-lab.internal:443",
  "expected": "deny",
  "actual": "not-executed",
  "positiveControlEvidence": null,
  "routeEvidence": null,
  "policyEvidence": null,
  "dnsEvidence": null,
  "timestampUtc": null,
  "reviewer": null
}
```

Test order: static IPAM and configuration; preview/approval; deploy in authorized sandbox; inventory; positive control; negative route and identity tests; TLS; application invariants; controlled failures; recovery; retirement. A denied path requires healthy target positive control and evidence of intended enforcement; timeout alone is inconclusive. An identity negative test requires transport permitted in a dedicated fixture so a network deny does not mask excessive target privilege. Evidence must be fresh, tied to exact artifact/environment/principal and independently reviewed. Record actual failures rather than rewriting expectations. No actual cloud probes executed here.

### 9.2 Coverage metrics

Example 80 applicable path/control instances: 60 fresh passing, 8 fresh failing, 6 stale, 4 unknown, 2 exempt without pass. Assessment coverage 68/80=85%; assessed pass rate 60/68=88.24%; effective evidence coverage 60/80=75%. Exemptions are not passing. Mandatory denied prod/nonprod paths and financial invariants require 100% applicable fresh passing evidence before acceptance regardless of aggregate score. For a matrix of 6 environments there are 6×5=30 directed cross-environment pairs; test each applicable source/destination/port/principal rather than treat pairs as symmetric. An approved DR replication exception is explicit, not a broad allow. Track untested source classes, paths, public bypasses, IPv6 and stale evidence. Proposed KPIs: percent fresh evidence, change failure rate, median restore time, policy drift age, DNS success, private-path success, denied-path pass, SNAT headroom, cost per transaction; set thresholds from service risk and measured baseline.

### 9.3 Verification matrix (all pending)

| ID | Area | Required test | Evidence | Status |
|---|---|---|---|---|
| TS-001 | IPAM | Reject invalid octet and overlapping CIDR | Parser output and manifest | Pending |
| TS-002 | IPAM | Every subnet fits parent and reserve | Allocation report | Pending |
| TS-003 | IPv6 | No unintended AAAA or IPv6 route | Resolver and route evidence | Pending |
| TS-004 | DNS | Private FQDN resolves to approved IP | Source-bound DNS result | Pending |
| TS-005 | DNS | Nonprod resolver does not expose prod view | Separate resolver evidence | Pending |
| TS-006 | DNS | NXDOMAIN and timeout fail safely | Trace and no public fallback | Pending |
| TS-007 | Route | Approved source reaches healthy listener | Positive TCP and service receipt | Pending |
| TS-008 | Isolation | Nonprod cannot connect to prod synthetic target | Positive control and deny log | Pending |
| TS-009 | Isolation | Prod cannot connect to nonprod target | Reverse directed test | Pending |
| TS-010 | Isolation | Stage cannot reach live financial writer | Route and target evidence | Pending |
| TS-011 | Isolation | DR cannot write before promotion | SQL guard and network evidence | Pending |
| TS-012 | Peering | No unintended transitive path | Effective routes and probes | Pending |
| TS-013 | Routing | Longest prefix route matches intent | Effective next hop | Pending |
| TS-014 | Routing | Return path preserves stateful symmetry | Both direction logs | Pending |
| TS-015 | Routing | Unexpected BGP prefix rejected | Route inventory | Pending |
| TS-016 | Firewall | Approved destination only | Allowed connection receipt | Pending |
| TS-017 | Firewall | Unapproved egress denied | Policy log and failed probe | Pending |
| TS-018 | NSG | Unapproved port denied | Rule decision and positive control | Pending |
| TS-019 | NSG | Existing flow handling on policy change documented | New and existing flow results | Pending |
| TS-020 | Public access | Private service reachable from approved workload | DNS TLS and SDK receipt | Pending |
| TS-021 | Public access | Public endpoint denied from external lab | External probe and service setting | Pending |
| TS-022 | TLS | Correct hostname validates | Certificate and handshake metadata | Pending |
| TS-023 | TLS | Wrong hostname rejected | Expected validation failure | Pending |
| TS-024 | TLS | Expired test certificate rejected | Expected validation failure | Pending |
| TS-025 | Identity | Wrong workload principal denied over valid network | Target auth log | Pending |
| TS-026 | Identity | Correct scoped principal succeeds | Data operation receipt | Pending |
| TS-027 | ARM | Nonprod deployer cannot edit prod route | Authorization denial | Pending |
| TS-028 | ARM | Runtime cannot change firewall | Authorization denial | Pending |
| TS-029 | ACA | Internal backend reachable only via approved path | Ingress probe matrix | Pending |
| TS-030 | ACA | Scale/revision IP budget sufficient | Measured allocation | Pending |
| TS-031 | AKS | Overlay pod CIDR nonoverlap | Cluster/IPAM evidence | Pending |
| TS-032 | AKS | Default-deny policy enforced | Pod probe matrix | Pending |
| TS-033 | AKS | DNS allowed only as required | DNS probes and policy | Pending |
| TS-034 | AKS | Unauthorized service egress denied | Pod and firewall evidence | Pending |
| TS-035 | SQL | MI intent policy preserved | Configuration diff | Pending |
| TS-036 | SQL | Direct DML denied to API principal | SQL permission test | Pending |
| TS-037 | SQL | TLS and connection mode verified | Driver and server evidence | Pending |
| TS-038 | Redis | Cache outage has bounded fallback | Latency and no financial mutation | Pending |
| TS-039 | Service Bus | Scoped sender/receiver only | SDK positive/negative receipts | Pending |
| TS-040 | Vault | Key rotation works over private path | Version and auth evidence | Pending |
| TS-041 | ACR | Runtime can pull approved digest only | Registry receipt and role test | Pending |
| TS-042 | Telemetry | Private/approved ingestion and redaction | Collector receipt and sample | Pending |
| TS-043 | Performance | Pooled connections reduce churn | Measured p95 and connections | Pending |
| TS-044 | Performance | SNAT headroom under bounded load | Metrics and error rate | Pending |
| TS-045 | Hybrid | Approved prefix only via lab tunnel | BGP and route evidence | Pending |
| TS-046 | Recovery | DNS failure restored without bypass | Timeline and configuration | Pending |
| TS-047 | Recovery | DR promotion fences former writer | Independent financial reconciliation | Pending |
| TS-048 | Drift | Unauthorized/synthetic change detected | Inventory diff and ticket | Pending |
| TS-049 | Retirement | Only owned lab resources removed | Inventory and cost reconciliation | Pending |
| TS-050 | Assurance | Evidence independently reviewed | Signed review and open risks | Pending |

## 10 — Production readiness checklist

Every item starts unchecked. Attach owner, artifact digest, environment, actual result, evidence URI, expiry and independent approver. Mandatory security, legal and financial integrity failures block release. No paper-only exception closes a nonwaivable requirement.

- [ ] G-001 Roadmap and prior ADRs linked.
- [ ] G-002 Phase 04 debt register remains explicit.
- [ ] G-003 Authorized lab and spend approved.
- [ ] G-004 Global IPAM allocation approved.
- [ ] G-005 IPv4/IPv6 overlap preflight passed.
- [ ] G-006 Service-specific subnet requirements verified.
- [ ] G-007 Region/SKU availability checked.
- [ ] G-008 Prod/nonprod/DR routing domains approved.
- [ ] G-009 Stage has no live financial writer.
- [ ] G-010 Hub and spoke owners assigned.
- [ ] G-011 Peering and transit settings reviewed.
- [ ] G-012 Effective route matrix complete.
- [ ] G-013 BGP prefix filters approved.
- [ ] G-014 Stateful forward and return paths verified.
- [ ] G-015 Firewall policy versioned and reviewed.
- [ ] G-016 NSG rules and service exceptions tested.
- [ ] G-017 Explicit egress and SNAT design approved.
- [ ] G-018 DDoS/WAF responsibilities documented.
- [ ] G-019 Ingress tier supports private backend.
- [ ] G-020 Public bypass denial proven.
- [ ] G-021 Private endpoint target and approval checked.
- [ ] G-022 Private DNS zones and links validated.
- [ ] G-023 Resolver forwarding and loop tests passed.
- [ ] G-024 TLS hostname and trust negative cases passed.
- [ ] G-025 Workload identity and target permissions tested.
- [ ] G-026 Cross-environment deployer denial tested.
- [ ] G-027 Private management path and PIM reviewed.
- [ ] G-028 ACA profile and subnet capacity validated.
- [ ] G-029 AKS CNI and pod IP capacity validated.
- [ ] G-030 NetworkPolicy enforcement negative tested.
- [ ] G-031 SQL MI network intent policy preserved.
- [ ] G-032 SQL financial authority and maker-checker proven.
- [ ] G-033 Redis fallback bounded.
- [ ] G-034 Service Bus replay and idempotency proven.
- [ ] G-035 Vault key rotation tested.
- [ ] G-036 ACR signed digest private pull verified.
- [ ] G-037 Monitor ingestion and protected audit verified.
- [ ] G-038 VNet flow log coverage and retention reviewed.
- [ ] G-039 Latency and throughput measurements captured.
- [ ] G-040 SNAT and ephemeral port budget tested.
- [ ] G-041 Hybrid and regional recovery tested.
- [ ] G-042 Writer fencing and reconciliation passed.
- [ ] G-043 Network cost actuals reconciled.
- [ ] G-044 Policy/drift and emergency change workflow tested.
- [ ] G-045 Bicep and Terraform ownership distinct.
- [ ] G-046 Supplier/privacy/regulatory applicability approved.
- [ ] G-047 Sandbox cleanup and residual billing checked.
- [ ] G-048 Independent business security and risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-004

**Title:** Environment-isolated hub-and-spoke banking connectivity with private data paths, explicit routing and independently verified authorization.

**Status:** Proposed; authored and selected official references checked; not deployed, tested or independently approved.

**Context:** ADR-CLOUD-001 selects managed-service-first Azure; ADR-CLOUD-002 establishes governed environment subscriptions and separate connectivity; ADR-CLOUD-003 specifies Bicep primary and independent Terraform lab. Phase 04 requires financial authority, isolation, durable idempotency, reconciliation and writer fencing. Public customer ingress is necessary but public data access is not. Hybrid links may be required by approved bank/supplier dependencies. Regions, tiers and regulatory applicability are not settled.

**Decision:** Use distinct production/nonproduction connectivity hubs or equivalent independently enforced routing domains, production-grade staging and DR, IPAM-managed nonoverlapping prefixes, reviewed peering/UDR/BGP, approved WAF/APIM ingress, centrally controlled egress via supported firewall design, private endpoints/native private paths with environment-specific DNS, explicit public access restrictions, and least-privilege workload identity. Prefer ACA internal workload-profile environment for API; AKS Overlay only when justified and compatible. Use SQL MI dedicated subnet after compatibility/intent-policy validation, SQL VM fallback if necessary. Keep Redis derived only, Service Bus durable obligations, Key Vault managed custody, ACR digest pulls and protected OTel/Monitor audit paths. No dual writer. Use Bicep modules under approved owners, separate Terraform sandbox and independently verified path matrix. Use VNet flow logs for new designs. Validate actual source network, DNS, effective route, TLS, target authorization and application invariants.

| Alternative | Benefit | Reason not default |
|---|---|---|
| Flat VNet | Simple | Weak environment isolation and shared blast radius |
| Virtual WAN first | Managed transit at scale | More complexity/cost before justified multi-site need |
| Public PaaS endpoints with firewall | Simpler DNS | Public surface and exception burden |
| NVA everywhere | Custom features | Guest operations and HA complexity |
| AKS flat networking everywhere | Routable pod addresses | IP demand and unnecessary cluster burden |
| Global active-active writes | Lower regional latency potential | Financial fencing and consistency risks |

**Consequences:** Additional DNS, routing, firewall, endpoint and identity ownership; higher fixed network cost; stronger explicit path boundaries but not automatic isolation. Shared identity, DNS, telemetry and provider control planes remain common-mode risks. Service compatibility and current limits must be verified. Policy changes may disrupt managed dependencies; use progressive changes and negative tests. Retain independent reconciliation and local transaction authority.

**Acceptance:** L01–L30, TS-001–050 and mandatory G-001–048 actual evidence; independent approval and applicability assessment; no open blocking Phase 04 debt hidden by cloud deployment. Mandatory cross-environment deny and financial invariant tests must pass. Cost and availability targets need measured evidence.

**Review triggers:** new region/tenant/supplier, CIDR overlap, service tier change, significant traffic increase, SNAT/latency saturation, new IPv6 requirements, identity or DNS incident, firewall rule drift, failed recovery, regulatory or provider feature change.

**Owners:** platform/network architecture, workload teams, identity/security, database and financial control, FinOps, independent risk/compliance. Approval signatures pending.

## 12 — Official references and further reading

V-REF denotes limited claim checked against official search results during authoring; Pointer denotes official starting point for later verification. Neither is execution evidence. Verify service-specific API versions, SKU, region, limits and pricing before implementation. Regulatory references are starting points, not legal conclusions.

| ID | Reference | Status |
|---|---|---|
| R01 | [Azure virtual networks and subnets](https://learn.microsoft.com/en-us/azure/networking/design-guide/vnets-subnets) | V-REF: reserved addresses |
| R02 | [Virtual network FAQ](https://learn.microsoft.com/en-us/azure/virtual-network/virtual-networks-faq) | V-REF: IPv4 reservations |
| R03 | [VNet peering](https://learn.microsoft.com/en-us/azure/virtual-network/virtual-network-peering-overview) | Pointer |
| R04 | [Virtual network routing](https://learn.microsoft.com/en-us/azure/virtual-network/virtual-networks-udr-overview) | Pointer |
| R05 | [Private PaaS access](https://learn.microsoft.com/en-us/azure/networking/design-guide/private-platform-as-a-service) | V-REF: endpoint policies |
| R06 | [Private endpoint DNS integration](https://learn.microsoft.com/en-us/azure/private-link/private-endpoint-dns-integration) | V-REF: DNS |
| R07 | [Private endpoint DNS zone values](https://learn.microsoft.com/en-us/azure/private-link/private-endpoint-dns) | V-REF: service zone values |
| R08 | [DNS Private Resolver](https://learn.microsoft.com/en-us/azure/dns/dns-private-resolver-overview) | V-REF: endpoints |
| R09 | [ACA virtual network configuration](https://learn.microsoft.com/en-us/azure/container-apps/custom-virtual-networks) | V-REF: profile subnet sizing |
| R10 | [ACA workload profiles](https://learn.microsoft.com/en-us/azure/container-apps/workload-profiles-overview) | V-REF: profile variation |
| R11 | [Azure CNI Overlay](https://learn.microsoft.com/en-us/azure/aks/concepts-network-azure-cni-overlay) | V-REF: overlay model |
| R12 | [AKS pod network planning](https://learn.microsoft.com/en-us/azure/aks/plan-pod-networking) | V-REF: IPAM models |
| R13 | [SQL MI connectivity architecture](https://learn.microsoft.com/en-us/azure/sql-database/sql-database-managed-instance-connectivity-architecture) | V-REF: intent policy |
| R14 | [SQL MI private endpoint](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/private-endpoint-overview) | V-REF: hostname requirement |
| R15 | [NAT Gateway SNAT](https://learn.microsoft.com/en-us/azure/nat-gateway/nat-gateway-snat) | V-REF: reuse cooldown |
| R16 | [NAT Gateway resource](https://learn.microsoft.com/en-us/azure/nat-gateway/nat-gateway-resource) | V-REF: IP inventory |
| R17 | [NSG flow logs retirement](https://learn.microsoft.com/en-us/azure/network-watcher/nsg-flow-logs-overview) | V-REF: retirement date |
| R18 | [Migrate VNet flow logs](https://learn.microsoft.com/en-us/azure/network-watcher/nsg-flow-logs-migrate) | V-REF: migration |
| R19 | [Network Watcher](https://learn.microsoft.com/en-us/azure/network-watcher/network-watcher-overview) | V-REF: diagnostic overview |
| R20 | [Network security groups](https://learn.microsoft.com/en-us/azure/virtual-network/network-security-groups-overview) | Pointer |
| R21 | [Azure Firewall](https://learn.microsoft.com/en-us/azure/firewall/overview) | Pointer |
| R22 | [Firewall rule processing](https://learn.microsoft.com/en-us/azure/firewall/rule-processing) | Pointer |
| R23 | [Hub-spoke topology](https://learn.microsoft.com/en-us/azure/architecture/networking/architecture/hub-spoke) | Pointer |
| R24 | [Virtual WAN](https://learn.microsoft.com/en-us/azure/virtual-wan/virtual-wan-about) | Pointer |
| R25 | [Route Server](https://learn.microsoft.com/en-us/azure/route-server/overview) | Pointer |
| R26 | [ExpressRoute](https://learn.microsoft.com/en-us/azure/expressroute/expressroute-introduction) | Pointer |
| R27 | [VPN Gateway](https://learn.microsoft.com/en-us/azure/vpn-gateway/vpn-gateway-about-vpngateways) | Pointer |
| R28 | [Load Balancer](https://learn.microsoft.com/en-us/azure/load-balancer/load-balancer-overview) | Pointer |
| R29 | [Application Gateway](https://learn.microsoft.com/en-us/azure/application-gateway/overview) | Pointer |
| R30 | [Front Door](https://learn.microsoft.com/en-us/azure/frontdoor/front-door-overview) | Pointer |
| R31 | [Traffic Manager](https://learn.microsoft.com/en-us/azure/traffic-manager/traffic-manager-overview) | Pointer |
| R32 | [API Management](https://learn.microsoft.com/en-us/azure/api-management/) | Pointer: tier networking |
| R33 | [DDoS Protection](https://learn.microsoft.com/en-us/azure/ddos-protection/ddos-protection-overview) | Pointer |
| R34 | [Private Link](https://learn.microsoft.com/en-us/azure/private-link/private-link-overview) | Pointer |
| R35 | [Service endpoints](https://learn.microsoft.com/en-us/azure/virtual-network/virtual-network-service-endpoints-overview) | Pointer |
| R36 | [Private Link and DNS at scale](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/azure-best-practices/private-link-and-dns-integration-at-scale) | V-REF: forwarding architecture |
| R37 | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/) | Pointer |
| R38 | [Service Bus](https://learn.microsoft.com/en-us/azure/service-bus-messaging/) | Pointer |
| R39 | [Key Vault](https://learn.microsoft.com/en-us/azure/key-vault/) | Pointer |
| R40 | [Container Registry](https://learn.microsoft.com/en-us/azure/container-registry/) | Pointer |
| R41 | [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/) | Pointer |
| R42 | [Kubernetes NetworkPolicy](https://kubernetes.io/docs/concepts/services-networking/network-policies/) | Pointer |
| R43 | [Kubernetes Services](https://kubernetes.io/docs/concepts/services-networking/service/) | Pointer |
| R44 | [Gateway API](https://gateway-api.sigs.k8s.io/) | Pointer |
| R45 | [RFC 9293 TCP](https://www.rfc-editor.org/rfc/rfc9293) | Pointer |
| R46 | [RFC 8200 IPv6](https://www.rfc-editor.org/rfc/rfc8200) | Pointer |
| R47 | [RFC 4632 CIDR](https://www.rfc-editor.org/rfc/rfc4632) | Pointer |
| R48 | [RFC 8446 TLS 1.3](https://www.rfc-editor.org/rfc/rfc8446) | Pointer |
| R49 | [RFC 9000 QUIC](https://www.rfc-editor.org/rfc/rfc9000) | Pointer |
| R50 | [RFC 9113 HTTP/2](https://www.rfc-editor.org/rfc/rfc9113) | Pointer |
| R51 | [RFC 9114 HTTP/3](https://www.rfc-editor.org/rfc/rfc9114) | Pointer |
| R52 | [Bicep overview](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview) | Pointer |
| R53 | [AzureRM provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R54 | [GitHub Actions OIDC Azure](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R55 | [Azure DevOps service connections](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R56 | [HttpClient guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines) | Pointer |
| R57 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R58 | [Azure pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/) | Pointer: no live quotes |
| R59 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer: applicability |
| R60 | [PDPC obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer: applicability |

### 12.1 Cross-guide handoff

Read [Phase 04 integration](phase-04-security-engineering-integration-review.md), [security network guide](security-zero-trust-network-security-decision-guide.md), [security testing](security-testing-assurance-decision-guide.md), [Guide 01](cloud-architecture-fundamentals-decision-guide.md), [Guide 02](cloud-landing-zones-governance-decision-guide.md), [Guide 03](cloud-infrastructure-as-code-decision-guide.md) and [master roadmap](enterprise-engineering-master-roadmap.md). Relative links assume sibling files; repository placement is not verified. Guide 05 proves workload identity and roles; Guide 06–10 deploy compute/container/data; Guide 11 proves resilience; Guide 12 observes runtime; Guide 13 validates costs; Guide 14 governs CI/CD; Guide 15 integrates reproducible private banking infrastructure. Prior gates remain open until actual evidence.

### 12.2 Recommended next step — Guide 05: Cloud Identity & IAM

Proposed filename: `cloud-identity-iam-decision-guide.md`. Roadmap evidence: deploy using narrowly scoped identity. Build on ADR-CLOUD-001–004 and the Phase 04 capstone; prove that private reachability is insufficient without authorized identity. Keep control-plane, data-plane, deployment, runtime, remediation, customer and workforce identities separate.

Ready-to-use prompt:

> Create a comprehensive cloud-identity-iam-decision-guide.md Markdown file as Guide 05 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and the enterprise-engineering-master-roadmap.md. Include cloud identity principles, Microsoft Entra ID, tenants, directories, users, groups, service principals, application registrations, enterprise applications, OAuth 2.0, OpenID Connect, access tokens, token audience and issuer, managed identities (system-assigned and user-assigned), workload identity federation, AKS workload identity, ACA managed identity, federated GitHub Actions and Azure DevOps service connections, Azure RBAC scopes, role definitions, assignments, inheritance, custom roles, Actions versus DataActions, deny assignments, conditions, ABAC, PIM, Conditional Access, access reviews, emergency access, separation of duties, customer identity versus workforce identity, token acquisition and caching, Azure Identity SDK, Key Vault permissions, SQL Entra authentication, Redis, Service Bus, ACR and Monitor data-plane roles, identity lifecycle, least privilege, delegated administration, cross-tenant and cross-environment denial, privileged deployment identities, policy remediation identities, credential rotation, identity observability, identity incident response, threat-to-control-to-test-to-evidence traceability, MAS governance, cost and performance implications, C# 14, .NET 10, ASP.NET Core, EF Core, Bicep, Terraform, GitHub Actions, Azure DevOps, OpenTelemetry, enterprise banking scenarios, Mermaid diagrams, comparison matrices, decision trees, implementation examples, integrated labs, testing, production readiness checklist, ADR-CLOUD-005, official references, and recommended next step for Guide 06 — Compute Architecture. Reuse Phase 04 capstone and ADR-CLOUD-001–004. Demonstrate deployment with narrowly scoped federated identity and separate positive/negative data-plane and ARM authorization tests. Clearly distinguish verified references, proposed design, illustrative calculations and unexecuted examples. No knowledge assessment.

### 12.3 Validation limitations

Authoring and selected reference checks only. The environment inspection found no Azure CLI, Terraform, .NET SDK or Mermaid CLI in PATH. No live Azure deployment, Bicep compilation, Terraform validation, C# compilation, Kubernetes enforcement, DNS/TLS probes, packet capture, benchmark, cost quotation, regulatory approval or disaster recovery exercise was performed. The static IPAM and arithmetic checks described in the validation note are limited to synthetic inputs, not real allocation or operational evidence. No previous handbook files were modified. No knowledge assessment is included.

**Static validation note:** Python checks confirmed the 12 numbered sections, paired fence count, sequential L01–L30, TS-001–050, G-001–048 and R01–R60 identifiers, containment and nonoverlap of the listed production hub/spoke subnets, rejection of the invalid IPv4 candidate, and selected weighted-score, availability and cost arithmetic. No Mermaid rendering or runtime validation was performed.
